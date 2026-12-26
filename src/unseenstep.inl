// Untracked hands hidden (unseen.h; weapon.txt "unseenhands", off by default): hands.cpp's step, last of what Update works out for the draws and only
// that: which hand holds what, the holsters, the reloads and the input behind them are as they were, so a hand seen again goes on where it was.
struct UnseenNow {
    bool trackedLeft, pistolHeld, heldGun;  // Update's own
    unseen::Holding holds;                  // what each hand carries this frame
};

void UnseenStep(skin::HandTargets& t, const UnseenNow& now) {
    static bool s_hid[2] = {}, s_kept[2] = {};
    const int mode = unseen::Mode();
    if (!mode) {
        s_hid[0] = s_hid[1] = s_kept[0] = s_kept[1] = false;
        return;
    }
    const bool film = input::StandingIn();
    XrPosef seen{};
    unseen::In in;
    in.tracked[0] = now.trackedLeft || HandPoseOf(0, seen);
    in.tracked[1] = g_rightSeen || HandPoseOf(1, seen);
    in.test[0] = t.left && !now.trackedLeft && !(film && unseen::FilmLost(0));  // (a test's or the stand-in's left hand, drawn without a controller)
    in.scripted = g_scripted.load(std::memory_order_relaxed) || input::InCutscene() || input::QteFightLive();
    in.seated = pickrules::SeatedSleeps(skin::RifleSeated() && !grenades::ThrowViewHands(), g_pickTookAt, GetTickCount64());  // (as hands.cpp's seatedNow)
    in.gameReload = input::GameReloadOnlySince() < 2500 || g_launcherGameReload || input::M320GameReloading();
    in.trainPistol = now.pistolHeld || skin::TrainPistolInHand();
    in.gameHolds = (skin::LauncherInHand() || now.heldGun) && !skin::LauncherHands();
    in.modGun = (g_profile.pose != gunprofile::Pose::kNone || skin::RifleInHand() || skin::LauncherInHand() || now.heldGun) && t.knifeHand < 0 && !t.knifeHide;
    const grasp::Result& g = g_graspNow;
    if (g_profile.pose == gunprofile::Pose::kNone)
        in.holder = -1;
    else if (!g_freeOn)
        in.holder = 1;
    else if (g.holder == grasp::Holder::kHeld || (g.holder == grasp::Holder::kGlide && !g.glideFromWorld))
        in.holder = g.trigger;
    else if (g.holder == grasp::Holder::kBarrel)
        in.holder = g.barrel;
    in.gunTracked = t.gun;
    const unseen::Out o = unseen::Decide(in);
    unseen::Apply(t, o, now.holds, skin::kRightHidden);
    // One line at each change, a hand's twice a second at most (a controller at the edge of the cameras' sight comes and goes).
    static ULONGLONG s_saidAt[2] = {};
    const ULONGLONG tick = GetTickCount64();
    for (int s = 0; s < 2; ++s) {
        if ((o.hidden[s] == s_hid[s] && o.kept[s] == s_kept[s]) || tick - s_saidAt[s] < 500)
            continue;
        const char* const hand = s ? "right" : "left";
        const bool gun = o.gun && in.holder == s;
        if (o.hidden[s])
            Log("Untracked: the %s hand hidden (its controller not tracked)%s%s", hand, gun ? ", and the gun it holds: the " : "", gun ? g_profile.name : "");
        else if (o.kept[s] && (t.emptyHands || t.knifeHand >= 0))
            Log("Untracked: the %s hand hidden (its controller not tracked; no gun in hand, where it's always so)", hand);
        else if (o.kept[s])
            Log("Untracked: the %s hand not tracked, drawn as the game's own (%s)", hand, o.why);
        else
            Log("Untracked: the %s hand drawn again", hand);
        s_hid[s] = o.hidden[s], s_kept[s] = o.kept[s], s_saidAt[s] = tick;
    }
}
