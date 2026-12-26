// The Abrams' roof .50 in the game: src/roofrun.h; the seat's law and geometry src/roofgun.h; docs/research/roof-gun.md.
//
// Three threads: the headset's (Frame, SeatView, FireDown, SetHands), the game's view builder (BuildEye, WalkEye), the game's draws (Place). The seat as told
// and the builds go between the first two under g_seatLock, the hands and the way their draws went under g_handsLock.

#include "roofrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "camera.h"
#include "dimaarms.h"
#include "eyeorder.h"
#include "god.h"
#include "gunrumblerun.h"
#include "gunhang.h"
#include "heldarms.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "menustate.h"
#include "overlay.h"
#include "ringread.h"
#include "roofgun.h"
#include "turrethands.h"
#include "turretwords.h"
#include "views.h"
#include "viewturn.h"

namespace roofrun {
namespace {

using mountgun::kDeg;
using mountgun::V3;
using roofgun::Kind;

constexpr double kGunFreshMs = 80.0;     // the weapon camera's write within this is this build's gun (mountseat.cpp's kGunReadFreshMs)
constexpr unsigned kBuildFreshMs = 150;  // a view build older than this is none (a load, a pause)

double Seconds() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

struct Lock {
    explicit Lock(SRWLOCK& l) : lock(l) { AcquireSRWLockExclusive(&lock); }
    ~Lock() { ReleaseSRWLockExclusive(&lock); }
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;
    SRWLOCK& lock;
};

std::atomic<int> g_kind{static_cast<int>(Kind::kNone)};
SRWLOCK g_wordsLock = SRWLOCK_INIT;
roofgun::Words g_words;

// ---- between the headset's thread and the view builder ----
struct Now {  // the seat as Frame told it
    int mount = -1;
    uint32_t vehicle = 0;
    uint32_t serial = 0;  // one more each time the seat is another (roofgun::Key): the builder starts afresh
    mountgun::Geometry geo;
    float bodyYaw = 0.0f;
    float apart = 0.0f;  // where he stands on the ring (roofgun::BuildIn)
    V3 shift;
};
struct Record : roofgun::Seen {  // a view build at the gun
    uint32_t serial = 0;
    float room[3] = {};  // the head's place in the room this build's picture was made with
    bool haveRoom = false;
    float head[4] = {0, 0, 0, 1};  // ... and its turn there
    bool haveHead = false;
};
constexpr int kRecords = 8;
SRWLOCK g_seatLock = SRWLOCK_INIT;
Now g_now;
Record g_records[kRecords];
int g_recordNext = 0;
uint32_t g_recordCount = 0;

// The build a picture was made of, by the game camera's place in it (views::BuiltCameras::gameEye, the same floats): the newest with it.
bool RecordOf(const float* gameEye, uint32_t serial, Record& out) {
    Lock l(g_seatLock);
    const int have = static_cast<int>(std::min<uint32_t>(g_recordCount, kRecords));
    for (int k = 0; k < have; ++k) {
        const Record& r = g_records[(g_recordNext - 1 - k + kRecords) % kRecords];
        if (r.serial == serial && r.b.camera.x == gameEye[0] && r.b.camera.y == gameEye[1] && r.b.camera.z == gameEye[2]) {
            out = r;
            return true;
        }
    }
    return false;
}

// The tank's transform (16 floats: x, y, z axes, place): the entity's +0x1C, indexed when bit 0x40000 of its +8 is set, as the jet's (mountseat.cpp's
// JetTransform); read in this tank too (2026-12-21). Guarded reads alone.
bool TankTransform(uint32_t vehicle, float* m16) {
    const auto read = [](uint32_t at, void* out, size_t size) {
        return at >= 0x10000 && at <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(at, out, size);
    };
    uint32_t at = 0, flags = 0;
    if (!vehicle || !read(vehicle + 0x1C, &at, sizeof(at)) || !at || !read(vehicle + 8, &flags, sizeof(flags)))
        return false;
    if (flags & 0x40000) {
        uint8_t index = 0;
        if (!read(at + 6, &index, sizeof(index)))
            return false;
        at = at + 0x10 + 0x50 * index;
    }
    return read(at, m16, 16 * sizeof(float));
}

// The seat's own eye as SeatView hands it to the view's turn: the body's yaw the turn has, and a mark no place has, so a turn latched before the seat was
// left (or taken) is never taken for a place, and BuildEye turns the eye about the ring by the very yaw the picture is turned by.
constexpr float kMark = 1e30f;

// ---- the view builder's own ----
struct Builder : roofgun::Builder {
    uint32_t serial = 0;
    bool haveWalk = false;
    float walk[3] = {};  // the one place headmove.h is given
    // ("turretring": the turret's and the ring's numbers in the game's list of the vehicle's parts, found once a seat; looked for again each second, ten times)
    ringread::Found ring;
    ringread::Asked asked;  // (a gun with no turret under it: which part of the vehicle it is)
    int parts = 0, tries = 0;
    double triedAt = -1e9;
};
Builder g_builder;
// The ring's axis point in the world as the game has it in this very moment, of one making with the tank's own transform m16 (ringread.h; read again if the game
// was writing them meanwhile), and which way the gun on it points (part: read; pivot: the gun's from the ring's axis). False: not read.
bool RingPlace(Builder& b, uint32_t vehicle, const roofgun::Mount& mount, V3 pivot, double now, float* m16, V3& at, bool& part, V3& ahead) {
    const auto read = [](uint32_t from, void* out, size_t size) {
        return from >= 0x10000 && from <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(from, out, size);
    };
    const V3 arm = mount.ring - mount.turret;
    uint32_t list = 0, flags = 0;
    uint8_t head[16];
    if (arm.x * arm.x + arm.z * arm.z < 0.0001f || !vehicle || !read(vehicle + 8, &flags, sizeof(flags)) || !(flags & 0x40000) || !read(vehicle + 0x1C, &list, sizeof(list)) || !read(list, head, sizeof(head)))
        return false;
    const int n = head[6];
    if (b.ring.ring < 0 || b.parts != n) {
        if (b.tries >= 10 || now - b.triedAt < 1.0)
            return false;
        ++b.tries, b.triedAt = now;
        static uint8_t s_list[(ringread::kEntry + ringread::kPlace) * ringread::kPartsMost];  // (the view builder's thread alone)
        const size_t bytes = (ringread::kEntry + ringread::kPlace) * static_cast<size_t>(n);
        if (n < 2 || !read(list + ringread::kHead, s_list, bytes))
            return false;
        const float turret[3] = {mount.turret.x, mount.turret.y, mount.turret.z}, on[3] = {arm.x, arm.y, arm.z}, gun[3] = {pivot.x, pivot.y, pivot.z};
        b.ring = ringread::Find(n, s_list, reinterpret_cast<const float*>(s_list + ringread::kEntry * static_cast<size_t>(n)), turret, on, gun);
        b.parts = n;
        if (b.ring.ring >= 0) {
            Log("Roof gun (turretring 1): the main turret is part %d and the gun's ring part %d of the vehicle's %d in the game's own list: where the ring stands is read there, no longer "
                "taken from the camera",
                b.ring.turret, b.ring.ring, n);
            if (b.ring.gun >= 0)
                Log("Roof gun (turretring 1): the gun itself is part %d: which way it points is read there wherever a blast shakes the game's camera on it", b.ring.gun);
            else
                Log("Roof gun (turretring 1): no part of the gun's own on that ring: which way it points taken from the game's camera alone, as before");
        } else if (b.tries == 1 || b.tries == 10)
            Log("Roof gun (turretring 1): no turret with this ring among the vehicle's %d parts%s: the ring's place taken from the camera as before", n, b.tries == 10 ? ", looked for ten times" : "");
        if (b.ring.ring < 0)
            return false;
    }
    for (int k = 0; k < 3; ++k) {
        float ring[16], tank[16], gun[16];
        if (!read(list + ringread::WorldAt(n, b.ring.ring), ring, sizeof(ring)) || (b.ring.gun >= 0 && !read(list + ringread::WorldAt(n, b.ring.gun), gun, sizeof(gun))) ||
            !read(list + ringread::WorldAt(n, -1), tank, sizeof(tank)))
            return false;
        const bool same = std::memcmp(tank, m16, sizeof(tank)) == 0;
        std::memcpy(m16, tank, sizeof(tank));
        at = {ring[12], ring[13], ring[14]};
        if (b.ring.gun >= 0)
            ahead = {gun[8], gun[9], gun[10]};
        if (same) {
            part = b.ring.gun >= 0 && mountgun::Finite(ahead);
            return mountgun::Finite(at);
        }
    }
    return false;
}
// The same list for a gun whose ring stands on the vehicle itself ("turretall": the Humvee's, the truck's), where no turret has to be known: which way the gun's own part points, so that a
// blast's shaking of the game's camera on it is told there too. Which part that is, is told by that camera once the gun has been tipped and held (ringread.h), and kept for the game's run.
// rows: the camera's, null: not this build's. False: not told yet, or not read.
struct KnownGun {
    int parts = 0, part = -1;
};
KnownGun g_knownGun[roofgun::kMountCount];  // (the view builder's thread alone)
// As told on 2026-12-23, each by the camera in 24 of 24 builds: Uprising's Humvee, Swordbreaker's truck (the Abrams' two have their turret). Believed from the seat's first builds (ringread.h
// AsTold), or a blast in his first seconds there, before he ever tipped the gun, still shook gun and gloves (that day, 14:36:19: his gloves 5 cm along the handles three times in 2.6 s).
constexpr KnownGun kToldGun[roofgun::kMountCount] = {{}, {}, {97, 11}, {39, 12}};
bool GunPart(Builder& b, uint32_t vehicle, int index, V3 pivot, double now, const float* rows, float* m16, V3& ahead) {
    const auto read = [](uint32_t from, void* out, size_t size) {
        return from >= 0x10000 && from <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(from, out, size);
    };
    const roofgun::Mount& mount = roofgun::kMounts[index];
    KnownGun& known = g_knownGun[index];
    uint32_t list = 0, flags = 0;
    uint8_t head[16];
    if (!vehicle || !read(vehicle + 8, &flags, sizeof(flags)) || !(flags & 0x40000) || !read(vehicle + 0x1C, &list, sizeof(list)) || !read(list, head, sizeof(head)))
        return false;
    const int n = head[6];
    const bool sure = known.part >= 0 && known.parts == n && known.part < n;
    if (!sure && (!b.asked.count || b.parts != n)) {
        if (b.tries >= 10 || now - b.triedAt < 1.0)
            return false;
        ++b.tries, b.triedAt = now;
        static uint8_t s_list[(ringread::kEntry + ringread::kPlace) * ringread::kPartsMost];
        const size_t bytes = (ringread::kEntry + ringread::kPlace) * static_cast<size_t>(n);
        if (n < 2 || !read(list + ringread::kHead, s_list, bytes))
            return false;
        const float ring[3] = {mount.ring.x, mount.ring.y, mount.ring.z}, gun[3] = {pivot.x, pivot.y, pivot.z};
        ringread::AskOnCircle(n, s_list, reinterpret_cast<const float*>(s_list + ringread::kEntry * static_cast<size_t>(n)), ring, gun, b.asked);
        b.parts = n;
        if (b.asked.count)
            Log("Roof gun (turretring 1): %d of the vehicle's %d parts in the game's own list stand where this gun turns up and down (the first is part %d): the one that points where the game's camera "
                "on the gun points is taken for it, once it's been held tipped",
                b.asked.count, n, b.asked.part[0]);
        else if (b.tries == 1 || b.tries == 10)
            Log("Roof gun (turretring 1): no part of the vehicle's %d stands where this gun turns up and down%s: which way it points taken from the game's camera alone, as before", n,
                b.tries == 10 ? ", looked for ten times" : "");
        if (!b.asked.count)
            return false;
        if (ringread::AsTold(b.asked, n, kToldGun[index].parts, kToldGun[index].part)) {
            known = kToldGun[index];
            Log("Roof gun (turretring 1): the gun itself is part %d of the vehicle's %d, as told on 2026-12-23: believed from the start", known.part, n);
            return false;  // (from the next build on)
        }
    }
    if (!sure && b.asked.none)
        return false;
    const int count = sure ? 1 : b.asked.count;
    for (int k = 0; k < 3; ++k) {
        float is[ringread::kAsked][3], tank[16], one[16];
        for (int i = 0; i < count; ++i) {
            if (!read(list + ringread::WorldAt(n, sure ? known.part : b.asked.part[i]), one, sizeof(one)))
                return false;
            is[i][0] = one[8], is[i][1] = one[9], is[i][2] = one[10];
        }
        if (!read(list + ringread::WorldAt(n, -1), tank, sizeof(tank)))
            return false;
        const bool same = std::memcmp(tank, m16, sizeof(tank)) == 0;
        std::memcpy(m16, tank, sizeof(tank));
        if (!same)
            continue;
        if (sure) {
            ahead = {is[0][0], is[0][1], is[0][2]};
            return mountgun::Finite(ahead);
        }
        if (!rows)
            return false;
        const float camera[3] = {-rows[6], -rows[7], -rows[8]}, up[3] = {tank[4], tank[5], tank[6]};
        if (ringread::Watch(b.asked, is, camera, up)) {
            known.parts = n, known.part = b.asked.part[b.asked.told];
            Log("Roof gun (turretring 1): the gun itself is part %d of the vehicle's %d (it pointed where the game's camera on it points in %d of %d builds at rest, tipped): which way it points is read "
                "there wherever a blast shakes that camera",
                known.part, n, b.asked.with[b.asked.told], b.asked.watched);
        } else if (b.asked.none) {
            Log("Roof gun (turretring 1): none of these %d parts points where the game's camera on the gun does (%d builds at rest, tipped): the camera alone is believed, as before", b.asked.count, b.asked.watched);
        }
        return false;  // (from the next build on)
    }
    return false;
}
bool g_picture = false;    // this build's picture is the roof gun's

// ---- the headset's thread's own ----
struct Run {
    roofgun::Sitting sit;
    uint32_t serial = 0;
    roofgun::Words words;
    bool squeezed[2] = {};
    double lastAt = -1.0;
    bool haveHead = false;
    float lastHead[3] = {};
    float ownFov = 0.0f;
    // What has been said of this seat.
    double since = 0.0;
    bool ringSaid = false, hullSaid = false, awaySaid = false, onlySaid = false, behindSaid = false, zoomSaid = false, palmsSaid = false, startSaid = false, handsSaid = false;
    int holdLines = 0;
    float shareSaid = -1.0f;
    double shareAt = 0.0, logAt = 0.0;
    int sent[2] = {};
    bool firedSaid = false;
    // ("turretring", a second's: builds with the ring's place read and not, the camera's guess furthest from it (m))
    int ringRead = 0, ringNot = 0, partTaken = 0;  // (the gun's own part believed in so many, its camera furthest from it by so much (degrees))
    float guessMost = 0.0f, shakenMost = 0.0f;
    int oddSaid = 0, begunSaid = 0;
};
Run g_run;

bool GameInFront() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

// ---- the hands and their draws ----
struct Drawn {  // what became of the arms' draws since the last line
    uint32_t own[dimaarms::kRowCount] = {};
    uint32_t game = 0, noView = 0;
    // Where the game itself has its gunner's palms, in the gun's frame from its pivot (metres; roofgun::InGun), as last seen.
    bool havePalm[2] = {};
    float palm[2][3] = {};
    uint32_t palms = 0;
};
SRWLOCK g_handsLock = SRWLOCK_INIT;
// "turrethang" (gunhang.h): the last builds a picture may be made of, the newest first; where the palms usually are on the gun; what was moved.
gunhang::Hang g_hang;
gunhang::Picture g_pictures[4];
int g_pictureCount = 0;
uint32_t g_pictureBuild = 0, g_pictureFrame = 0;  // (the newest's build, and the frame it was made here for)
// ("turretpair": the build the gunner's view now drawn with was told with, NoteView; what its first draw was moved by; the views hung on their own build, and on the newest for want of it)
struct ToldView {
    bool have = false;
    uint32_t frame = 0;
    float game[3] = {}, rows[9] = {};
    double middle[3] = {};
} g_toldView;
gunhang::Kept g_kept;
unsigned g_ownBuild = 0, g_newestBuild = 0;
// ("turretpair": what every draw of a frame's arms goes by, taken at the first of them. His hands are made on the headset's thread, and what is known of the head the picture is drawn
// from grows as its views come (camera::HandsOffDrawn): his free hands' depth without that correction and their colour with it would be black, as the pilot's were: jethands.cpp)
struct OfFrame {
    bool made = false, haveOff = false;
    float off[12] = {};
    seathands::Hands hands;
    heldarms::Body body;
};
seathands::Hands g_hands;
heldarms::Body g_body;  // ("turretarms": his own shoulders this frame; the arms on the gun from draw to draw)
heldarms::Arms g_heldArms;
OfFrame g_ofFrame;
bool g_haveHands = false, g_holds[2] = {};
uint32_t g_handsSerial = 0, g_handsTaken = 0, g_handsFrame = 0;
uint32_t g_eyeFrame = 0, g_eyeDraws = 0, g_eyeDrawsBefore = 0;
bool g_scripted = false;  // this frame's arms the game's (a scene's), told at its first draw: a frame's depth and colour go one way
bool g_grips[2] = {};     // this frame's hands on the gun, likewise
int g_farRun[2] = {};     // measures running with the game's palm far from its grip ...
bool g_far[2] = {};       // ... so the game's own hand isn't on the gun there: the player's own drawn though he holds it
double g_palmAt = 0.0;
Drawn g_drawn;
std::atomic<bool> g_away{false};  // the last build's camera off the ring: a scene's
constexpr float kPalmFar = 0.20f;
// ("turrethands": how far each hand has closed on its handle, as of the last hands made and as this frame draws it; what was drawn since the seat was taken)
float g_closed[2] = {}, g_closedNow[2] = {};
double g_closedAt = -1.0;
std::atomic<uint32_t> g_ownDraws{0}, g_left[static_cast<int>(turrethands::Left::kCount)];
std::atomic<unsigned> g_stencil{0};
constexpr int kPalmRuns = 12;

// A build's findings, each said once a seat (and as it changes).
void SayRing(const Record& r) {
    Run& s = g_run;
    if (!s.ringSaid && r.b.have && !r.cameraOnly && r.b.hull) {
        s.ringSaid = true;
        Log("Roof gun: the ring found: the main turret turned %.1f degrees from the tank's front, the camera leaning %+.1f cm to its right, %+.1f cm across and "
            "%+.1f cm up not explained; the tank tipped %.1f degrees, its heading %.1f, the gun %.1f right and %.1f up",
            r.turret / kDeg, r.lean * 100.0f, r.off * 100.0f, r.tall * 100.0f, std::acos(mountgun::Clamp(r.b.up.y, -1.0f, 1.0f)) / kDeg, r.b.hullYaw / kDeg,
            r.b.gunYaw / kDeg, r.b.gunPitch / kDeg);
    }
    if (!s.hullSaid && r.b.gun && !r.b.hull) {
        s.hullSaid = true;
        Log("Roof gun: the tank's transform not read (or not sound): the ring taken from the game's camera alone, a gun nobody holds not brought back when the "
            "tank turns");
    }
    if (r.away != s.awaySaid) {
        s.awaySaid = r.away;
        if (r.away)
            Log("Roof gun: the game's camera isn't at the gunner's place (%+.2f m across, %+.2f m up from the ring): taken for a scene, the game's picture and arms",
                r.off, r.tall);
        else
            Log("Roof gun: the game's camera at the gunner's place again");
    }
    if (r.cameraOnly && !s.onlySaid) {
        s.onlySaid = true;
        Log("Roof gun: the game's camera off the gunner's place for %.0f s with no scene: the ring's numbers don't hold here (%+.2f m across, %+.2f up): the ring "
            "taken from the camera alone",
            roofgun::kAwayMost, r.off, r.tall);
    }
}

}  // namespace

turrethold::Room g_room;  // (the headset's thread's own)

void NoteHead(const float q[4], bool pretended) { turrethold::NoteHead(g_room, pretended ? 0.0f : turrethold::YawOf(q[0], q[1], q[2], q[3])); }
void NoteRecentered() { turrethold::NoteMoved(g_room); }

bool HandsWord() { return turretwords::On(turretwords::kHands); }

bool AtGun() { return g_kind.load(std::memory_order_relaxed) == static_cast<int>(Kind::kGun); }
bool InSeat() { return g_kind.load(std::memory_order_relaxed) != static_cast<int>(Kind::kNone); }

mountgun::State With(mountgun::State other) {
    return roofgun::StateWith(static_cast<Kind>(g_kind.load(std::memory_order_relaxed)), other);
}

void ReadWords(char* text) {
    const roofgun::Words w = roofgun::TakeLines(text);
    roofgun::Words was;
    {
        Lock l(g_wordsLock);
        was = g_words;
        g_words = w;
    }
    if (roofgun::SameWords(was, w))
        return;
    if (was.on != w.on)
        Log("Roof gun: %s", w.on ? "on (weapon.txt roofgun 1, the default): the Abrams' roof .50 held with your own hands"
                                 : "off (weapon.txt roofgun 0): the Abrams' roof .50 as the game has it");
    if (std::memcmp(was.grips, w.grips, sizeof(w.grips)) != 0 || std::memcmp(was.eye, w.eye, sizeof(w.eye)) != 0)
        Log("Roof gun: roofplace: the grips moved %.3f outward, %.3f up, %.3f ahead; the eye %.3f to the left, %.3f up, %.3f ahead (metres)", w.grips[0],
            w.grips[1], w.grips[2], w.eye[0], w.eye[1], w.eye[2]);
}

void Frame(const mountgun::SeatRead& read, uint32_t vehicle) {
    Run& r = g_run;
    const double now = Seconds();
    roofgun::Words words;
    {
        Lock l(g_wordsLock);
        words = g_words;
    }
    words.way = {turretwords::On(turretwords::kHold), turretwords::On(turretwords::kTrigger), turretwords::On(turretwords::kCentre)};
    words.all = turretwords::On(turretwords::kAll);
    const Kind was = r.sit.key.kind;
    const double since = r.since;
    const bool held = was == Kind::kGun && roofgun::Holding(r.sit.seat);
    const bool other = roofgun::SitStep(r.sit, read, vehicle, god::SoldierSerial(), words, now);
    if (!other && roofgun::SameWords(words, r.words))
        return;
    const roofgun::Key& key = r.sit.key;
    if (other) {
        if (was == Kind::kGun) {
            Lock l(g_handsLock);
            if (g_hang.allMoved)
                Log("Roof gun (turrethang 1): in this seat %u of %u draws of the arms were off the gun (%.1f cm at the most) and put back onto it, %u of them in a view of the game's own", g_hang.allMoved,
                    g_hang.allDraws, g_hang.allMost * 100.0f, g_hang.allTurned);
        }
        if (was != Kind::kNone)
            Log("Roof gun: %s left after %.1f s%s%s", was == Kind::kGun ? "the gun" : "the seat inside the turret", now - since, held ? ", a hand still on it: the seat took it off" : "",
                key.kind == Kind::kNone ? ": everything as before" : "");
        const roofgun::Sitting sit = r.sit;
        const uint32_t serial = r.serial + 1;
        r = Run{};
        r.sit = sit, r.serial = serial, r.since = now;
        if (key.kind == Kind::kGun)
            Log("Roof gun: the player sits at %s (entry %d of \"%s\" at %08X, life %u): his own hands, the gun held by its two grips (squeezed at "
                "them, either hand or both), a holding hand's trigger fires, the right stick turns him; the tank turning turns neither the picture nor the gun "
                "(weapon.txt roofgun 0: as before)",
                roofgun::GunOf(key.mount) >= 0 ? mountgun::kRoofGuns[roofgun::GunOf(key.mount)].name : "?", read.entry, read.name ? read.name : "?", key.vehicle, key.soldier);
        else if (key.kind == Kind::kQuiet)
            Log("Roof gun: the player sits inside the Abrams' turret (entry %d of \"%s\"): no gun of his there: no gesture or button of the mod's presses "
                "anything, the picture the game's camera's (weapon.txt roofgun 0: as before)",
                read.entry, read.name ? read.name : "?");
    }
    r.words = words;
    {
        Lock l(g_seatLock);
        g_now.mount = key.mount;
        g_now.vehicle = key.vehicle;
        g_now.serial = r.serial;
        g_now.geo = r.sit.seat.geo;
        if (other)
            g_now.apart = 0.0f, g_now.shift = V3{};
    }
    if (other) {
        Lock l(g_handsLock);
        g_haveHands = false;
        g_holds[0] = g_holds[1] = g_far[0] = g_far[1] = false;
        g_farRun[0] = g_farRun[1] = 0;
        g_drawn = Drawn{};
        g_hang = gunhang::Hang{};
        g_kept = gunhang::Kept{};
        g_pictureCount = 0;
        g_heldArms = heldarms::Arms{};
        g_closed[0] = g_closed[1] = g_closedNow[0] = g_closedNow[1] = 0.0f;
        g_ownDraws = 0;
        for (std::atomic<uint32_t>& l : g_left)
            l = 0;
        g_away.store(false, std::memory_order_relaxed);
    }
    g_kind.store(static_cast<int>(key.kind), std::memory_order_release);
}

mountseat::View SeatView(float stick, const float* head, bool headKnown, bool cutscene) {
    mountseat::View v;
    if (!AtGun())
        return v;  // (the quiet seat: the picture the game's camera's, the stick nothing)
    Run& r = g_run;
    const double now = Seconds();
    roofgun::In in;
    in.now = now;
    const float dt = r.lastAt >= 0.0 ? static_cast<float>(now - r.lastAt) : 0.0f;
    in.dt = dt > 0.0f && dt < 0.25f ? dt : 0.0f;
    r.lastAt = now;
    in.stick = stick;
    in.way = r.sit.way;
    in.recentred = turrethold::TakeMoved(g_room, in.roomTurned);
    const bool headGood = headKnown && head && std::isfinite(head[0]) && std::isfinite(head[1]) && std::isfinite(head[2]);
    if (headGood) {
        const float d[3] = {head[0] - r.lastHead[0], head[1] - r.lastHead[1], head[2] - r.lastHead[2]};
        if (r.haveHead && d[0] * d[0] + d[1] * d[1] + d[2] * d[2] > 0.15f * 0.15f && roofgun::Holding(r.sit.seat)) {
            if (in.way.keep) {
                in.jumped = !in.recentred;
            } else {
                r.sit.seat.holds = mountgun::Holds{};  // (taken again where the hands are now: the old offsets were the old room's)
                Log("Roof gun: the room moved under the head (a recenter): the hands take the gun again where they are");
            }
        }
        std::memcpy(r.lastHead, head, sizeof(r.lastHead));
        r.haveHead = true;
    }
    if (in.recentred && in.way.keep && roofgun::Holding(r.sit.seat))
        Log("Roof gun (turrethold 1): the room moved under the head (a recenter, turned %.0f degrees): the gun stays in the hands, you turned with it", in.roomTurned / kDeg);
    if (in.jumped)
        Log("Roof gun (turrethold 1): the head is over 15 cm from where it was a frame ago with no recenter (a hitch, the tracking): the hands' places on the gun taken afresh");
    Record rec;
    views::BuiltCameras built;
    const bool found = views::LastCameras(built) && GetTickCount64() - built.at <= kBuildFreshMs && RecordOf(built.gameEye, r.serial, rec);
    in.scripted = cutscene || (found && (rec.scripted || rec.away));
    if (found) {
        in.build = rec.b;
        if (rec.b.have) {
            in.head = roofgun::HeadInBody(rec.b, {built.headEye[0], built.headEye[1], built.headEye[2]});
            in.haveHead = mountgun::Finite(in.head);
        }
        SayRing(rec);
        rec.ringRead ? ++r.ringRead : ++r.ringNot;
        r.guessMost = std::fmax(r.guessMost, rec.guessOff);
        r.shakenMost = std::fmax(r.shakenMost, rec.shaken), r.partTaken += rec.part;
    }
    // The hands from the head as that build's picture had it: the room stands still under both, however the head moves meanwhile.
    const float* room = found && rec.haveRoom ? rec.room : r.haveHead ? r.lastHead : nullptr;
    for (int i = 0; i < 2; ++i) {
        XrPosef pose{};
        in.hand[i].tracked = room && input::HandPose(i, pose);
        if (in.hand[i].tracked)
            in.hand[i].at = {pose.position.x - room[0], pose.position.y - room[1], pose.position.z - room[2]};
        // (A grip not read this frame keeps its last state: never a let-go, input.h's SqueezeRead.)
        if (input::SqueezeRead(i))
            r.squeezed[i] = input::Squeeze(i) > (r.squeezed[i] ? 0.4f : 0.6f);
        in.hand[i].squeezed = r.squeezed[i];
        in.pull[i] = input::Trigger(i);
    }
    const bool front = GameInFront();
    const float fov = camera::SourceFov();
    if (!in.scripted && found && fov > r.ownFov && fov < 2.0f)
        r.ownFov = fov;
    const bool zoomed = r.ownFov > 0.0f && fov > 0.0f && fov < 0.8f * r.ownFov;
    in.steer = front && !zoomed && !menustate::Up();  // (behind the game's menu the mouse is its pointer's)
    const bool sceneWas = r.sit.seat.scene, heldWas = roofgun::Holding(r.sit.seat);
    const roofgun::Out o = roofgun::Step(r.sit.seat, in);
    gunrumble::Holds(r.sit.seat.holds.hold[0].on, r.sit.seat.holds.hold[1].on);  // (who feels its shots; a tap as a hand takes it or comes off it)
    for (int i = 0; i < 2; ++i)
        o.took[i] ? gunrumble::Took(i) : o.letGo[i] ? gunrumble::Left(i) : void();
    if ((o.counts[0] || o.counts[1]) && front) {
        INPUT m{};
        m.type = INPUT_MOUSE;
        m.mi.dx = o.counts[0];
        m.mi.dy = o.counts[1];
        m.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &m, sizeof(m));
        r.sent[0] += std::abs(o.counts[0]), r.sent[1] += std::abs(o.counts[1]);
    }
    {
        Lock l(g_seatLock);
        g_now.bodyYaw = r.sit.seat.bodyYaw;
        g_now.apart = o.apart, g_now.shift = o.shift;
    }
    g_away.store(found && rec.away, std::memory_order_relaxed);
    v.on = o.on;
    v.bodyYaw = r.sit.seat.bodyYaw;
    v.eye[0] = r.sit.seat.bodyYaw, v.eye[1] = v.eye[2] = kMark;

    // ---- what's said ----
    if (o.on && !r.startSaid) {
        r.startSaid = true;
        Log("Roof gun: the picture the gunner's own %.2f s after the seat was taken: facing %.1f degrees, the gun's heading", now - r.since, r.sit.seat.bodyYaw / kDeg);
    }
    if (o.on && !r.handsSaid && HandsWord()) {
        const uint32_t own = g_ownDraws.load(std::memory_order_relaxed);
        if (own) {
            r.handsSaid = true;
            Log("Roof gun (turrethands 1): your own hands are drawn %.2f s after the seat was taken (the arms' draws have %u in the stencil)", now - r.since,
                g_stencil.load(std::memory_order_relaxed));
        } else if (now - r.since > 3.0) {
            r.handsSaid = true;
            int most = 0;
            for (int i = 1; i < static_cast<int>(turrethands::Left::kCount); ++i)
                if (g_left[i].load() > g_left[most].load())
                    most = i;
            const uint32_t n = g_left[most].load();
            Log("Roof gun (turrethands 1): your own hands were NOT drawn in the first 3 s: %s%s (%u times)", n ? "the game's arms' draws left alone, " : "no draw of the "
                "soldier's arms was seen here", n ? turrethands::LeftName(static_cast<turrethands::Left>(most)) : "", n);
        }
    }
    if (r.sit.seat.scene && !sceneWas)
        Log("Roof gun: a scene in the seat: the game's own arms, camera and gun%s", heldWas ? " (your hands let go of the gun)" : "");
    if (o.sceneOver)
        Log("Roof gun: the scene over: your hands back, the gun at %.1f right and %.1f up%s", r.sit.seat.gunYaw / kDeg, r.sit.seat.gunPitch / kDeg,
            o.faced ? "; the scene turned it: you face it again" : "");
    for (int i = 0; i < 2; ++i) {
        if ((!o.took[i] && !o.letGo[i]) || r.holdLines >= 60)
            continue;
        ++r.holdLines;
        const char* const last = r.holdLines == 60 ? "; no more of these lines in this seat" : "";
        if (o.took[i])
            Log("Roof gun: the %s hand took the gun%s (at %.1f right, %.1f up; %s)%s", i == 0 ? "left" : "right", r.sit.seat.hands.grip[i].byTrigger ? " by its trigger" : "", r.sit.seat.gunYaw / kDeg,
                r.sit.seat.gunPitch / kDeg, r.sit.seat.holds.hold[0].on && r.sit.seat.holds.hold[1].on ? "both hold it" : "one hand steers", last);
        else
            Log("Roof gun: the %s hand let go: %s (the gun at %.1f right, %.1f up%s)%s", i == 0 ? "left" : "right", turrethold::WhyName(o.why[i]), r.sit.seat.gunYaw / kDeg, r.sit.seat.gunPitch / kDeg,
                roofgun::Holding(r.sit.seat) ? "" : ", left there", last);
    }
    for (int i = 0; i < 2; ++i)
        if (o.stopped[i] == mountgun::SteerStop::kWrongWay)
            Log("Roof gun: the gun's %s turned against the mouse: its way turned round (the game's vehicle mouse inverted?), now %+.0f",
                i == 0 ? "heading" : "pitch", r.sit.seat.steer.rows[i].sign);
        else if (o.stopped[i] == mountgun::SteerStop::kNoAnswer)
            Log("Roof gun: the gun's %s didn't answer the mouse (at %.1f degrees): tried again in %.2f s", i == 0 ? "heading" : "pitch",
                (i == 0 ? r.sit.seat.gunYaw : r.sit.seat.gunPitch) / kDeg, in.way.keep ? turrethold::kStopWait : roofgun::kStopWait);
    if (r.sit.seat.steer.judged >= 4 && now - r.shareAt > 2.0 && std::fabs(r.sit.seat.steer.share - r.shareSaid) > 0.2f) {
        r.shareSaid = r.sit.seat.steer.share;
        r.shareAt = now;
        Log("Roof gun: the ring takes %.0f%% of the tank's turning (%s): the steering makes up for it", r.sit.seat.steer.share * 100.0f,
            r.sit.seat.steer.share < 0.5f ? "the game keeps its heading" : "it rides the tank");
    }
    if (zoomed != r.zoomSaid) {
        r.zoomSaid = zoomed;
        Log("Roof gun: the game's zoom %s", zoomed ? "is on: the steering waits" : "off: the steering goes on");
    }
    if (front) {
        r.behindSaid = false;
    } else if (roofgun::Holding(r.sit.seat) && !r.behindSaid) {
        r.behindSaid = true;
        Log("Roof gun: the game's window isn't in front: the gun's steering waits (its mouse would move the desktop's)");
    }
    Drawn drawn;
    const bool line = r.words.log && now - r.logAt >= 1.0;
    {
        Lock l(g_handsLock);
        drawn = g_drawn;
        if (line)
            g_drawn = Drawn{};
    }
    const mountgun::Geometry& g = r.sit.seat.geo;
    if (!r.palmsSaid && drawn.havePalm[0] && drawn.havePalm[1] && drawn.palms >= 10) {
        r.palmsSaid = true;
        Log("Roof gun: the game's own palms on the gun, from its pivot (left, up, ahead, metres): the left (%.3f %.3f %.3f), the right (%.3f %.3f %.3f); the grips "
            "taken at (%.3f %.3f %.3f) and (%.3f %.3f %.3f) (weapon.txt roofplace moves them)",
            drawn.palm[0][0], drawn.palm[0][1], drawn.palm[0][2], drawn.palm[1][0], drawn.palm[1][1], drawn.palm[1][2], g.handle[0].x, g.handle[0].y,
            g.handle[0].z, g.handle[1].x, g.handle[1].y, g.handle[1].z);
    }
    if (line) {
        r.logAt = now;
        const roofgun::Steer& st = r.sit.seat.steer;
        V3 grip[2];
        for (int i = 0; i < 2; ++i)
            grip[i] = roofgun::RoomFromHead(in.haveHead ? in.head : g.eye, rec.b.up, r.sit.seat.bodyYaw,
                                            mountgun::HandleAt(g, V3{}, i, r.sit.seat.gunYaw, r.sit.seat.gunPitch));
        Log("Roof gun: gun %.1f %.1f, wanted %.1f %.1f, gap %.2f %.2f, counts %d %d, a count %.4f %.4f degrees; body %.1f, hull %.1f%s, the ring's share %.2f; "
            "turret %.1f, lean %+.1f cm, off %+.1f %+.1f cm; hands %c%c; the grips from the head (right, up, back) (%.2f %.2f %.2f) (%.2f %.2f %.2f)%s%s",
            r.sit.seat.gunYaw / kDeg, r.sit.seat.gunPitch / kDeg, r.sit.seat.answerYaw / kDeg, r.sit.seat.answerPitch / kDeg, o.gap[0], o.gap[1], r.sent[0], r.sent[1],
            st.rows[0].perCount * st.axis[0].gain, st.rows[1].perCount * st.axis[1].gain, r.sit.seat.bodyYaw / kDeg, rec.b.hullYaw / kDeg,
            rec.b.hull ? "" : " (not read)", st.share, rec.turret / kDeg, rec.lean * 100.0f, rec.off * 100.0f, rec.tall * 100.0f,
            r.sit.seat.holds.hold[0].on ? 'L' : '-', r.sit.seat.holds.hold[1].on ? 'R' : '-', grip[0].x, grip[0].y, grip[0].z, grip[1].x, grip[1].y, grip[1].z,
            in.scripted ? "; a scene" : "", found ? "" : "; no build");
        Log("Roof gun: the arms' draws in the last second: yours %u %u %u %u %u %u, the game's %u, no view %u; the game's palms from the pivot (%.3f %.3f %.3f) "
            "(%.3f %.3f %.3f)%s",
            drawn.own[0], drawn.own[1], drawn.own[2], drawn.own[3], drawn.own[4], drawn.own[5], drawn.game, drawn.noView, drawn.palm[0][0], drawn.palm[0][1],
            drawn.palm[0][2], drawn.palm[1][0], drawn.palm[1][1], drawn.palm[1][2], drawn.palms ? "" : " (none seen)");
        {
            Lock l(g_handsLock);
            Log("Roof gun (turrethang %d): %u of the arms' %u draws put back onto the gun, %.1f cm at the most, %u of them turned into the picture's own view; the palms' usual middle on the gun (%.3f %.3f %.3f)%s",
                turretwords::On(turretwords::kHang), g_hang.moved, g_hang.draws, g_hang.most * 100.0f, g_hang.turned, g_hang.usual.x, g_hang.usual.y, g_hang.usual.z, g_hang.have ? "" : " (not known yet)");
            g_hang.moved = g_hang.draws = g_hang.turned = 0;
            g_hang.most = 0.0f;
            // (to be read: every view's draws alike, so N views and four or five times as many again; the last number none)
            if (turretwords::On(turretwords::kPair))
                Log("Roof gun (turretpair 1): %u views of the arms in the last second, %u more draws of theirs moved as their first; %u of the views hung on the very build they were told with, "
                    "%u on the newest",
                    g_kept.views, g_kept.again, g_ownBuild, g_newestBuild);
            g_kept.views = g_kept.again = g_ownBuild = g_newestBuild = 0;
        }
        if (turretwords::On(turretwords::kRing))
            Log("Roof gun (turretring 1): the ring's place the game's own in %d of the last second's %d frames; the camera's guess up to %.1f cm from it; %d readings of the gun not believed, %d times begun again; "
                "a count's worth set right by %d sweeps so far; the game's camera turned away from the gun it stands on by up to %.1f degrees, the gun's own part believed instead %d times",
                r.ringRead, r.ringRead + r.ringNot, r.guessMost * 100.0f, r.sit.seat.steer.odd - r.oddSaid, r.sit.seat.steer.begun - r.begunSaid, r.sit.seat.steer.sweeps.told, r.shakenMost,
                r.partTaken);
        r.ringRead = r.ringNot = r.partTaken = 0, r.guessMost = r.shakenMost = 0.0f;
        r.oddSaid = r.sit.seat.steer.odd, r.begunSaid = r.sit.seat.steer.begun;
        r.sent[0] = r.sent[1] = 0;
    }
    return v;
}

bool FireDown(const float trigger[2]) {
    Run& r = g_run;
    const bool fire = roofgun::FireNow(r.sit, trigger);
    if (fire && !r.firedSaid) {
        r.firedSaid = true;
        const mountgun::Fire& f = r.sit.fire;
        Log("Roof gun: fired for the first time in this seat (the %s hand's trigger)", f.holding[0] && f.pulled[0] && !f.heldOff[0] ? "left" : "right");
    }
    return fire;
}

bool BuildEye(const float* game, bool seat, float* seatEye) {
    g_picture = false;
    const bool roofs = seat && seatEye[1] == kMark && seatEye[2] == kMark;  // (the turn latched is this seat's: SeatView)
    if (!AtGun())
        return seat && !roofs;
    Now n;
    {
        Lock l(g_seatLock);
        n = g_now;
    }
    if (n.mount < 0 || n.mount >= roofgun::kMountCount)
        return false;
    Builder& b = g_builder;
    if (b.serial != n.serial) {
        b = Builder{};
        b.serial = n.serial;
    }
    roofgun::BuildIn in;
    in.camera = {game[12], game[13], game[14]};
    in.scripted = viewturn::Classify(game, true) != viewturn::kOrdinary;
    in.bodyYaw = roofs ? seatEye[0] : n.bodyYaw;
    in.now = Seconds();
    in.apart = n.apart, in.shift = n.shift;
    if (!in.scripted) {
        double age = 0.0;
        in.gun = camera::GameWeaponRows(in.rows, age) && age <= kGunFreshMs;
        in.tank = TankTransform(n.vehicle, in.m16);
        in.ring = in.tank && turretwords::On(turretwords::kRing) && RingPlace(b, n.vehicle, roofgun::kMounts[n.mount], n.geo.pivot, in.now, in.m16, in.ringAt, in.part, in.ahead);
        if (in.tank && turretwords::On(turretwords::kRing) && n.mount >= roofgun::kTankMounts)
            in.part = GunPart(b, n.vehicle, n.mount, n.geo.pivot, in.now, in.gun ? in.rows : nullptr, in.m16, in.ahead);
    }
    Record rec;
    static_cast<roofgun::Seen&>(rec) = roofgun::BuildStep(b, roofgun::kMounts[n.mount], n.geo, in);
    rec.serial = n.serial;
    rec.haveRoom = camera::FrameHeadPlace(rec.room, rec.haveRoom) && rec.haveRoom;
    rec.haveHead = camera::FrameHead(rec.head);
    {
        Lock l(g_seatLock);
        g_records[g_recordNext] = rec;
        g_recordNext = (g_recordNext + 1) % kRecords;
        ++g_recordCount;
    }
    if (!roofs || !rec.b.have)
        return false;
    seatEye[0] = rec.b.eye.x, seatEye[1] = rec.b.eye.y, seatEye[2] = rec.b.eye.z;
    g_picture = true;
    return true;
}

bool Holding(int side) {
    if (!AtGun() || (side != 0 && side != 1))
        return false;
    Lock l(g_handsLock);
    return g_holds[side];
}

bool GunInRoom(float* gun, int& mount) {
    mount = -1;
    views::BuiltCameras built;
    Record rec;
    uint32_t serial = 0;
    mountgun::Geometry geo;
    if (!AtGun() || !views::LastCameras(built) || GetTickCount64() - built.at > kBuildFreshMs)
        return false;
    {
        Lock l(g_seatLock);
        serial = g_now.serial, geo = g_now.geo, mount = g_now.mount;
    }
    if (mount < 0 || !RecordOf(built.gameEye, serial, rec) || !rec.b.have || !rec.b.gun || !rec.haveRoom || !rec.haveHead)
        return false;
    // The gun's axes and its pivot in that build's own head, then the head's place in the room.
    float inHead[12], inRoom[12];
    roofgun::GunInHead(rec.b, geo, built.headRows, built.headEye, inHead);
    const float x = rec.head[0], y = rec.head[1], z = rec.head[2], w = rec.head[3];
    const float head[12] = {1 - 2 * (y * y + z * z), 2 * (x * y - w * z),     2 * (x * z + w * y),     rec.room[0],
                            2 * (x * y + w * z),     1 - 2 * (x * x + z * z), 2 * (y * z - w * x),     rec.room[1],
                            2 * (x * z - w * y),     2 * (y * z + w * x),     1 - 2 * (x * x + y * y), rec.room[2]};
    seathands::Compose(head, inHead, inRoom);
    if (!seathands::Finite(inRoom, 12))
        return false;
    std::memcpy(gun, inRoom, sizeof(inRoom));
    return true;
}

const char* Vehicle() {
    if (!AtGun())
        return nullptr;
    Lock l(g_seatLock);
    return g_now.mount >= 0 && g_now.mount < roofgun::kMountCount ? roofgun::kMounts[g_now.mount].vehicle : nullptr;
}

const float* WalkEye(const float* eye) {
    if (!g_picture)
        return eye;
    Builder& b = g_builder;
    if (!b.haveWalk) {
        std::memcpy(b.walk, eye, sizeof(b.walk));
        b.haveWalk = true;
    }
    return b.walk;
}

void SetHands(const seathands::Hands* hands, const heldarms::Body* body) {
    const bool gun = AtGun();
    Lock l(g_handsLock);
    g_haveHands = hands && gun;
    if (g_haveHands)
        g_hands = *hands;
    g_body = g_haveHands && body ? *body : heldarms::Body{};
    for (int i = 0; i < 2; ++i)
        g_holds[i] = g_haveHands && g_run.sit.seat.holds.hold[i].on;
    const double now = Seconds();
    const float dt = g_closedAt >= 0.0 && now - g_closedAt < 0.25 ? static_cast<float>(now - g_closedAt) : 0.0f;
    g_closedAt = now;
    for (int i = 0; i < 2; ++i)
        g_closed[i] = turrethands::CloseStep(g_closed[i], g_holds[i], dt);
    ++g_handsSerial;
}

void NoteLeft(int why, unsigned stencil) {
    if (why < 0)
        g_stencil.store(stencil, std::memory_order_relaxed);
    else if (why < static_cast<int>(turrethands::Left::kCount))
        g_left[why].fetch_add(1, std::memory_order_relaxed);
}

void NoteView(uint32_t frame, const float* gameEye, const double* middle, const float* rows) {
    Lock l(g_handsLock);
    g_toldView.have = gameEye && middle && rows;
    if (!g_toldView.have)
        return;
    g_toldView.frame = frame;
    std::memcpy(g_toldView.game, gameEye, sizeof(g_toldView.game));
    std::memcpy(g_toldView.middle, middle, sizeof(g_toldView.middle));
    std::memcpy(g_toldView.rows, rows, sizeof(g_toldView.rows));
}

// What this draw's arms are moved by to sit on the gun ("turrethang"): gunhang.h, with the build its picture was made of.
gunhang::Moved HangOf(int row, uint32_t frame, int eye, const viewturn::BodyView& seen, const float* palette) {
    uint32_t serial = 0;
    mountgun::Geometry geo;
    {
        Lock l(g_seatLock);
        serial = g_now.serial;
        geo = g_now.geo;
    }
    const dimaarms::Row& d = dimaarms::kMarineRows[row];
    const float along = eye >= 0 ? views::EyeOffset(eye) : 0.0f;
    const bool eyeKnown = eye >= 0 || !views::Active(), gloves = row == dimaarms::kGlovesRow, pair = turretwords::On(turretwords::kPair);
    float of = along;  // (gunhang.h OfView: a view told with a build is each eye's own already)
    // By the build this very view was told with, every draw of the view alike ("turretpair"): never by the newest there is while the picture is being drawn.
    if (pair) {
        ToldView told;
        {
            Lock l(g_handsLock);
            told = g_toldView;
            of = told.have && told.frame == frame ? 0.0f : along;
            if (!gloves && gunhang::OfView(g_kept, frame, seen.eye, seen.rows, of)) {
                ++g_kept.again;
                return g_kept.moved;
            }
        }
        Record rec;
        if (told.have && told.frame == frame && viewturn::RowsAlike(told.rows, seen.rows) && RecordOf(told.game, serial, rec) && rec.b.have && rec.b.gun) {
            gunhang::Picture p;
            std::memcpy(p.head, told.middle, sizeof(p.head));
            std::memcpy(p.rows, told.rows, sizeof(p.rows));
            p.gun = rec.b;
            Lock l(g_handsLock);
            g_ownBuild += !gunhang::OfView(g_kept, frame, seen.eye, seen.rows, of);
            return gunhang::Once(g_hang, g_kept, frame, p, 0.0f, geo, along, eyeKnown, seen.eye, seen.rows, d.bones, d.count, gloves, palette, of);
        }
    }
    views::BuiltCameras built;
    Record rec;
    bool fresh = false;
    if (views::LastCameras(built)) {
        {
            Lock l(g_handsLock);
            fresh = built.build != g_pictureBuild || !g_pictureCount;
        }
        fresh = fresh && RecordOf(built.gameEye, serial, rec) && rec.b.have && rec.b.gun;
    }
    Lock l(g_handsLock);
    if (fresh) {
        g_pictureFrame = frame;
        for (int k = std::min(g_pictureCount, 3); k > 0; --k)
            g_pictures[k] = g_pictures[k - 1];
        g_pictureCount = std::min(g_pictureCount + 1, 4);
        g_pictureBuild = built.build;
        gunhang::Picture& p = g_pictures[0];
        for (int i = 0; i < 3; ++i)
            p.head[i] = built.headEye[i];
        std::memcpy(p.rows, built.headRows, sizeof(p.rows));
        p.gun = rec.b;
    }
    // (Pictures of another time are none: with "turretpair" they are made here only while a view hasn't its own build, as the seat begins. After a hitch of more than kGunFreshMs, the gun not
    // read for that one picture, the arms were turned by how far his head had turned since THEN, both across his view; 2026-12-23, Thunder Run, after every one of 22 such hitches.)
    if (!g_pictureCount || frame - g_pictureFrame > 3)
        return {};
    float turned = 0.0f;
    const int at = gunhang::PictureOf(g_pictures, g_pictureCount, seen.rows, turned);
    if (pair) {
        g_newestBuild += !gunhang::OfView(g_kept, frame, seen.eye, seen.rows, of);
        return gunhang::Once(g_hang, g_kept, frame, g_pictures[at], turned, geo, along, eyeKnown, seen.eye, seen.rows, d.bones, d.count, gloves, palette, of);
    }
    return gunhang::Find(g_hang, g_pictures[at], turned, geo, along, eyeKnown, seen.eye, seen.rows, d.bones, d.count, gloves, palette);
}

Way Place(int row, uint32_t frame, const float* view, float* palette) {
    if (row < 0 || row >= dimaarms::kRowCount || !AtGun())
        return Way::kGame;
    viewturn::BodyView seen;
    const bool haveView = view && viewturn::ReadPerView(view, seen) == viewturn::kPerViewOk;
    const bool scripted = camera::BodyTurnWanted() || input::InCutscene() || g_away.load(std::memory_order_relaxed);
    const int pictures = views::RightEyeAtLeft() ? overlay::EyePicturesSoFar() : -1;
    const double now = Seconds();
    bool measure = false, grips[2] = {};
    const bool ownHands = HandsWord();
    float closed[2] = {};
    OfFrame of;
    int eye = -1;
    {
        Lock l(g_handsLock);
        if (g_handsTaken != g_handsSerial) {
            g_handsTaken = g_handsSerial;
            g_handsFrame = frame;
        }
        if (frame != g_eyeFrame || !turretwords::On(turretwords::kPair)) {
            g_ofFrame.made = g_haveHands && frame - g_handsFrame <= 2;
            g_ofFrame.hands = g_ofFrame.made ? g_hands : seathands::Hands{};
            g_ofFrame.body = g_ofFrame.made ? g_body : heldarms::Body{};
            g_ofFrame.haveOff = camera::HandsOffDrawn(g_ofFrame.off);
        }
        of = g_ofFrame;
        if (frame != g_eyeFrame) {
            g_eyeFrame = frame;
            g_eyeDrawsBefore = g_eyeDraws;
            g_eyeDraws = 0;
            g_scripted = scripted;
            for (int i = 0; i < 2; ++i) {
                g_grips[i] = g_holds[i] && !g_far[i];
                g_closedNow[i] = g_closed[i];
            }
        }
        eye = views::Active() ? eyeorder::Eye(pictures, g_eyeDraws, g_eyeDrawsBefore) : -1;
        ++g_eyeDraws;
        // ("turrethands": but in the game's own scene never its hands in the place of his: none made this frame, none is drawn, but one on its handle.)
        if (g_scripted || turrethands::GamesArms(of.made, ownHands, hands::On()) || !palette) {
            ++g_drawn.game;
            NoteLeft(static_cast<int>(g_scripted ? turrethands::Left::kScene : turrethands::Left::kNoHands), 0);
            return Way::kGame;
        }
        if (!haveView) {
            ++g_drawn.noView;
            NoteLeft(static_cast<int>(turrethands::Left::kNoView), 0);
            return Way::kGame;
        }
        grips[0] = g_grips[0], grips[1] = g_grips[1];
        closed[0] = g_closedNow[0], closed[1] = g_closedNow[1];
        // The game's own palms measured a few times a second (its hand is drawn on the grip while his holds): from the gloves' draw, its eye known.
        if (row == dimaarms::kGlovesRow && eye >= 0 && now - g_palmAt >= (grips[0] || grips[1] ? 0.03 : 0.2)) {
            measure = true;
            g_palmAt = now;
        }
    }
    const dimaarms::Row& d = dimaarms::kMarineRows[row];
    if (measure) {
        views::BuiltCameras built;
        Record rec;
        uint32_t serial = 0;
        mountgun::Geometry geo;
        {
            Lock l(g_seatLock);
            serial = g_now.serial;
            geo = g_now.geo;
        }
        if (views::LastCameras(built) && RecordOf(built.gameEye, serial, rec) && rec.b.have && rec.b.gun) {
            const float along = views::EyeOffset(eye);
            float at[2][3];
            for (int s = 0; s < 2; ++s) {
                float palm[3], world[3];
                seathands::At(palette + 12 * (s == 0 ? 1 : 32), seathands::kPalm[s], palm);
                for (int i = 0; i < 3; ++i)
                    world[i] = static_cast<float>(built.headEye[i] + built.headRows[i] * along + (palm[i] - seen.eye[i]));
                const V3 p = roofgun::InGun(rec.b, geo, V3{world[0], world[1], world[2]} - rec.b.axis);
                at[s][0] = p.x, at[s][1] = p.y, at[s][2] = p.z;
            }
            Lock l(g_handsLock);
            for (int s = 0; s < 2; ++s) {
                const V3 p{at[s][0], at[s][1], at[s][2]};
                const float apart = mountgun::Length(p - geo.handle[s]);
                g_drawn.havePalm[s] = mountgun::Finite(p);
                std::memcpy(g_drawn.palm[s], at[s], sizeof(at[s]));
                const bool stray = !(apart <= kPalmFar);
                g_farRun[s] = stray == g_far[s] ? 0 : g_farRun[s] + 1;
                if (g_farRun[s] >= kPalmRuns) {
                    g_far[s] = stray;
                    g_farRun[s] = 0;
                    Log("Roof gun: the game's own %s hand is %s (%.2f m from it): %s", s == 0 ? "left" : "right", stray ? "not at its grip" : "at its grip", apart,
                        ownHands ? "drawn there while yours holds the gun" : stray ? "while yours holds the gun your own is drawn, at the controller" : "drawn on it while yours holds the gun");
                }
            }
            ++g_drawn.palms;
        }
    }
    // The bones. A hand on the gun and its arm: as the game has them, on the grip (the views are each eye's own there: seatbody.h). A free hand: the
    // player's, by the view this very draw is drawn with. The body: folded between his shoulders, behind his eyes (never onto the eye: seathands::BodyFold).
    float toDraw[12], made[dimaarms::kPaletteBones][12], onGun[dimaarms::kPaletteBones][12];
    if (!seathands::ToDraw(seen.rows, seen.eye, eye >= 0 ? views::EyeOffset(eye) : 0.0f, of.haveOff ? of.off : nullptr, toDraw))
        return Way::kGame;
    const seathands::Hands& hands = of.hands;
    const heldarms::Body& body = of.body;
    // The game's arms hung on the gun for this very draw, and his upper arms out of the player's eyes (gunhang.h).
    const float* game = palette;
    if (turretwords::On(turretwords::kHang) && (row == dimaarms::kGlovesRow || closed[0] > 0.0f || closed[1] > 0.0f)) {
        const gunhang::Moved moved = HangOf(row, frame, eye, seen, palette);
        std::memcpy(onGun, palette, static_cast<size_t>(d.count) * sizeof(onGun[0]));
        gunhang::Apply(moved, seen.eye, d.count, onGun[0]);
        float fold[3], middle[3];
        seathands::BodyFold(hands, toDraw, fold);
        // (told from the middle between the eyes: both have the same arm)
        const float along = eye >= 0 ? views::EyeOffset(eye) : 0.0f;
        double told[3];
        for (int i = 0; i < 3; ++i)
            told[i] = seen.eye[i] - static_cast<double>(seen.rows[i]) * along, middle[i] = static_cast<float>(told[i]);
        const bool ownArms = turretwords::On(turretwords::kArms);
        bool own[2] = {};
        if (ownArms) {
            Lock l(g_handsLock);
            heldarms::Over(g_heldArms, body, closed, toDraw, middle, frame, d.bones, d.count, onGun[0], own);
        }
        gunhang::Retract(ownArms ? told : seen.eye, fold, d.bones, d.count, onGun[0], ownArms ? own : nullptr);
        game = onGun[0];
    }
    if (!(ownHands ? turrethands::ArmBones(hands, closed, toDraw, d.bones, d.count, game, made)
                   : roofgun::ArmBones(hands, grips, toDraw, d.bones, d.count, game, made)))
        return Way::kGame;
    std::memcpy(palette, made, static_cast<size_t>(d.count) * sizeof(made[0]));
    g_ownDraws.fetch_add(1, std::memory_order_relaxed);
    Lock l(g_handsLock);
    ++g_drawn.own[row];
    return Way::kOwn;
}

}  // namespace roofrun
