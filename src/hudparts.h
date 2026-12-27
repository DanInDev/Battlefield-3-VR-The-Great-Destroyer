#pragma once

// Which parts of the game's HUD a VR player has off (the VR settings panel's HUD page, vrsettings.h), as the stems of its widgets' names in the game's own
// screens (docs/research/hud-layout.md, "The HUD's parts by name"): added to those a gesture has instead (objmarks.h Without). The client Lua takes them
// off as a screen comes up (GET /hud/without, hudelements.lua): off counts from the next time the game brings its HUD up, back on from the next map.
// Header only, no game: tools/vrsettingstest.cpp.

#include <functional>
#include <sstream>
#include <string>

namespace hudparts {

struct Part {
    const char* key;    // vrsettings.h's row
    const char* stems;  // "Nametags" is no widget: worldmarks.lua's hook
};
inline constexpr Part kParts[] = {
    {"panelmap", "Minimap Compass"},
    {"panelammo", "Ammo Health"},
    {"panelscore", "TicketCounter ObjectiveBar"},
    {"panelflags", "CapturepointManager MapmarkerManager"},
    {"panelnames", "Nametags"},
    {"panelaimdot", "Crosshair"},
    {"panelhits", "Hitindicator"},
    {"panelharm", "DamageIndicator"},
    {"panelpoints", "ScoreAggregator"},
    {"panelkills", "LogMessage"},
    {"panelsquad", "SquadList"},
    {"panelchat", "ChatLog TextField"},
};

// The four a gesture HUD takes away with nothing in their place (worldmarks.h kGone): off with it unless the player's own line puts them back.
inline bool GoneByGesture(const std::string& key) {
    return key == "panelaimdot" || key == "panelkills" || key == "panelsquad" || key == "panelchat";
}

// base: what the gestures leave out ("-" none). on(key): that part's switch.
inline std::string Without(const std::string& base, const std::function<bool(const char*)>& on) {
    std::string out;
    const auto add = [&](const std::string& stem) {
        if ((" " + out + " ").find(" " + stem + " ") == std::string::npos)
            out += (out.empty() ? "" : " ") + stem;
    };
    const auto has = [](const char* stems, const std::string& stem) { return (" " + std::string(stems) + " ").find(" " + stem + " ") != std::string::npos; };
    std::istringstream words(base == "-" ? "" : base);
    for (std::string stem; words >> stem;) {
        bool back = false;
        for (const Part& p : kParts)
            back = back || (GoneByGesture(p.key) && has(p.stems, stem) && on(p.key));
        if (!back)
            add(stem);
    }
    for (const Part& p : kParts)
        if (!on(p.key)) {
            std::istringstream stems(p.stems);
            for (std::string stem; stems >> stem;)
                add(stem);
        }
    return out.empty() ? "-" : out;
}

}  // namespace hudparts
