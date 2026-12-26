// The player's own hands in the jet's back seat (jethands.h, docs/research/jet-hands.md): what the frame's thread hands over and the drawing takes.

#include "jethands.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>

#include "camera.h"
#include "eyeorder.h"
#include "input.h"
#include "jetwholerun.h"
#include "log.h"
#include "overlay.h"
#include "pilotarms.h"
#include "pilotbody.h"
#include "takeoffrun.h"
#include "views.h"
#include "viewturn.h"

namespace jethands {
namespace {

std::atomic<bool> g_on{true}, g_test{false}, g_logOn{false}, g_bodyOn{true};

std::mutex g_mutex;  // all below
seathands::Hands g_hands;
bool g_have = false;
jetwhole::Worn g_worn;  // her body and her arms to it (jetwhole.h), with those hands
bool g_haveWorn = false, g_whole = false;  // ... handed over; ... the last draw's
jetwhole::Shot g_shotBody;                 // ... in a shot the hands stay in (g_shot)
jetwhole::Scene g_shotScene;               // ... in one with her own arms (g_scripted)
bool g_shotsArms = false;                  // ... the last draw's
uint32_t g_handsSerial = 0, g_handsTaken = 0;  // each hand-over's number, the one last drawn by
uint32_t g_handsFrame = 0;                     // ... and the frame it was first drawn by in

// Which eye a draw is for where the eyes' pictures can't tell (eyeorder.h ByHalves): her draws this frame so far, and in the last frame with any.
uint32_t g_eyeFrame = 0, g_eyeDraws = 0, g_eyeDrawsBefore = 0;
// This frame's picture as at her first draw of it, kept for all ten of the frame (the camera's thread builds the next frame's view while this one is drawn, and
// what is known of the picture grows as its views are uploaded: her depth pass on one pair of hands with her colour on another would leave holes). Whether
// it is a scripted camera's (Scripted), and the hands' correction for the head it is drawn from (camera::HandsOffDrawn; not known by then: none for all of it,
// the hands whole and a head's step late for that picture at the worst).
bool g_scripted = false, g_haveOff = false, g_shot = false;
float g_off[12] = {};
// Her body in a scripted shot while an eye is right at it (pilotbody.h): this frame's, decided at the first draw of it.
uint32_t g_bodyFrame = 0;
bool g_bodyOut = false;
pilotbody::State g_body;
pilotbody::Ends g_ends;

// What became of her draws since the last line.
struct Stats {
    uint32_t why[static_cast<int>(Why::kWhys)] = {};
    uint32_t eye[3] = {};  // on the hands: for no known eye, the left, the right
    uint32_t section[pilotarms::kDrawCount] = {};
    uint32_t frames = 0;  // frames with any of her draws
    uint32_t named = 0, off = 0;  // of the pictures: those whose view build was known by her first draw; those the hands were put right in for another head
    float bodyAhead = pilotbody::kFar;  // in scripted shots: the nearest of her body ahead of an eye in the picture, metres (pilotbody.h)
    float palm[2][2][3] = {};  // [eye][side]: where the eye sees each palm, as last drawn (x right, y up, z back)
    bool havePalm[2][2] = {};
    jetwhole::Pose scene;                // in a shot of the game's with her own arms: how her trunk sits for the eyes (jetwhole.h, Scene) ...
    float sceneGives[2] = {};            // ... and her arms' ends from her shoulders, metres
    float across = 0.0f, up = 0.0f;      // the view's scales (1 / tan of half its field)
    double from[3] = {};                 // its eye from the draws' origin
};
Stats g_stats;
uint32_t g_statsFrame = 0;
ULONGLONG g_seenAt = 0;    // her last draw
Why g_whyNow = Why::kWhys;  // the last draw's
Why g_lastFault = Why::kWhys;

void NoteWay(Why why, uint32_t frame) {
    ++g_stats.why[static_cast<int>(why)];
    if (g_statsFrame != frame) {
        g_statsFrame = frame;
        ++g_stats.frames;
    }
    g_seenAt = GetTickCount64();
    g_whyNow = why;
}

float Degrees(float scale) { return scale > 1e-6f ? 2.0f * std::atan(1.0f / scale) * 57.29578f : 0.0f; }

// A draw of hers in a scripted shot, its view and its bones known (under g_mutex): the game's arms, her trunk where she sits for the eyes it's seen from (jetwhole.h, Scene); where that can't be had
// ("jetwhole 0"), as the game draws her, but her body left out while an eye is right at it (pilotbody.h). eye: which eye's view it is, -1 not known.
Way ScriptedWay(int section, uint32_t frame, const float* view, const viewturn::BodyView& seen, int eye, float* palette, Why& why) {
    const pilotarms::Draw& d = pilotarms::kDraws[section];
    if (section == pilotbody::kBodyDepth && g_bodyFrame != frame) {
        g_bodyFrame = frame;
        const float across = view[viewturn::kProjectionAt], up = view[viewturn::kProjectionAt + 5];
        const float ahead = across > 1e-3f && up > 1e-3f ? pilotbody::Nearest(palette, d.bones, d.boneCount, seen.eye, seen.rows, 1.0f / across, 1.0f / up) : pilotbody::kFar;
        g_stats.bodyAhead = std::min(g_stats.bodyAhead, ahead);
        g_bodyOut = g_body.Step(ahead, static_cast<double>(GetTickCount64()) / 1000.0) && pilotbody::EndsOf(palette, d.bones, d.boneCount, g_ends);
    }
    if (float toView[12]; jetwholerun::On() && seathands::ToDraw(seen.rows, seen.eye, eye >= 0 ? views::EyeOffset(eye) : 0.0f, nullptr, toView)) {
        g_shotScene.Step(section, frame, palette, d.bones, d.boneCount, toView);
        if (g_shotScene.Of(frame)) {
            g_stats.scene = g_shotScene.pose;
            std::memcpy(g_stats.sceneGives, g_shotScene.gives, sizeof(g_stats.sceneGives));
            g_shotScene.Dress(d.bones, d.boneCount, palette);
            g_whole = g_shotsArms = true;
            why = Why::kShotWhole;
            return Way::kHands;
        }
    }
    if (g_bodyFrame != frame || !g_bodyOut)
        return Way::kGame;
    why = Why::kAtBody;
    if (section == pilotbody::kHarness)
        return Way::kNothing;  // (all of it her body's)
    pilotbody::Fold(g_ends, d.bones, d.boneCount, palette);
    return Way::kHands;
}

}  // namespace

void ReadWords(char* text) {
    const Words w = TakeLines(text);
    const bool was = g_on.exchange(w.on, std::memory_order_relaxed), testWas = g_test.exchange(w.test, std::memory_order_relaxed);
    g_logOn.store(w.log, std::memory_order_relaxed);
    if (g_bodyOn.exchange(w.body, std::memory_order_relaxed) != w.body)
        Log("Jet hands: in the game's own shots the pilot's body %s (weapon.txt jetbody %d)", w.body ? "is left out while an eye is right at it, the default" : "is drawn whatever is near it", w.body);
    if (was != w.on)
        Log("Jet hands: %s", w.on ? "on (weapon.txt jethands 1, the default): in the jet's back seat your own hands at the controllers"
                                  : "off (weapon.txt jethands 0): in the jet's back seat the game's arms as it draws them");
    if (testWas != w.test)
        Log("Jet hands: %s", w.test ? "the test's hands (weapon.txt jethands 2): both held still 40 cm ahead of the head, no controller read"
                                    : "the test's hands over: the controllers' again");
}

bool On() { return g_on.load(std::memory_order_relaxed); }
bool Test() { return g_test.load(std::memory_order_relaxed); }

void SetHands(const seathands::Hands* hands, const jetwhole::Worn* worn) {
    std::lock_guard lock(g_mutex);
    g_have = hands != nullptr;
    if (hands)
        g_hands = *hands;
    if (g_haveWorn = hands && worn && worn->body.have; g_haveWorn)
        g_worn = *worn;
    ++g_handsSerial;
}

Way Place(int section, uint32_t frame, const float* view, float* palette) {
    if (section < 0 || section >= pilotarms::kDrawCount)
        return Way::kGame;
    viewturn::BodyView seen;
    Case c;
    c.haveView = view && viewturn::ReadPerView(view, seen) == viewturn::kPerViewOk;
    c.haveBlock = palette != nullptr;
    const int pictures = views::RightEyeAtLeft() ? overlay::EyePicturesSoFar() : -1;
    std::lock_guard lock(g_mutex);
    if (frame != g_eyeFrame) {
        g_eyeFrame = frame;
        g_eyeDrawsBefore = g_eyeDraws;
        g_eyeDraws = 0;
        bool drawn = false;
        const bool named = camera::DrawnScripted(drawn);
        g_shot = Scripted(named, drawn, camera::BodyTurnWanted(), input::InCutscene());
        g_scripted = g_shot && !takeoffrun::HandsStay();  // (the takeoff's shot: his own thumbs up, never hers after it)
        g_haveOff = camera::HandsOffDrawn(g_off);
        g_stats.named += named;
        g_stats.off += g_haveOff;
    }
    c.scripted = g_scripted;
    const uint32_t k = g_eyeDraws++;
    if (g_handsTaken != g_handsSerial) {
        g_handsTaken = g_handsSerial;
        g_handsFrame = frame;
    }
    c.have = g_have;
    c.age = frame - g_handsFrame;
    c.anySeen = g_hands.seen[0] || g_hands.seen[1];
    Why why = Why::kPlaced;
    Way way = TellWay(c, why);
    g_whole = g_shotsArms = false;
    if (why == Why::kNoneSeen && g_haveWorn && !g_shot && c.haveView && palette)
        way = Way::kHands, why = Why::kBodyAlone;
    if (c.scripted && c.haveView && palette && g_bodyOn.load(std::memory_order_relaxed)) {
        way = ScriptedWay(section, frame, view, seen, views::Active() ? eyeorder::Eye(pictures, k, g_eyeDrawsBefore) : -1, palette, why);
    } else if (way == Way::kHands) {
        const int eye = views::Active() ? eyeorder::Eye(pictures, k, g_eyeDrawsBefore) : -1;
        float toDraw[12];
        const pilotarms::Draw& d = pilotarms::kDraws[section];
        const bool placed = seathands::ToDraw(seen.rows, seen.eye, eye >= 0 ? views::EyeOffset(eye) : 0.0f, g_haveOff ? g_off : nullptr, toDraw);
        if (float toView[12]; placed && g_shot && jetwholerun::On() && seathands::ToDraw(seen.rows, seen.eye, eye >= 0 ? views::EyeOffset(eye) : 0.0f, nullptr, toView))
            g_shotBody.Step(section, frame, palette, d.bones, d.boneCount, toView, toDraw, g_hands);
        const jetwhole::Worn* worn = g_shot ? g_shotBody.Of(frame) : g_haveWorn ? &g_worn : nullptr;
        if (!placed || (!seathands::Palette(g_hands, toDraw, d.bones, d.boneCount, palette) && why != Why::kBodyAlone)) {
            why = Why::kNotFinite;
            way = Way::kGame;
        } else {
            // (24 points of the sleeves hang partly on her folded chest: bent over the stick they tore into a long strip across the seat. With her body on the line from
            // shoulder to shoulder each sleeve closes on its own.)
            if (worn && jetwhole::Dress(worn->body, worn->arm, g_hands.seen, toDraw, d.bones, d.boneCount, palette))
                g_whole = true, jetwholerun::g_drawn.fetch_add(1, std::memory_order_relaxed);  // (her whole body where she sits, her sleeves to its shoulders)
            else if (pilotbody::Ends ends; g_bodyOn.load(std::memory_order_relaxed) && pilotbody::EndsOf(palette, d.bones, d.boneCount, ends))
                pilotbody::Fold(ends, d.bones, d.boneCount, palette);
            ++g_stats.eye[eye + 1];
            ++g_stats.section[section];
            g_stats.across = view[viewturn::kProjectionAt];
            g_stats.up = view[viewturn::kProjectionAt + 5];
            std::memcpy(g_stats.from, seen.eye, sizeof(g_stats.from));
            // (Where the eye of this very view sees each palm: the hands put into the draw's space, seen from the view's own place.)
            if (eye >= 0 && section == pilotarms::kGloves)
                for (int s = 0; s < 2; ++s) {
                    g_stats.havePalm[eye][s] = g_hands.seen[s];
                    if (!g_hands.seen[s])
                        continue;
                    float bone[12], at[3];
                    seathands::GloveBone(g_hands, s, s == 0 ? 1 : 32, bone);
                    seathands::Compose(toDraw, bone, bone);
                    seathands::At(bone, seathands::kPalm[s], at);
                    for (int r = 0; r < 3; ++r)
                        g_stats.palm[eye][s][r] = static_cast<float>(seen.rows[3 * r] * (at[0] - seen.eye[0]) + seen.rows[3 * r + 1] * (at[1] - seen.eye[1]) +
                                                                     seen.rows[3 * r + 2] * (at[2] - seen.eye[2]));
                }
        }
    }
    NoteWay(why, frame);
    return way;
}

bool Whole() {
    std::lock_guard lock(g_mutex);
    return g_whole;
}

bool ShotsOwnArms() {
    std::lock_guard lock(g_mutex);
    return g_shotsArms;
}

void NoteDrawn(int section, bool drawn) {
    if (drawn || section < 0 || section >= pilotarms::kDrawCount)
        return;
    std::lock_guard lock(g_mutex);
    --g_stats.why[static_cast<int>(g_whyNow == Why::kAtBody || g_whyNow == Why::kBodyAlone || g_whyNow == Why::kShotWhole ? g_whyNow : Why::kPlaced)];
    ++g_stats.why[static_cast<int>(Why::kNotDrawn)];
    g_whyNow = Why::kNotDrawn;
}

void Say(bool inSeat, const seathands::Hands* hands, float headYaw, float headPitch, const char* off) {
    static bool s_seat = false, s_seen[2] = {}, s_none = false, s_first = false;
    static ULONGLONG s_since = 0, s_handsAt = 0, s_wayAt = 0, s_logAt = 0;
    static Why s_way = Why::kWhys;
    const ULONGLONG now = GetTickCount64();
    const bool seat = inSeat && On();
    if (!seat && !s_seat)
        return;
    Stats stats;
    Why why;
    ULONGLONG seenAt;
    const bool second = g_logOn.load(std::memory_order_relaxed) && now - s_logAt >= 1000;
    {
        std::lock_guard lock(g_mutex);
        stats = g_stats;
        why = g_whyNow;
        seenAt = g_seenAt;
        if (second || seat != s_seat)
            g_stats = Stats{};
    }
    const bool left = hands && hands->seen[0], right = hands && hands->seen[1];
    if (seat != s_seat) {
        s_seat = seat;
        if (!seat) {
            Log("Jet hands: off (%s)", off ? off : inSeat ? "weapon.txt jethands 0" : "the back seat left");
            return;
        }
        s_since = s_logAt = s_handsAt = s_wayAt = now;
        s_seen[0] = left, s_seen[1] = right;
        s_way = Why::kWhys;
        s_none = s_first = false;
        Log("Jet hands: on: in the jet's back seat the pilot's arms go on your own hands at the controllers, but in the game's scripted shots (weapon.txt "
            "jethands 1, the default); now the left %s, the right %s", left ? "seen" : "not seen (folded away)", right ? "seen" : "not seen (folded away)");
        return;
    }
    // A hand seen or not, as it changes, at most twice a second.
    if ((left != s_seen[0] || right != s_seen[1]) && now - s_handsAt >= 500) {
        s_handsAt = now;
        s_seen[0] = left, s_seen[1] = right;
        Log("Jet hands: the left hand %s, the right %s", left ? "seen" : "not seen (folded away)", right ? "seen" : "not seen (folded away)");
    }
    // The way her draws go, as it changes, at most twice a second.
    const bool drawing = seenAt >= s_since && now - seenAt < 1000;
    if (drawing && why != s_way && why != Why::kWhys && now - s_wayAt >= (s_first ? 500u : 0u)) {
        s_wayAt = now;
        s_way = why;
        if (why == Why::kPlaced) {
            Log("Jet hands: the pilot's arms on your hands%s, %.1f s in the seat: drawn with her own views, %.1f by %.1f degrees, their eye (%.2f %.2f %.2f) "
                "from the draws' origin", s_first ? " again" : "", static_cast<double>(now - s_since) / 1000.0, Degrees(stats.across), Degrees(stats.up),
                stats.from[0], stats.from[1], stats.from[2]);
            s_first = true;
        } else {
            Log("Jet hands: the pilot's arms now %s", WhyWords(why));
        }
    }
    // None of her draws at all: nothing to put on the hands, said once till they come again.
    if (const bool none = !drawing && now - s_since >= 1000; none != s_none) {
        s_none = none;
        if (none)
            Log("Jet hands: the game has drawn none of the pilot's arms for a second (the head %.0f degrees left, %.0f up in the seat): no hands to be seen",
                headYaw, headPitch);
        else
            Log("Jet hands: the game draws the pilot's arms again (the head %.0f degrees left, %.0f up in the seat)", headYaw, headPitch);
    }
    if (!second)
        return;
    s_logAt = now;
    char ways[320] = "";
    int used = 0;
    for (int w = 0; w < static_cast<int>(Why::kWhys); ++w)
        if (stats.why[w] && used >= 0 && used < static_cast<int>(sizeof(ways)))
            used += std::snprintf(ways + used, sizeof(ways) - used, "%s%u %s", used ? "; " : "", stats.why[w], WhyWords(static_cast<Why>(w)));
    char sections[96] = "";
    used = 0;
    for (int s = 0; s < pilotarms::kDrawCount && used < static_cast<int>(sizeof(sections)); ++s)
        used += std::snprintf(sections + used, sizeof(sections) - used, "%s%u", s ? " " : "", stats.section[s]);
    char palms[2][2][48];
    for (int e = 0; e < 2; ++e)
        for (int s = 0; s < 2; ++s)
            if (stats.havePalm[e][s])
                std::snprintf(palms[e][s], sizeof(palms[e][s]), "(%.3f %.3f %.3f)", stats.palm[e][s][0], stats.palm[e][s][1], stats.palm[e][s][2]);
            else
                std::snprintf(palms[e][s], sizeof(palms[e][s]), "none");
    if (stats.bodyAhead < pilotbody::kFar)
        Log("Jet hands: the last second: in the game's own shot her body as the game has it comes to %.1f cm ahead of the eyes in the picture (under %.1f it's left out with jetwhole 0)", stats.bodyAhead * 100.0f,
            pilotbody::kCut * 100.0f);
    if (stats.why[static_cast<int>(Why::kShotWhole)])
        Log("Jet hands: the last second: in the game's own shot her trunk for your eyes: leant %.0f degrees ahead, %.0f to the left, sunk %.1f cm, %.2f of its length, %.1f cm from the nearer eye; her arms' ends %.1f "
            "and %.1f cm from her shoulders", stats.scene.ahead / jetwhole::kDeg, stats.scene.side / jetwhole::kDeg, stats.scene.sunk * 100.0f, stats.scene.longer, stats.scene.clear * 100.0f,
            stats.sceneGives[0] * 100.0f, stats.sceneGives[1] * 100.0f);
    Log("Jet hands: the last second: her draws in %u frames: %s; on the hands for the left eye %u, the right %u, not known %u (by section %s); of the "
        "pictures %u known by her first draw, %u put right for another head; the head %.0f "
        "degrees left, %.0f up; the left palm from the left eye %s, from the right %s, the right palm %s and %s; the views %.1f by %.1f degrees",
        stats.frames, ways[0] ? ways : "none", stats.eye[1], stats.eye[2], stats.eye[0], sections, stats.named, stats.off, headYaw, headPitch, palms[0][0],
        palms[1][0], palms[0][1], palms[1][1], Degrees(stats.across), Degrees(stats.up));
}

}  // namespace jethands
