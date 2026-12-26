// ---- The hands on a gun from its first picture (firstrest.h, firstrestrun.h; weapon.txt "firstrest"): the rig's side of it ----
// A part of skin.cpp in a file of its own, in its unnamed namespace and all under its g_handsMutex; tools/firstresttest.cpp includes it as it is, with the few
// things of skin.cpp's it uses in small. RigFor, PlaceOnRig, TakeFrameOfRig, DrawLauncher, the foregrip's draw and Update call it.

int g_rigArms = 0;                         // whose arms were last drawn on a gun (firstrest::Arms)
int g_rigRestArms = 0;                     // whose the gun in hand's rest was learnt on in this start (g_rigRest with g_rigFrozen, none given)
firstrest::Entry g_rigGivenHold;           // the hold given for the gun in hand (g_rigGiven)
uint32_t g_rigGivenDrawn = 0;              // ... the first picture (g_frameSerial) with arms drawn on it; 0: none yet
bool g_rigForegripAsked = false;           // ... its foregrip, or none, asked by: once a gun's draw, with no hold of the other kind it stays
RigSet g_rigEaseTo;                        // the rest the hands are on their way to (g_rigEaseAt; 0: not)
firstrest::Hold g_rigEaseFrom;
ULONGLONG g_rigEaseAt = 0;

// A rig's bones as a hold, and back into the rows' left and right hands' bones: all of them, only the ones the rig has, only the ones it hasn't.
enum RigPart : int { kEveryBone, kOnlyThose, kOnlyMissing };
void HoldOfRig(const RigSet& rig, firstrest::Hold& out) {
    out = firstrest::Hold{};
    for (int row = 0; row <= dimaarms::kForearmsRow; row += dimaarms::kForearmsRow) {
        const auto it = rig.bones.find(kArmDraws[row].key);
        for (int k = 0; it != rig.bones.end() && k < dimaarms::kMarineRows[row].count; ++k)
            if (const int b = it->second.have[k] ? firstrest::RowBone(row, k) : -1; b >= 0 && !((out.have >> b) & 1u)) {
                std::memcpy(out.rel[b], it->second.rel[k], sizeof(out.rel[b]));
                out.have |= uint64_t{1} << b;
            }
    }
}
void RigOfHold(const firstrest::Hold& hold, RigSet& rig, RigPart part) {
    for (int row = 0; row < dimaarms::kRowCount; ++row) {
        const ArmDraw& draw = kArmDraws[row];
        if (part == kOnlyThose && rig.bones.find(draw.key) == rig.bones.end())
            continue;
        Learned& learned = rig.bones[draw.key];
        for (int k = 0; k < dimaarms::kMarineRows[row].count; ++k) {
            const int b = draw.roles[k] == 'L' || draw.roles[k] == 'R' ? firstrest::RowBone(row, k) : -1;
            if (b < 0 || !((hold.have >> b) & 1u) || (part == kOnlyThose && !learned.have[k]) || (part == kOnlyMissing && learned.have[k]))
                continue;
            std::memcpy(learned.rel[k], hold.rel[b], sizeof(learned.rel[k]));
            learned.have[k] = true;
            if (part != kOnlyMissing && row == 0 && k < handpose::kBones)
                std::memcpy(rig.left[k], hold.rel[b], sizeof(rig.left[k]));
        }
    }
    if (part == kOnlyMissing)
        return;
    TransformPoint(hold.rel[firstrest::kLeftForearm], kForearmMiddle[0], rig.fold[0]);
    TransformPoint(hold.rel[firstrest::kRightForearm], kForearmMiddle[1], rig.fold[1]);
    rig.haveFold = rig.haveLeft = true;
}

// The hands from where they're drawn now onto another rest (to, its bones as a hold), which is the gun's from now on: in kEaseMs, nearer than a hair there at
// once. How far (m).
float EaseRigTo(const RigSet& to, const firstrest::Hold& toHold, ULONGLONG now) {
    firstrest::Hold from, onto = toHold;
    HoldOfRig(g_rigRest, from);
    from.have &= onto.have, onto.have = from.have;
    const float off = firstrest::Farthest(from, onto);
    g_rigRest = to;
    g_rigEaseAt = 0;
    if (from.have && off > firstrest::kEaseOver) {
        g_rigEaseTo = to;
        g_rigEaseFrom = from;
        g_rigEaseAt = now ? now : 1;
        RigOfHold(from, g_rigRest, kOnlyThose);
    }
    return off;
}

// Where the rig's gun's row has the game's palms (a gun the mod knows, or the launcher); false: no row (the mod draws no gun without one), nothing of it kept
// or given.
bool RigRowPalms(const float*& right, const float*& left, bool& standIn, bool& guess) {
    standIn = false, guess = false;
    if (!g_rigKind) {
        right = kRigRightPalm, left = kRigLeftPalm;
        return true;
    }
    const HeldKind& kind = HeldKindNow();
    if (!kind.bodyIndices || kind.bodyIndices != g_rigKind)
        return false;
    right = kind.rightPalm, left = HeldLeftPalm(kind);
    standIn = kind.palmsLearned;
    guess = kind.bodyIndices != trainpistol::kBody;  // (a pistol is held as none of the known guns)
    return true;
}

// The gun in hand with no rest seen in this start, or one seen on other arms than are drawn now (a level loaded since): the one learnt on these before, the
// mod's own or a guess (firstrestrun::Give) is its rest till the game shows its own.
void GiveFirstHold() {
    const float *right, *left;
    bool standIn, guess;
    const bool others = g_rigFrozen && !g_rigGiven && g_rigArms && g_rigRestArms && g_rigRestArms != g_rigArms;
    if (!firstrestrun::On() || (g_rigFrozen && !g_rigGiven && !others) || !RigRowPalms(right, left, standIn, guess))
        return;
    const int was = g_rigGiven;
    const uint32_t frame = g_frameSerial.load(std::memory_order_relaxed);
    // (A foregrip comes in a draw of its own after the gun's: NoteFirstForegrip. Two pictures without one: there's none. Till then it isn't told, -1.)
    const int foregrip = !g_rigKind || !foregrips::On(g_rigKind) ? 0 : HeldForegrip(g_rigKind) ? 1 : was && g_rigGivenDrawn && frame - g_rigGivenDrawn >= 2 ? 0 : -1;
    firstrest::Entry given;
    firstrestrun::From from = firstrestrun::Give(g_rigKind, g_rigArms, foregrip, right, left, standIn, guess && !others, given);
    if (!g_rigKind && from != firstrestrun::kNone) {  // (the SMAW: its frame is told by its tube's rear, as last seen with it)
        if ((given.seats & 3) != 3) {
            from = firstrestrun::kNone;
        } else if (!g_haveLauncherRear) {
            std::memcpy(g_launcherRear, given.seat[0], sizeof(g_launcherRear));
            std::memcpy(g_launcherCaseRest, given.seat[1], sizeof(g_launcherCaseRest));
            g_haveLauncherRear = true;
        }
    }
    if (others && from == firstrestrun::kNone)
        return;  // (nothing better: the game's own, seen in this start; it has these arms' draws' bones too, TakeRigRest)
    g_rigGiven = from;
    if (from == firstrestrun::kNone) {
        if (was)
            g_rigRest = RigSet{}, g_rigFrozen = false, g_rigEaseAt = 0;
        return;
    }
    if (!was)
        g_rigGivenDrawn = 0, g_rigForegripAsked = false;
    g_rigGivenHold = given;
    RigSet rest;
    RigOfHold(given.hold, rest, kEveryBone);
    if (was && g_rigGivenDrawn && frame != g_rigGivenDrawn)
        EaseRigTo(rest, given.hold, GetTickCount64());  // (drawn on the other already: no step)
    else
        g_rigRest = rest, g_rigEaseAt = 0;
    g_rigFrozen = true;
    for (int i = 0; g_rigKind && i < seatrest::kSeats; ++i)
        if (((given.seats >> i) & 1u) && !g_heldSeats.have[i]) {
            std::memcpy(g_heldSeats.seat[i], given.seat[i], sizeof(g_heldSeats.seat[i]));
            g_heldSeats.have[i] = true;
        }
    if (g_rigKind && standIn && !g_heldPalms.known && from != firstrestrun::kGuess) {  // (its palms known too, as a gun's kept through a switch)
        firstrest::Palms(given.hold, g_heldPalms.palm);
        g_heldPalms.known = true;
        g_heldPalmsKnown = true;
    }
    static std::unordered_map<uint32_t, int> s_said;
    if (int& said = s_said[g_rigKind]; said != from) {
        said = from;
        Log("First hold: %u: its hands known from its first picture (%s; %s%s)", g_rigKind, firstrestrun::FromName(from), firstrest::ArmsName(g_rigArms),
            given.foregrip ? ", its foregrip on" : "");
    }
}

// An arms' draw on the gun in hand (gloves: their own colour draw, the one that says for sure): other arms than its rest or the hold given was learnt on, or
// the first seen in a start: the hold of these.
void NoteRigArms(int arms, bool gloves) {
    if (g_rigGiven && !g_rigGivenDrawn)
        g_rigGivenDrawn = std::max<uint32_t>(g_frameSerial.load(std::memory_order_relaxed), 1);
    if (arms == g_rigArms || (g_rigArms && !gloves))
        return;
    g_rigArms = arms;
    GiveFirstHold();
}

// Its foregrip drawn (in the gun's first picture, before the gloves' colour): the hold with it, at once.
void NoteFirstForegrip() {
    if (!g_rigGiven || g_rigGivenHold.foregrip || g_rigForegripAsked)
        return;
    g_rigForegripAsked = true;
    GiveFirstHold();
}

// The game's sights up: its field of view narrower than it plays the campaign in (55 degrees, 0.96 radians, or the widest seen where a player's is less). Its
// hands lie otherwise on some guns then (the G3A3's 27 and 36 mm off): no rest to begin the next start with.
float g_rigWidestFov = 0.0f;
bool RigZoomed(float fov) {  // radians; 0: not read
    g_rigWidestFov = std::min(std::max(g_rigWidestFov, fov), 0.9599f);
    return fov > 0.0f && fov < 0.98f * g_rigWidestFov;
}

// Once a frame, before the game's arms are taken (TakeFrameOfRig): the hands on their way to a rest, a gun with no foregrip after all.
void StepFirstHold(ULONGLONG now) {
    if (g_rigEaseAt) {
        const float part = firstrest::EasePart(g_rigEaseAt, now);
        g_rigRest = g_rigEaseTo;
        if (part >= 1.0f) {
            g_rigEaseAt = 0;
        } else {
            firstrest::Hold to, on;
            HoldOfRig(g_rigEaseTo, to);
            firstrest::Blend(g_rigEaseFrom, to, part, on);
            RigOfHold(on, g_rigRest, kOnlyThose);
        }
    }
    if (g_rigGiven && g_rigKind && g_rigGivenHold.foregrip && !g_rigForegripAsked && g_rigGivenDrawn &&
        g_frameSerial.load(std::memory_order_relaxed) - g_rigGivenDrawn >= 2 && !HeldForegrip(g_rigKind) && HeldDrawnLast())
        g_rigForegripAsked = true, GiveFirstHold();
    if (g_rigKind && g_rigWidestFov < 0.95f && firstrestrun::On())
        RigZoomed(camera::SourceFovRaw());  // (read till the campaign's own 55 degrees has been seen)
}
// Another gun: a hold given isn't this one's own rest (g_rigSaved keeps those seen), one on its way to the learnt is there.
void EndFirstHold() {
    if (g_rigEaseAt)
        g_rigRest = g_rigEaseTo, g_rigEaseAt = 0;
    if (g_rigGiven)
        g_rigRest = RigSet{}, g_rigFrozen = false, g_rigGiven = 0;
}

// The game's own arms at rest on the gun (TakeFrameOfRig): its rest from now on, as ever; the hands go there from the hold given; kept for the next start.
void TakeRigRest(ULONGLONG now) {
    const int given = g_rigGiven;
    const float *right, *left;
    bool standIn, guess;
    const bool on = firstrestrun::On(), row = RigRowPalms(right, left, standIn, guess), zoomed = RigZoomed(camera::SourceFovRaw());
    firstrest::Entry e;
    HoldOfRig(g_rigNow, e.hold);
    // (The game's hands still, but not where they rest on this gun, a scene's end or its raise held up: no reason to leave a hold that is right for them.)
    if (on && given && row && firstrest::Good(e.hold) && !firstrest::Fits(e.hold, right, left, standIn)) {
        if (static uint32_t s_saidFor = 0; s_saidFor != g_rigKind) {
            s_saidFor = g_rigKind;
            float at[2][3];
            firstrest::Palms(e.hold, at);
            Log("First hold: %u: the game's hands still, but %.0f and %.0f mm from where they rest on it: the hold given stays", g_rigKind, Length3(at[0][0] - right[0], at[0][1] - right[1], at[0][2] - right[2]) * 1000.0f,
                Length3(at[1][0] - left[0], at[1][1] - left[1], at[1][2] - left[2]) * 1000.0f);
        }
        return;
    }
    g_rigGiven = 0;
    g_rigRestArms = g_rigArms;
    if (!on || !firstrest::Good(e.hold)) {
        g_rigRest = g_rigNow, g_rigEaseAt = 0;
        return;
    }
    // (The draws not seen on it yet, other arms' after a level's change above all, have the same bones: with none they followed the game's raise, apart from the rest.)
    RigSet rest = g_rigNow;
    RigOfHold(e.hold, rest, kOnlyMissing);
    float off = -1.0f;
    if (given)
        off = EaseRigTo(rest, e.hold, now);
    else
        g_rigRest = rest, g_rigEaseAt = 0;
    if (!g_rigArms || !row || zoomed)
        return;
    e.gun = g_rigKind, e.arms = static_cast<uint8_t>(g_rigArms), e.foregrip = g_rigKind && HeldForegrip(g_rigKind) ? 1 : 0;
    if (g_rigKind) {
        for (int i = 0; i < seatrest::kSeats; ++i)
            if (g_heldSeats.have[i])
                std::memcpy(e.seat[i], g_heldSeats.seat[i], sizeof(e.seat[i])), e.seats |= static_cast<uint8_t>(1u << i);
    } else if (g_haveLauncherRear) {
        std::memcpy(e.seat[0], g_launcherRear, sizeof(g_launcherRear));
        std::memcpy(e.seat[1], g_launcherCaseRest, sizeof(g_launcherCaseRest));
        e.seats = 3;
    }
    if (firstrestrun::Keep(e, right, left, standIn) == firstrestrun::kRefused)
        return;
    static std::unordered_set<uint64_t> s_said;  // (once a gun, arms and foregrip in a start)
    if (s_said.insert(static_cast<uint64_t>(e.gun) << 8 | e.arms << 1 | e.foregrip).second)
        Log("First hold: %u: the game's own hands at rest on it (%s%s): kept for the next start (%.1f mm from the hold given, -1: none was)", g_rigKind,
            firstrest::ArmsName(g_rigArms), e.foregrip ? ", its foregrip on" : "", off < 0.0f ? -1.0f : off * 1000.0f);
}
