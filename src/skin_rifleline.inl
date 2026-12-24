// The M416's bullets with a sight on it, in together mode (#78): from the line through that sight's glass, along its sights' line, as every held gun's are
// (aimrules::HeldShotLine). On the irons' line, as the campaign has them, they went beside the mark by the glass's own height over that line at every range.
// Included in skin.cpp before DrawGun, which writes their start; skin::Sight tells recoil the same line. Both hold g_handsMutex.
struct RifleGlass {  // the held guns' sight looked through on it (skin_partlog.inl RifleSightOf)
    uint32_t frame = 0;
    size_t row = 0;
    float at[3] = {};  // its middle, on the gun
    bool have = false;
};
RifleGlass g_rifleGlass;  // (under g_handsMutex)

void RifleShotLine(uint32_t frameNow, float* out) {
    std::memcpy(out, kRifleSightsAtMuzzle, sizeof(kRifleSightsAtMuzzle));
    if (!InTogether() || !g_heldShotOn.load(std::memory_order_relaxed))
        return;
    const float* glass = nullptr;
    float acog[3];
    if (const auto it = g_learned.find(kScopeBody); g_haveAcogFrame && frameNow - g_acogFrame <= 2 && it != g_learned.end() && it->second.have[0]) {
        TransformPoint(it->second.rel[0], g_acogEyepiece, acog);
        glass = acog;
    } else if (g_rifleGlass.have && frameNow - g_rifleGlass.frame <= 2) {
        glass = g_rifleGlass.at;
    }
    if (!glass)
        return;
    aimrules::HeldShotLine(kRifleSightsAtMuzzle, g_rifleUp.load(std::memory_order_relaxed), glass, out);
    static float s_said = 0.0f;  // (once a sight: its height told apart to a tenth of a millimetre)
    if (std::fabs(out[1] - s_said) > 1e-4f) {
        s_said = out[1];
        Log("Rifle: its bullets on the line through its sight's glass at (%.4f %.4f %.4f): %.1f mm right of, %.1f mm over the irons' line", glass[0], glass[1], glass[2],
            (kRifleSightsAtMuzzle[0] - out[0]) * 1000.0f, (out[1] - kRifleSightsAtMuzzle[1]) * 1000.0f);
    }
}
