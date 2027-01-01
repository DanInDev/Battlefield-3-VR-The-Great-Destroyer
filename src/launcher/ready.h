#pragma once
// The launcher's Setup page without a window (docs/LAUNCHER.md "Setup"): what a new player's PC still needs, one row each with what to say and its
// one button, and the Host page's one big button (set up, start, join). main.cpp looks at the PC and fills Facts; tools/launcherreadytest.cpp runs this.

namespace ready {

enum Item { kGame, kVu, kActivated, kSteamVr, kMod, kItemCount };

struct Facts {
    bool game = false;      // bf3.exe in the folder the EA app or Steam wrote down
    bool started = false;   // the game's settings file is there: it has run once
    bool vu = false;        // Venice Unleashed's client
    bool activated = false; // the EA app's licence file for Battlefield 3 on this PC
    bool steamVr = false;
    bool injector = false;  // injector.exe beside the launcher: what an antivirus takes first
    bool files = false;     // the mod's other files
};

struct Row {
    bool ok;
    const char* says;
    const char* button;  // "" none: nothing for the launcher to open
};

inline Row Look(Item item, const Facts& f) {
    switch (item) {
    case kGame:
        if (!f.game)
            return {false, "Not found. Install it from the EA app or Steam.", "Open Steam"};
        return f.started ? Row{true, "Installed", ""} : Row{false, "Start it once the normal way, then close it.", ""};
    case kVu:
        return f.vu ? Row{true, "Installed. Sign in there once.", "Open"}
                    : Row{false, "Free, runs the servers. Install it and sign in once.", "Show me how"};
    case kActivated:
        if (f.activated)
            return {true, "Done", ""};
        return f.vu ? Row{false, "Open the EA app, sign in, then press Activate.", "Activate"} : Row{false, "Comes after Venice Unleashed.", ""};
    case kSteamVr:
        return f.steamVr ? Row{true, "Installed", ""} : Row{false, "Free on Steam.", "Install"};
    case kMod:
        if (!f.files)
            return {false, "Files are missing. Install BF3 VR again.", "Download"};
        return f.injector ? Row{true, "All there", ""} : Row{false, "Your antivirus took injector.exe.", "How to fix"};
    default: return {false, "", ""};
    }
}

inline int Missing(const Facts& f) {
    int missing = 0;
    for (int i = 0; i < kItemCount; ++i)
        missing += Look(static_cast<Item>(i), f).ok ? 0 : 1;
    return missing;
}

// The EA licence files (<content id>.dlf) that are Battlefield 3's: the ids its own __Installer\installerdata.xml names.
inline constexpr const wchar_t* kLicences[] = {L"71067.dlf", L"70619.dlf", L"DGR01609244.dlf", L"DGR01609245.dlf"};

// The Host page's big button: whichever step is next.
enum class Step { kSetUp, kStart, kWait, kJoin };
// made: the server's files, its key and the VR part are there. up: it answers. listening: something is on its port. id: server-guid.txt is there.
inline Step Next(bool made, bool up, bool listening, bool id) {
    if (up)
        return id ? Step::kJoin : Step::kWait;
    return listening ? Step::kWait : made ? Step::kStart : Step::kSetUp;
}
inline const char* StepName(Step step) {
    switch (step) {
    case Step::kSetUp: return "Set up server";
    case Step::kStart: return "Start session";
    case Step::kWait: return "Starting...";
    default: return "Join in VR";
    }
}

}  // namespace ready
