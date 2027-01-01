#pragma once
// The launcher's Settings page without a window (docs/LAUNCHER.md "Settings", #69, BF4-VR's settings view #26 as the model): the settings a player
// changes in bf3vr.ini, each with what it does, its range and the mod's own default (src/config.h, src/config.cpp's Load), and bf3vr.ini edited in
// place: a changed key's value replaced on its own line, every comment, blank line and other key as it was, a missing key added at the end of its
// section. The developer's keys (the camera and aim pointers, [fov], [god], dev_keys) stay in the file and out of the page.
// bf3vr.player.ini (config.cpp's g_playerPath) goes over [stereo] game_vertical_fov and render_fov when it holds them: the page shows that file's
// value and saves there too (playerFile), or the change would never take.

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace settingsfile {

enum class Kind { kSwitch, kNumber, kChoice, kText };

struct Choice {
    const char* value;
    const char* label;
};

struct Entry {
    const char* group;    // the list's heading
    const char* section;  // in bf3vr.ini
    const char* key;
    const char* label;
    Kind kind;
    const char* fallback;  // the mod's own value when the key isn't in the file (config.h), as the file writes it
    double low = 0, high = 0, step = 0;
    bool zeroOff = false;  // a number: 0 is allowed below low (the game's own, off)
    const char* unit = "";
    std::vector<Choice> choices;
    const char* note = "";
    bool playerFile = false;  // bf3vr.player.ini's [stereo] goes over it
};

// What the page lists, in its order. Every key here is read by src/config.cpp (launchersettingstest checks the file names it) or, for directory, by
// the launcher and join.ps1.
inline const std::vector<Entry>& Catalog() {
    static const std::vector<Entry> entries = [] {
        std::vector<Entry> e;
        const auto add = [&](Entry entry) { e.push_back(std::move(entry)); };
        // ---- View ----
        add({"VIEW", "general", "mode", "View mode", Kind::kChoice, "theater", 0, 0, 0, false, "",
             {{"theater", "Theater"}, {"stereo", "Stereo"}},
             "Theater: the game on a big flat screen floating in front of you. Stereo: each eye its own picture, the world around you at full size. "
             "F8 switches between them in the game, F9 recenters."});
        add({"VIEW", "theater", "screen_distance", "Screen distance", Kind::kNumber, "2.5", 0.5, 20, 0.1, false, "m", {},
             "Theater: how far in front of you the screen floats, in metres."});
        add({"VIEW", "theater", "screen_width", "Screen width", Kind::kNumber, "3.2", 0.5, 20, 0.1, false, "m", {},
             "Theater: the screen's width in metres. 3.2 m at 2.5 m away fills about the middle of the view."});
        add({"VIEW", "stereo", "game_vertical_fov", "Game FOV", Kind::kNumber, "75", 30, 120, 1, false, "\xc2\xb0", {},
             "Must match the FOV slider in BF3's video options: the headset is told each eye's picture covers this much. Page Up / Page Down "
             "tune it in the headset.",
             true});
        add({"VIEW", "stereo", "render_fov", "Drawn FOV", Kind::kNumber, "100", 40, 140, 1, true, "\xc2\xb0", {},
             "Stereo: the field of view the mod makes the game draw with, top to bottom and across; 0 = BF3's own. Wider fills more of the "
             "headset at some cost. Delete switches it off and on in the game. With pixels_per_tangent set, [window] size decides it at the start.",
             true});
        add({"VIEW", "stereo", "detail_fov", "Detail FOV", Kind::kNumber, "100", 1, 150, 1, true, "\xc2\xb0", {},
             "The angle the game picks models and terrain detail by. Drawn wider, it would pick coarser ones; held at 100 it picks as at 100. 0 = the "
             "drawn angle."});
        add({"VIEW", "stereo", "stream_view", "One view on the desktop", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Stereo: the desktop window (and a stream of it) shows one steady view instead of both eyes side by side. Home switches it in the game."});
        add({"VIEW", "stereo", "pose_lag", "Pose lag", Kind::kNumber, "1", 0, 3, 1, false, "frames", {},
             "Stereo: how many frames old the head pose each eye's picture is sent with. 1 suits most PCs; F11 steps it in the game."});
        add({"VIEW", "head", "tracking", "Head tracking", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Stereo: the game looks where your head looks. Off: the head only turns the picture."});
        add({"VIEW", "head", "position", "Lean and duck", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The head's place in the room moves the view: lean around a corner, duck behind cover (never through a wall)."});
        add({"VIEW", "head", "walk", "Step in the room", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Stepping in the room walks the soldier after you once your head is far enough from it."});
        add({"VIEW", "head", "crouch", "Crouch for real", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Crouching in the room crouches the soldier."});
        // ---- Controls ----
        add({"CONTROLS", "controllers", "aim", "Aim with the controller", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Stereo: aim and fire with the right controller. Off: the head aims."});
        add({"CONTROLS", "controllers", "gun_flip", "Gun flip", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Which way the gun model is swung to follow the hand. F1 flips it in the game; try it if the gun points the wrong way."});
        add({"CONTROLS", "controllers", "turn_degrees", "Turn speed (stereo)", Kind::kNumber, "266", 30, 720, 5, false, "\xc2\xb0/s", {},
             "Stereo: how fast the right stick turns you at full tilt, in degrees a second."});
        add({"CONTROLS", "controllers", "turn_speed", "Turn speed (theater)", Kind::kNumber, "15", 1, 100, 1, false, "", {},
             "Theater: how fast the right stick turns you at full tilt (mouse counts each 72nd of a second, with the game's sensitivity)."});
        add({"CONTROLS", "controllers", "analog_move", "Walk with the stick", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The left stick walks in any direction at any speed, where your head faces. Off: W/A/S/D, eight directions at one speed."});
        add({"CONTROLS", "controllers", "max_aim_offset", "Aim spread", Kind::kNumber, "30", 5, 90, 1, false, "\xc2\xb0", {},
             "How far the controller may aim from where the head looks. BF3 only draws what is in front of its aim, so wider means more missing "
             "scenery at the edges."});
        add({"CONTROLS", "controllers", "follow_bindings", "Follow my key bindings", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Every key the mod sends follows your bindings in the game's settings. Off: the game's default keys."});
        add({"CONTROLS", "controllers", "other_controllers", "Other controllers", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "Reverb G2, Windows Mixed Reality, Vive, Cosmos, Focus 3 and Pico 4 controllers mapped by the mod. Off: the Touch's, the Index's and the "
             "Frame's alone."});
        add({"CONTROLS", "controllers", "follow_recenter", "Follow the runtime's recenter", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The headset's own recenter (a long press of the Meta button, SteamVR's reset) recenters the mod's view too."});
        add({"CONTROLS", "general", "prefer_steamvr", "Prefer SteamVR", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The game uses SteamVR's OpenXR whenever the PC has it, whichever runtime is active. Off: the OpenXR loader's own choice."});
        // ---- Desktop window ----
        add({"DESKTOP WINDOW", "window", "size", "Picture size", Kind::kNumber, "2900", 512, 8192, 16, true, "px", {},
             "The square picture the game draws for each eye, in pixels; 0 leaves the game's window alone. Bigger is sharper and costs more."});
        add({"DESKTOP WINDOW", "window", "fit", "Fit the monitor", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The window fitted to the monitor, borderless, in the picture's shape. Off: as big as the game draws."});
        add({"DESKTOP WINDOW", "window", "vsync", "Desktop vsync", Kind::kSwitch, "0", 0, 0, 0, false, "", {},
             "The desktop window waits for the monitor's refresh. The headset never does."});
        // ---- Campaign world ----
        add({"CAMPAIGN WORLD", "world", "corpse_seconds", "Bodies stay", Kind::kNumber, "0", 1, 100000, 30, true, "s", {},
             "Campaign: seconds a dead soldier's body stays. 0 = the game's own (15 s for most)."});
        add({"CAMPAIGN WORLD", "world", "pickups", "Dropped guns", Kind::kChoice, "0", 0, 0, 0, false, "",
             {{"0", "Off"}, {"1", "The game's pickup"}, {"2", "Take by hand"}},
             "Campaign: the game's dropped guns. Take by hand: a hand takes one off the ground. The game's pickup: X held, your own gun kept where it "
             "lies and the true rounds carried over. Off: nothing of the game's changed."});
        add({"CAMPAIGN WORLD", "world", "pickup_seconds", "Dropped guns stay", Kind::kNumber, "0", 1, 100000, 30, true, "s", {},
             "Campaign: seconds a dropped gun stays. 0 = the game's own (180 s); -1 in the file keeps them (the nearest 48)."});
        add({"CAMPAIGN WORLD", "world", "shadowmap_resolution", "Shadow map", Kind::kNumber, "2304", 512, 8192, 256, true, "px", {},
             "The eyes' sun shadow maps' size. 0 = the game's own (2048 at its highest). Drawn wider than 100\xc2\xb0, raise it by as much to keep "
             "the shadows' edges."});
        add({"CAMPAIGN WORLD", "world", "motion_blur_passes", "Motion blur passes", Kind::kSwitch, "0", 0, 0, 0, false, "", {},
             "Off saves about 4.5 points of graphics load, only for a game whose motion blur amount is already 0 (the passes then draw nothing)."});
        add({"CAMPAIGN WORLD", "world", "frame_memory_mb", "Frame memory", Kind::kNumber, "64", 16, 256, 16, true, "MB", {},
             "The game's memory for one frame's draws: both eyes and a scope draw from it, and the game stops when it runs out. 0 = the game's 16."});
        // ---- Together ----
        add({"MULTIPLAYER", "together", "directory", "VR directory", Kind::kText, "", 0, 0, 0, false, "", {},
             "The address your group's VR directory runs at, such as http://<host>:47300 (docs/MULTIPLAYER.md). Empty: the Multiplayer page lists "
             "your invites only."});
        add({"MULTIPLAYER", "together", "holsters", "Holsters and sling", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "A grip squeezed at a place on the body draws what your kit carries there: the rifle at the sling, the pistol at the right hip, "
             "gadgets over the shoulders. Letting go of the rifle puts it on the sling, never on the ground."});
        add({"MULTIPLAYER", "together", "wrist_panels", "HUD by gesture", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The HUD shown by a natural movement: look at the inside of your left wrist for the minimap, into a magazine you hold for your ammo, "
             "and hold a hand flat at your brow for the objectives, friends and spotted enemies. Hits are marked on the enemy, points come up beside the barrel; "
             "the squad list, kill feed, chat, crosshair and name tags are out of the view."});
        add({"MULTIPLAYER", "together", "scout_look", "Objectives at the brow", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "With HUD by gesture on: a hand held flat at your brow shows the flags or M-COMs where they are, with their distance."});
        add({"MULTIPLAYER", "together", "height", "Your height", Kind::kNumber, "0", 1.2, 2.3, 0.01, true, "m", {},
             "Your height in metres: the body's places (holsters, sling) fitted to it. 0 = a 1.78 m body."});
        add({"MULTIPLAYER", "together", "first_person_fov", "Arms FOV", Kind::kNumber, "55", 30, 120, 1, true, "\xc2\xb0", {},
             "The field of view multiplayer draws your arms and gun at. 55 as the campaign's; 0 = the world's."});
        add({"MULTIPLAYER", "together", "lens_flare", "Lens flares", Kind::kSwitch, "0", 0, 0, 0, false, "", {},
             "The sun's and lamps' lens flares in multiplayer. Off: left out of both eyes; the sun itself stays."});
        add({"MULTIPLAYER", "together", "light_glare", "Lights' and lasers' glare", Kind::kSwitch, "0", 0, 0, 0, false, "", {},
             "The glare of a flashlight or laser sight pointed at you in multiplayer. Off: left out; its light and its dot stay."});
        add({"MULTIPLAYER", "together", "suppression_blur", "Suppression blur", Kind::kSwitch, "1", 0, 0, 0, false, "", {},
             "The blur while you're shot at in multiplayer, as strong as the server has it (none unless its host says so). Off: never, whatever the server says."});
        add({"MULTIPLAYER", "together", "aim_offset", "Aim limit", Kind::kNumber, "60", 5, 85, 5, false, "\xc2\xb0", {},
             "How far from where you look your shots still follow the gun in multiplayer."});
        // ---- The Host page's Game rules (it applies them to the server on this PC over RCON) ----
        add({"GAME RULES", "host", "soldier_health", "Soldier health", Kind::kNumber, "100", 20, 300, 10, false, "%", {},
             "Your server: every soldier's health, in percent of the normal 100 points (VU's vars.soldierHealth). Applied while the Host tab "
             "is open and the server runs; it takes hold at the next spawn."});
        add({"GAME RULES", "host", "recoil", "Recoil you see", Kind::kNumber, "1", 0, 3, 0.1, false, "x", {},
             "Your server: how hard every VR player's gun kicks (bfvr-sync tells each player's mod). 1 = as the mod's recoil has it, 0 = none."});
        add({"GAME RULES", "host", "recoil_aim", "Recoil on your shots", Kind::kNumber, "1", 0, 1, 0.1, false, "x", {},
             "Your server: how much of that kick moves a VR player's shots (bfvr-sync 0.2.43). 1 = they go where the kicked barrel points, 0 = where "
             "the hands hold the gun, however it kicks."});
        add({"GAME RULES", "host", "bot_health", "Bot health", Kind::kNumber, "100", 20, 300, 10, false, "%", {},
             "Your server: the bots' health, in percent of a soldier's (bfvr-sync 0.2.25 divides their damage by it). 200 = they take twice the "
             "hits. Applied while the Host tab is open and the server runs; the bots' difficulty is the Host page's Bots button."});
        add({"GAME RULES", "host", "suppression", "Suppression on VR guns", Kind::kNumber, "0.2", 0, 1, 0.1, false, "x", {},
             "Your server: how much being shot at scatters a VR player's shots, every rifle alike (bfvr-sync 0.2.43). 1 = up to a degree, 0 = not at "
             "all; 0.2 is about 9 cm at 25 m. Bots and players without VR keep the game's."});
        add({"GAME RULES", "host", "suppression_blur", "Suppression you see", Kind::kNumber, "0", 0, 1, 0.1, false, "x", {},
             "Your server: how strongly a VR player's view blurs while shot at (bfvr-sync 0.2.43). 0 = a clear view, 1 = the game's blur. A player "
             "can still turn it off for themselves."});
        add({"GAME RULES", "host", "game_recoil", "Game's own recoil", Kind::kNumber, "0", 0, 1, 0.1, false, "x", {},
             "Your server: how much of the game's own recoil moves a VR player's shots, on top of the kick you see on the gun (bfvr-sync 0.2.42). "
             "0 = none: shots go where the gun points. 1 = as the game has it."});
        add({"GAME RULES", "host", "spread", "Hip spread on VR guns", Kind::kNumber, "0", 0, 1, 0.1, false, "x", {},
             "Your server: how far a VR player's bullets scatter when the gun isn't at the eye (bfvr-sync 0.2.42). 0 = as down its sights, "
             "1 = the game's hip fire."});
        return e;
    }();
    return entries;
}

// ---- bf3vr.ini as text: GetPrivateProfileString's reading (names without case, spaces trimmed, ';' lines comments), edited line by line ----

inline std::string_view Trim(std::string_view s) {
    const size_t first = s.find_first_not_of(" \t\r");
    if (first == std::string_view::npos)
        return {};
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

inline bool SameName(std::string_view a, std::string_view b) {
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    return true;
}

// One line of the file, where it starts and ends (without its line break).
struct Line {
    size_t start, end;
};

inline std::vector<Line> Lines(std::string_view text) {
    std::vector<Line> lines;
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        if (end == std::string_view::npos)
            end = text.size();
        size_t stop = end;
        if (stop > at && text[stop - 1] == '\r')
            --stop;
        lines.push_back({at, stop});
        at = end + 1;
    }
    return lines;
}

// "[name]" -> name; empty when the line isn't a section's.
inline std::string_view SectionOf(std::string_view line) {
    line = Trim(line);
    if (line.size() < 2 || line.front() != '[')
        return {};
    const size_t close = line.find(']');
    return close == std::string_view::npos ? std::string_view() : Trim(line.substr(1, close - 1));
}

// The value of section/key, as the mod reads it; false when the file hasn't the key (the first one counts, as Windows reads it).
inline bool Get(std::string_view text, std::string_view section, std::string_view key, std::string& value) {
    bool inside = false;
    for (const Line& l : Lines(text)) {
        const std::string_view line = text.substr(l.start, l.end - l.start);
        const std::string_view trimmed = Trim(line);
        if (!trimmed.empty() && trimmed.front() == '[') {
            inside = SameName(SectionOf(line), section);
            continue;
        }
        if (!inside || trimmed.empty() || trimmed.front() == ';')
            continue;
        const size_t eq = trimmed.find('=');
        if (eq != std::string_view::npos && SameName(Trim(trimmed.substr(0, eq)), key)) {
            value = std::string(Trim(trimmed.substr(eq + 1)));
            return true;
        }
    }
    return false;
}

// The text with section/key set to value: its line rewritten in place (its own spelling of the key kept), else a line added after the
// section's last setting, else the section added at the end. The file's own line break (CRLF or LF) for anything new.
inline std::string Set(std::string_view text, std::string_view section, std::string_view key, std::string_view value) {
    const std::string newline = text.find("\r\n") != std::string_view::npos ? "\r\n" : "\n";
    const std::vector<Line> lines = Lines(text);
    bool inside = false, found = false;
    size_t insertAt = std::string_view::npos;  // after the section's last setting
    for (const Line& l : lines) {
        const std::string_view line = text.substr(l.start, l.end - l.start);
        const std::string_view trimmed = Trim(line);
        if (!trimmed.empty() && trimmed.front() == '[') {
            if (inside)
                break;
            inside = SameName(SectionOf(line), section);
            if (inside)
                found = true, insertAt = l.end;
            continue;
        }
        if (!inside || trimmed.empty() || trimmed.front() == ';')
            continue;
        const size_t eq = trimmed.find('=');
        if (eq == std::string_view::npos)
            continue;
        const std::string_view name = Trim(trimmed.substr(0, eq));
        if (SameName(name, key)) {
            const size_t keyAt = static_cast<size_t>(name.data() - text.data());
            return std::string(text.substr(0, keyAt)) + std::string(name) + "=" + std::string(value) + std::string(text.substr(l.end));
        }
        insertAt = l.end;
    }
    const std::string added = std::string(key) + "=" + std::string(value);
    if (found)
        return std::string(text.substr(0, insertAt)) + newline + added + std::string(text.substr(insertAt));
    std::string out(text);
    if (!out.empty() && out.back() != '\n')
        out += newline;
    if (!out.empty())
        out += newline;
    return out + "[" + std::string(section) + "]" + newline + added + newline;
}

// ---- Values ----

inline std::string Number(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4f", v);
    std::string s = buf;
    s.erase(s.find_last_not_of('0') + 1);
    if (!s.empty() && s.back() == '.')
        s.pop_back();
    return s == "-0" ? "0" : s;
}

inline bool ParseNumber(std::string_view text, double& v) {
    const std::string s(Trim(text));
    if (s.empty())
        return false;
    char* end = nullptr;
    v = std::strtod(s.c_str(), &end);
    return end && *end == '\0' && std::isfinite(v);
}

// What the player typed, as the file should hold it; false with why when it can't go in.
inline bool Normalize(const Entry& e, std::string_view input, std::string& out, std::string& why) {
    const std::string_view text = Trim(input);
    switch (e.kind) {
    case Kind::kSwitch:
        if (SameName(text, "1") || SameName(text, "on") || SameName(text, "true"))
            return out = "1", true;
        if (SameName(text, "0") || SameName(text, "off") || SameName(text, "false"))
            return out = "0", true;
        why = "on or off";
        return false;
    case Kind::kChoice:
        for (const Choice& c : e.choices)
            if (SameName(text, c.value) || SameName(text, c.label))
                return out = c.value, true;
        why = "one of the choices";
        return false;
    case Kind::kText:
        for (char c : text)
            if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E) {
                why = "plain letters, digits and signs only";
                return false;
            }
        if (std::string(e.key) == "directory" && !text.empty() && text.rfind("http://", 0) != 0 && text.rfind("https://", 0) != 0) {
            why = "an address starting http:// (such as http://<host>:47300)";
            return false;
        }
        out = std::string(text);
        return true;
    case Kind::kNumber: {
        double v = 0;
        const std::string range = Number(e.low) + " to " + Number(e.high) + (e.zeroOff ? ", or 0" : "");
        if (!ParseNumber(text, v)) {
            why = "a number, " + range;
            return false;
        }
        if (!(e.zeroOff && v == 0) && (v < e.low - 1e-9 || v > e.high + 1e-9)) {
            why = range;
            return false;
        }
        out = Number(v);
        return true;
    }
    }
    return false;
}

// The value as the list shows it.
inline std::string Shown(const Entry& e, const std::string& stored) {
    switch (e.kind) {
    case Kind::kSwitch: {
        double v = 0;
        return ParseNumber(stored, v) && v != 0 ? "On" : "Off";  // (as ReadBool: any number but 0 is on; not a number reads as 0)
    }
    case Kind::kChoice:
        for (const Choice& c : e.choices)
            if (SameName(stored, c.value))
                return c.label;
        return stored.empty() ? "-" : stored + " (not known)";
    case Kind::kText: return stored.empty() ? "not set" : stored;
    case Kind::kNumber: {
        double v = 0;
        if (!ParseNumber(stored, v))
            return stored + " (not a number)";
        if (v == 0 && e.zeroOff) {
            // (what 0 stands for, as config.h says it for each)
            const std::string key = e.key;
            return key == "first_person_fov" ? "0 (the world's)"
                   : key == "height"         ? "0 (a 1.78 m body)"
                   : key == "render_fov"     ? "0 (BF3's own)"
                   : key == "detail_fov"     ? "0 (the drawn angle)"
                   : key == "size"           ? "0 (left alone)"
                                             : "0 (the game's own)";
        }
        std::string unit = e.unit;
        if (unit == "frames" && v == 1)
            unit = "frame";
        return Number(v) + (unit.empty() ? "" : unit == "\xc2\xb0" ? unit : " " + unit);
    }
    }
    return stored;
}

// One step up (+1) or down (-1): a number by its step within its range (0 below low when zeroOff), a switch or a choice to the next.
inline std::string Step(const Entry& e, const std::string& stored, int direction) {
    switch (e.kind) {
    case Kind::kSwitch: return Shown(e, stored) == "On" ? "0" : "1";
    case Kind::kChoice: {
        const int n = static_cast<int>(e.choices.size());
        int at = -1;
        for (int i = 0; i < n; ++i)
            if (SameName(stored, e.choices[static_cast<size_t>(i)].value))
                at = i;
        const int next = at < 0 ? 0 : ((at + (direction < 0 ? -1 : 1)) % n + n) % n;
        return e.choices[static_cast<size_t>(next)].value;
    }
    case Kind::kText: return stored;
    case Kind::kNumber: {
        double v = 0;
        if (!ParseNumber(stored, v))
            ParseNumber(e.fallback, v);
        if (e.zeroOff && v < e.low) {
            if (direction > 0)
                return Number(e.low);
            return Number(0);
        }
        // (on the step's grid from low, so 2.47 + 0.1 gives 2.5 and not 2.57)
        const double steps = std::round((v - e.low) / e.step);
        double next = e.low + (steps + (direction > 0 ? 1 : -1)) * e.step;
        if (std::fabs(e.low + steps * e.step - v) > e.step * 1e-6)
            next = direction > 0 ? e.low + std::ceil((v - e.low) / e.step) * e.step : e.low + std::floor((v - e.low) / e.step) * e.step;
        if (next < e.low - 1e-9)
            return e.zeroOff ? Number(0) : Number(e.low);
        if (next > e.high + 1e-9)
            next = e.high;
        return Number(next);
    }
    }
    return stored;
}

}  // namespace settingsfile
