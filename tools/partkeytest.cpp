// A gun part known by a small shared key (src/partkey.h, issue #46), without the game: taken for the ACOG's part only while the ACOG's body was drawn
// lately. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the rule: a row placed like nothing always taken; the laser's 12/0 on a gun with no ACOG (its body never drawn, or last drawn 3 frames and more
//      ago) not the reticle; the M416 with its ACOG (its body drawn this frame, 1 and 2 frames ago) the reticle; a body frame a thread ahead
//   2  a run of frames as #28's bench saw them: the UMP-45 with its laser (12/0 every frame, no 9273/12): never taken; the M416 with its ACOG (9273/12
//      then 12/0 each frame): every frame; a switch from the M416 to the UMP-45: taken for the 2 frames after, then never
//   3  skin.cpp: the lookup (FindArmDraw) and fpbatchlog's tag (FpBatchKind) both by the rule, the body's frame kept at DrawIndexed's first step
//   4  skin.cpp: fpbatchlog tags every key of a kHeldSights row 'S', after the M416's parts and the launcher (issue #45)
// Usage: partkeytest (from the project's folder, for 3)

#include <cstdarg>
#include <cstdio>
#include <string>

#include "../src/partkey.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

void Rule() {
    printf("1  the rule\n");
    Check(partkey::Taken(false, false, 0, 500) && partkey::Taken(false, true, 3, 500), "a row placed like nothing: always taken (the ACOG's body itself, the launcher's parts)");
    Check(!partkey::Taken(true, false, 0, 500) && !partkey::Taken(true, false, 500, 500), "the laser's 12/0, the ACOG's body never drawn: not the reticle");
    Check(partkey::Taken(true, true, 500, 500) && partkey::Taken(true, true, 499, 500) && partkey::Taken(true, true, 498, 500), "the body drawn this frame, 1 or 2 ago: the reticle");
    Check(!partkey::Taken(true, true, 497, 500) && !partkey::Taken(true, true, 10, 500), "the body last drawn 3 frames ago or long before: not");
    Check(partkey::Taken(true, true, 501, 500), "a body frame a thread ahead (the frame turning over): drawn just now");
}

// Frames of draws: each frame, whether the ACOG's body is drawn before its parts; the 12/0's taken frames counted.
struct Run {
    bool seen = false;
    uint32_t bodyFrame = 0, frame = 1000, taken = 0, frames = 0;
    void Frame(bool body) {
        ++frame;
        if (body) {
            seen = true;
            bodyFrame = frame;
        }
        ++frames;
        taken += partkey::Taken(true, seen, bodyFrame, frame);
    }
};

void Runs() {
    printf("2  frames as the bench drew them\n");
    Run ump;
    for (int i = 0; i < 300; ++i)
        ump.Frame(false);
    Check(ump.taken == 0, "the UMP-45 with its laser: 12/0 in %u frames, taken in %u", ump.frames, ump.taken);
    Run m416;
    for (int i = 0; i < 300; ++i)
        m416.Frame(true);
    Check(m416.taken == m416.frames, "the M416 with its ACOG: the reticle in %u of %u frames", m416.taken, m416.frames);
    Run swap = m416;
    swap.taken = swap.frames = 0;
    for (int i = 0; i < 100; ++i)
        swap.Frame(false);
    Check(swap.taken == 2, "from the M416 to the UMP-45: taken the 2 frames after, then never (%u)", swap.taken);
}

std::string ReadSource(const char* path) {
    std::string s;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return s;
    char buffer[65536];
    for (size_t n; (n = fread(buffer, 1, sizeof(buffer), f)) > 0;)
        s.append(buffer, n);
    fclose(f);
    std::string out;
    for (char c : s)
        if (c != '\r')
            out += c;
    return out;
}

void Wiring() {
    printf("3  skin.cpp\n");
    const std::string src = ReadSource("src/skin.cpp");
    const bool find = src.find("    for (const ArmDraw& d : kGunPartDraws)\n        if (d.key == key && PartTaken(d))\n            return &d;") != std::string::npos;
    const bool tag = src.find("    for (const ArmDraw& d : kGunPartDraws)\n        if (d.key == key && PartTaken(d))\n            return 'P';") != std::string::npos;
    const size_t hook = src.find("void DrawIndexed(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {");
    const size_t kept = src.find("g_scopeBodyFrame.store(g_frameSerial.load(std::memory_order_relaxed)", hook);
    const size_t firstUse = src.find("FpBatchKind(DrawKey{count, start, base})", hook);
    const bool first = hook != std::string::npos && kept != std::string::npos && firstUse != std::string::npos && kept < firstUse;
    int plain = 0;
    for (size_t at = src.find("for (const ArmDraw& d : kGunPartDraws)\n        if (d.key == key)\n"); at != std::string::npos;
         at = src.find("for (const ArmDraw& d : kGunPartDraws)\n        if (d.key == key)\n", at + 1))
        ++plain;
    Check(!src.empty() && find && tag && first && plain == 0, "read %d; FindArmDraw by the rule %d; FpBatchKind by it %d; the body's frame kept before either %d; a lookup by key alone left %d",
          !src.empty(), find, tag, first, plain);

    // 4 (issue #45): fpbatchlog tags a sight row's draws 'S': every key of a kHeldSights row (body, depth, glass, own marks, parts), only after
    // the M416's own parts ('P', its ACOG included) and the launcher, so a key already known as something else keeps its letter.
    printf("4  skin.cpp: a sight row's draws tagged S\n");
    const size_t fn = src.find("char FpBatchKind(const DrawKey& key) {");
    const size_t end = fn == std::string::npos ? fn : src.find("\n}\n", fn);
    const std::string body = fn == std::string::npos || end == std::string::npos ? std::string() : src.substr(fn, end - fn);
    const bool keys = src.find("const DrawKey keys[] = {sight.body, sight.depth, sight.glass, sight.ownMarks, sight.parts[0], sight.parts[1]};") != std::string::npos &&
                      src.find("if (k.indexCount && k.indexCount == key.indexCount && k.startIndex == key.startIndex)") != std::string::npos;
    const size_t p = body.find("return 'P';"), l = body.find("return 'L';"), sAt = body.find("return 'S';");
    const bool loop = body.find("for (const HeldSight& sight : kHeldSights)\n        if (SightKey(sight, key))\n            return 'S';") != std::string::npos;
    Check(!body.empty() && keys && loop && p != std::string::npos && l != std::string::npos && sAt != std::string::npos && p < sAt && l < sAt,
          "FpBatchKind found %d; every key of a row (empty ones skipped) %d; the rows' loop returns S %d; S after P %d and after L %d", !body.empty(), keys, loop,
          p != std::string::npos && sAt != std::string::npos && p < sAt, l != std::string::npos && sAt != std::string::npos && l < sAt);
}

}  // namespace

int main() {
    Rule();
    Runs();
    Wiring();
    printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
