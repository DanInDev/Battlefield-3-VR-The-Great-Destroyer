// The launcher's Setup page and its updates without a window or a network (src/launcher/ready.h, update.h; docs/LAUNCHER.md "Setup", "Updates").
//   r1 a PC with nothing: five things missing, each row saying what to do; one with everything: none
//   r2 each thing alone missing counts as one, and only its own row says so; activation waits for Venice Unleashed
//   r3 a game never started, and injector.exe gone while the other files are there, told apart from not installed
//   r4 the Host page's big button: set up, start, wait, join; a server that is up without its ID is waited for, never joined
//   u1 versions compared by number: a leading v, a word after them, missing parts
//   u2 GitHub's list: the newest multiplayer release though it isn't first, drafts and the campaign's tags left out, pre-releases taken
//   u3 the installer only from this fork's own downloads and with a whole SHA-256; a release without one has no download
//   u4 an answer that isn't a list, or is cut off, refused
//   u5 SHA-256 of "abc" (FIPS 180-2's own example)
// The exit code is the failures.

#include <cstdio>
#include <string>

#include "../src/launcher/ready.h"
#include "../src/launcher/update.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* id, const char* what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}
std::string Asset(const std::string& name, const std::string& url, const std::string& digest) {
    return "{\"url\":\"x\",\"uploader\":{\"login\":\"a\",\"name\":\"" + name + "x\"},\"name\":\"" + name + "\",\"size\":5,\"digest\":" +
           (digest.empty() ? std::string("null") : "\"" + digest + "\"") + ",\"browser_download_url\":\"" + url + "\"}";
}
std::string Rel(const std::string& tag, bool draft, const std::string& assets) {
    return "{\"tag_name\":\"" + tag + "\",\"draft\":" + (draft ? "true" : "false") + ",\"prerelease\":true,\"assets\":[" + assets +
           "],\"body\":\"a \\\"quoted\\\" ] } word\"}";
}
}  // namespace

int main() {
    using namespace ready;
    Facts none, all;
    all.game = all.started = all.vu = all.activated = all.steamVr = all.injector = all.files = true;
    bool said = true;
    for (int i = 0; i < kItemCount; ++i)
        said = said && !Look(static_cast<Item>(i), none).ok && Look(static_cast<Item>(i), none).says[0] && Look(static_cast<Item>(i), all).ok;
    Check(Missing(none) == 5 && Missing(all) == 0 && said, "r1", "nothing there: five rows, each says what to do; everything there: none missing");

    bool alone = true;
    const auto without = [&](bool Facts::*one, Item item) {
        Facts f = all;
        f.*one = false;
        alone = alone && Missing(f) == 1 && !Look(item, f).ok;
    };
    without(&Facts::game, kGame), without(&Facts::started, kGame), without(&Facts::vu, kVu), without(&Facts::activated, kActivated);
    without(&Facts::steamVr, kSteamVr), without(&Facts::injector, kMod), without(&Facts::files, kMod);
    Facts activate = all, early = none;
    activate.activated = false;
    Check(alone && std::string(Look(kActivated, activate).button) == "Activate" && !Look(kActivated, early).button[0], "r2",
          "each missing thing is its own row; Activate only once Venice Unleashed is there");

    Facts fresh = all, taken = all, torn = all;
    fresh.started = false, taken.injector = false, torn.files = false;
    Check(std::string(Look(kGame, fresh).says) != Look(kGame, none).says && std::string(Look(kMod, taken).button) == "How to fix" &&
              std::string(Look(kMod, torn).button) == "Download",
          "r3", "a game never started, and the injector taken by an antivirus, told apart");

    Check(Next(false, false, false, false) == Step::kSetUp && Next(true, false, false, false) == Step::kStart && Next(true, false, true, true) == Step::kWait &&
              Next(true, true, true, false) == Step::kWait && Next(true, true, true, true) == Step::kJoin && std::string(StepName(Step::kSetUp)) == "Set up server",
          "r4", "the big button: set up, start, wait, join");

    using namespace update;
    Check(Compare("v0.2.0-multiplayer", "0.1.0") > 0 && Compare("v0.2.0-multiplayer", "0.2.0") == 0 && Compare("0.2.9", "v0.2.10") < 0 && Compare("1", "1.0.0") == 0 &&
              Compare("1.0.1", "1") > 0,
          "u1", "versions by number");

    const std::string base = kDownloads, hex(64, 'a'), name = kInstaller;
    const std::string good = Asset("other.zip", base + "v/other.zip", "sha256:" + hex) + "," + Asset(name, base + "v0.3.0-multiplayer/" + name, "sha256:" + std::string(64, 'A'));
    Release r;
    const std::string list = "[" + Rel("v0.2.0-multiplayer", false, "") + "," + Rel("v9.0.0-multiplayer", true, good) + "," + Rel("v0.3.0-multiplayer", false, good) + "," +
                             Rel("v8.0.0-prealpha", false, good) + "," + Rel("v0.1.0-together", false, "") + "]";
    Check(Newest(list, r) && r.tag == "v0.3.0-multiplayer" && r.url == base + "v0.3.0-multiplayer/" + name && r.sha256 == hex, "u2",
          "the newest multiplayer release, its installer and its SHA-256");

    Release away, bare, cut;
    const bool a = Newest("[" + Rel("v0.3.0-multiplayer", false, Asset(name, "https://example.com/" + name, "sha256:" + hex)) + "]", away);
    const bool b = Newest("[" + Rel("v0.3.0-multiplayer", false, Asset(name, base + name, "")) + "]", bare);
    const bool c = Newest("[" + Rel("v0.3.0-multiplayer", false, Asset(name, base + name, "sha256:abc")) + "]", cut);
    Check(a && b && c && away.url.empty() && bare.sha256.empty() && cut.sha256.empty() && !bare.url.empty(), "u3",
          "another site's file left out; no whole SHA-256, none kept");

    Release x;
    Check(!Newest("{\"message\":\"API rate limit exceeded\"}", x) && !Newest(list.substr(0, list.size() - 40), x) && !Newest("", x) && Newest("[]", x) && x.tag.empty(), "u4",
          "not a list, cut off or empty refused; an empty list is one without releases");

    Check(Sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "u5", "SHA-256");
    std::printf("%d failures\n", g_failures);
    return g_failures;
}
