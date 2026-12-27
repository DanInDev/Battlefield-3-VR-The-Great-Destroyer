#pragma once
// The game's zoomed eye with a sight on a gun, worked out from the game's own data, for a sight row no recording has: the sum, what it was found on, what it
// was used on (src/rx01.h's four on the police's guns, src/eotechrows.h's six, src/sightlines.h's AK-74M), and what the game then had there, read after
// those rows were written (the EoTech's on the MP7 isn't read yet: kUnread). tools/sightrowstest.cpp runs it; docs/research/g3a3-sights.md, "The zoomed eye
// worked out from the game's data", tells how it was found. Pure, no game.
//
// Zoomed, the game poses the gun by its zoom's own pose changed by numbers in the gun's blueprint, WeaponZoomedOffsetX, Y and Z (WeaponOffsetData, each
// from -1 to 1): the gun's own, and one set for each sight that fits it. On the gun's frame (its Wep_Root: x left, y up, z to the muzzle) that moves the
// zoomed eye, in proportion on each side of 0 and by the same amounts on every gun: a whole unit of Z above 0 takes it 6.20 cm toward the stock, a unit
// below 0 7.62 cm toward the muzzle; a unit of Y above 0 4.32 cm down, a unit below 0 8.93 cm up (two amounts each, as a pose blended toward one end or
// the other would have it: believed, not proven). So the eye with a sight is the eye with the gun's irons moved by the difference of the two offsets.

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace zoomeye {

// ---- The sum ----
inline constexpr float kBack = 0.0620f, kAhead = 0.0762f;  // a unit of Z above 0, below 0
inline constexpr float kDown = 0.0432f, kUp = 0.0893f;     // a unit of Y above 0, below 0
constexpr float AlongBy(float offsetZ) {
    return offsetZ > 0.0f ? -kBack * offsetZ : -kAhead * offsetZ;
}
constexpr float UpBy(float offsetY) {
    return offsetY > 0.0f ? -kDown * offsetY : -kUp * offsetY;
}

// ---- The guns: its colour draw's index count (skin.cpp's HeldKind::bodyIndices), its blueprint (as gamesounds --dump writes it:
// build\gamesounds\ebx\<dump>.txt), its own offsets there, and its irons' zoomed eye on its frame, MEASURED in the game to a millimetre
// (docs/research/other-guns.md, aks74u.md, ump45.md, m249.md, street-guns.md) ----
struct Gun {
    const char* name;
    unsigned body;
    const char* dump;
    float ownY, ownZ;
    float eyeY, eyeZ;
};
inline constexpr Gun kGuns[] = {
    {"AN-94", 16188, "weapons_an94_an94", 0.0f, 0.0f, 0.092f, 0.127f},
    {"AKS-74u", 17991, "weapons_aks74u_aks74u", 0.0f, 0.0f, 0.074f, 0.127f},
    {"G3A3", 23064, "weapons_g3a3_g3a3", 0.0f, 0.666f, 0.109f, 0.126f},
    {"M4A1", 22194, "weapons_m4a1_m4a1", -0.008f, 0.0f, 0.096f, 0.134f},
    {"M249", 24291, "weapons_m249_m249", 0.0f, 0.0f, 0.093f, 0.088f},
    {"UMP-45", 19314, "weapons_ump45_ump45", 0.0f, 0.0f, 0.097f, 0.080f},
    {"G36C", 21105, "weapons_g36c_g36c", -0.006f, 0.0f, 0.106f, 0.101f},
    {"SG 553", 17937, "weapons_sg553lb_sg553lb", 0.0f, 0.0f, 0.067f, 0.135f},
    {"P90", 16398, "weapons_p90_p90", 0.0f, 0.0f, 0.113f, 0.204f},
    {"F2000", 18720, "weapons_f2000_f2000", 0.0f, 0.0f, 0.110f, 0.120f},
    {"AK-74M", 21723, "weapons_ak74m_ak74", 0.0f, 0.0f, 0.070f, 0.127f},
    {"MP7", 24186, "weapons_mp7_mp7", 0.0f, 0.0f, 0.056f, 0.074f},  // (Night Shift's: its EoTech's row, kUnread)
};
constexpr bool Same(const char* a, const char* b) {
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}
constexpr const Gun* GunNamed(const char* name) {
    for (const Gun& g : kGuns)
        if (Same(g.name, name))
            return &g;
    return nullptr;
}
struct Eye {
    float y, z;
};
constexpr Eye WorkedOut(const Gun& g, float offsetY, float offsetZ) {
    return {g.eyeY + UpBy(offsetY) - UpBy(g.ownY), g.eyeZ + AlongBy(offsetZ) - AlongBy(g.ownZ)};
}

// ---- The sights MEASURED zoomed on a gun in the game: each one's offsets in the gun's blueprint, and the zoomed eye as it was read, in the bone of a mesh of
// the sight's (its socket's place on Wep_Root, from the same blueprint) or on the gun's frame itself (marks nullptr) ----
struct Measured {
    const char* gun;
    const char* sight;
    const char* unlock;
    float offsetY, offsetZ;
    const char* marks;
    float socketY, socketZ;
    float eyeY, eyeZ;
};
inline constexpr Measured kMeasured[] = {
    // On the AN-94, 2026-11-05 (other-guns.md's table of sights; tools/scopemarks.ps1's rows).
    {"AN-94", "PSO-1", "u_an94_pso-1", -0.391f, 0.666f, "pso-1_zoom_1p_mesh", 0.0940f, 0.3667f, 0.0329f, -0.2812f},
    {"AN-94", "PKS-07", "u_an94_pks-07", -0.414f, 0.444f, "pks-07_zoom_1p_mesh", 0.0940f, 0.3853f, 0.0349f, -0.2860f},
    {"AN-94", "PK-A", "u_an94_pka", -0.343f, 0.0f, "pka_zoom_1p_mesh", 0.0940f, 0.3811f, 0.0285f, -0.2543f},
    {"AN-94", "PK-AS", "u_an94_pk-as", -0.509f, -0.038f, "pkas_reticule_1p_mesh", 0.0940f, 0.5656f, 0.0434f, -0.4359f},
    {"AN-94", "Kobra", "u_an94_kobra", -0.473f, -0.2f, "kobra_reticule_1p_mesh", 0.0940f, 0.5656f, 0.0402f, -0.4236f},
    // Uprising, 2026-12-02 (src/sightlines.h); Comrades, 2026-12-16 (build\survey\dima_a3_pka_lines.txt, its five zoomed lines).
    {"AKS-74u", "Kobra", "u_aks74u_kobra", -0.388f, 0.873f, "kobra_reticule_1p_mesh", 0.0689f, 0.5128f, 0.0397f, -0.4404f},
    {"AKS-74u", "PK-A", "u_aks74u_pka", -0.258f, 1.0f, nullptr, 0.0f, 0.0f, 0.097f, 0.065f},
    // Uprising, 2026-12-02 (src/rx01.h).
    {"G3A3", "RX01", "u_g3a3_rx01", -0.284f, 0.156f, "rx01_reticule_small_1p_mesh", 0.0969f, 0.5602f, 0.0373f, -0.4026f},
    // Operation Swordbreaker, 2026-11-13 (tools/scopemarks.ps1) and 2026-11-19 (m249.md).
    {"M4A1", "EoTech", "u_m4a1_eotech", 0.155f, 0.398f, "eotech_reticule_1p_mesh", 0.0548f, 0.5244f, 0.0338f, -0.4145f},
    {"M249", "ACOG", "u_m249_acog", -0.185f, -0.15f, nullptr, 0.0f, 0.0f, 0.110f, 0.100f},
};
// What the game had, read zoomed with the sight on the gun: the marks' own draw (its count and start, as glassdump names it), the zoomed eye in its bone 0
// (its readings' mean, up and along) and the zoomed view's forward there (its mean over the zoomed lines, up: the z is 1), and the lines themselves
// (build\survey\<record>).
struct Read {
    const char* record;
    const char* marks;
    float eyeY, eyeZ, forwardY;
};
// ---- The rows WORKED OUT, and then read in the game (Comrades, 2026-12-16, 09:06 to 09:22, after every one had been written): what the gun's blueprint says of
// the sight there (its offsets, its marks' mesh and socket on Wep_Root, its ZoomRenderFov, and the FOV the game zooms the world to with it: its aiming
// controller's zoom level), and what was read ----
struct Sight {
    const char* gun;
    const char* sight;
    const char* unlock;
    const char* marks;
    float offsetY, offsetZ;
    float renderFov, worldFov;
    float socket[3];
    Read read;
};
inline constexpr Sight kSights[] = {
    {"UMP-45", "RX01", "u_ump45_rx01", "rx01_reticule_small_1p_mesh", -0.235f, -0.736f, 17.0f, 40.0f, {0.0f, 0.0810f, 0.4375f},
     {"ump45_RX01_glass.txt", "60/0", 0.0366f, -0.3014f, -0.0078f}},
    {"G36C", "RX01", "u_g36c_rx_01", "rx01_reticule_small_1p_mesh", -0.242f, -0.625f, 17.0f, 40.0f, {0.0f, 0.0927f, 0.4331f},
     {"g36c_RX01_glass.txt", "60/0", 0.0343f, -0.2845f, -0.0009f}},
    {"SG 553", "RX01", "u_sg553lb_rx01", "rx01_reticule_small_1p_mesh", -0.127f, -0.813f, 17.0f, 40.0f, {-0.0023f, 0.0432f, 0.5140f},
     {"sg553_RX01_glass.txt", "60/0", 0.0352f, -0.3171f, -0.0028f}},
    {"P90", "RX01", "u_p90_rx01", "rx01_reticule_small_1p_mesh", -0.109f, -0.011f, 17.0f, 40.0f, {0.0f, 0.0865f, 0.4723f},
     {"p90_RX01_glass.txt", "60/0", 0.0366f, -0.2681f, -0.0088f}},
    {"UMP-45", "EoTech", "u_ump45_eotech", "eotech_reticule_small_1p_mesh", -0.231f, -0.223f, 20.0f, 32.0f, {0.0f, 0.0810f, 0.4375f},
     {"ump45_EoTech_glass.txt", "324/0", 0.0365f, -0.3405f, -0.0080f}},
    {"G36C", "EoTech", "u_g36c_eotech", "eotech_reticule_small_1p_mesh", -0.238f, 1.0f, 15.0f, 32.0f, {0.0f, 0.0927f, 0.4331f},
     {"g36c_EoTech_glass.txt", "324/0", 0.0341f, -0.3942f, -0.0009f}},
    {"SG 553", "EoTech", "u_sg553lb_eotech", "eotech_reticule_small_1p_mesh", -0.122f, -0.139f, 20.0f, 32.0f, {-0.0023f, 0.0432f, 0.5140f},
     {"sg553_EoTech_glass.txt", "324/0", 0.0349f, -0.3685f, -0.0028f}},
    {"P90", "EoTech", "u_p90_eotech", "eotech_reticule_small_1p_mesh", -0.105f, 0.61f, 21.5f, 32.0f, {0.0f, 0.0865f, 0.4723f},
     {"p90_EoTech_glass.txt", "324/0", 0.0365f, -0.3059f, -0.0088f}},
    {"F2000", "EoTech", "u_f2000_eotech", "eotech_reticule_small_1p_mesh", -0.112f, 0.185f, 20.0f, 32.0f, {0.0f, 0.0876f, 0.4626f},
     {"f2000_EoTech_glass.txt", "324/0", 0.0326f, -0.3544f, 0.0031f}},
    {"AK-74M", "Kobra", "u_ak74m_kobra", "kobra_reticule_1p_mesh", -0.408f, 0.209f, 18.0f, 40.0f, {0.0f, 0.0665f, 0.6883f},
     {"ak74m_Kobra_glass.txt", "18/0", 0.0401f, -0.5745f, 0.0002f}},
};
// ---- The rows WORKED OUT and not read in the game yet: the same, with nothing read (no recording: nullptr, and what its marks' own draw will be there) ----
// The EoTech on the MP7 (Night Shift's kit, Kaffarov's drops): its aiming controller the UMP-45's, the P90's and the F2000's (aim_fastmove_eotech).
inline constexpr Sight kUnread[] = {
    {"MP7", "EoTech", "u_mp7_eotech", "eotech_reticule_small_1p_mesh", -0.213f, -0.191f, 22.0f, 32.0f, {0.0f, 0.0409f, 0.3471f},
     {nullptr, "324/0", 0.0f, 0.0f, 0.0f}},
};
constexpr bool IsRead(const Sight& s) {
    return s.read.record != nullptr;
}
// A gun outside the fit, its irons never zoomed through: the AS Val, whose Kobra was, in Comrades on 2026-12-12 (src/sightlines.h: the eye 58.49 cm behind
// its marks). Its eye taken back by the Kobra's own offset is where its irons' would be; the AK family's all have theirs at z 0.127 (the RPK-74M, the
// AN-94, the AEK-971, the AK-74M, the AKS-74u).
inline constexpr const char* kAsValDump = "weapons_asval_asval";
inline constexpr Sight kAsValKobra{"AS Val", "Kobra", "u_asval_kobra_sp_paris", "kobra_reticule_1p_mesh", -0.5f, -0.344f, 18.0f, 40.0f, {0.0f, 0.0635f, 0.7380f},
                                   {"ASVal_zoom2.txt", "18/0", 0.0402f, -0.5849f, -0.0001f}};
inline constexpr float kAkFamilyZ = 0.127f;
constexpr const Sight* SightOn(const char* gun, const char* sight) {
    for (const Sight& s : kSights)
        if (Same(s.gun, gun) && Same(s.sight, sight))
            return &s;
    for (const Sight& s : kUnread)
        if (Same(s.gun, gun) && Same(s.sight, sight))
            return &s;
    return nullptr;
}
// How far behind its marks the sum has the zoomed eye, and how high over their bone.
constexpr float DistanceBack(const Gun& g, const Sight& s) {
    return s.socket[2] - WorkedOut(g, s.offsetY, s.offsetZ).z;
}
constexpr float HeightOver(const Gun& g, const Sight& s) {
    return WorkedOut(g, s.offsetY, s.offsetZ).y - s.socket[1];
}
// Where the game's own zoomed view, as read, goes through the marks' plane (z 0 of their bone): how high there.
constexpr float ViewAtMarks(const Read& r) {
    return r.eyeY - r.eyeZ * r.forwardY;
}

// ---- A blueprint as gamesounds --dump writes it: its objects, each "#<number> <Type> <guid>" at the margin with its fields under it ----
class Blueprint {
public:
    bool Read(const std::string& path) {
        std::ifstream f(path);
        int now = -1;
        for (std::string line; std::getline(f, line);) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            int number = 0;
            char type[128] = {};
            if (std::sscanf(line.c_str(), "#%d %127s", &number, type) == 2) {
                now = number;
                objects_[now].type = type;
            } else if (now >= 0) {
                objects_[now].lines.push_back(line.substr(std::min(line.find_first_not_of(' '), line.size())));
            }
        }
        return !objects_.empty();
    }
    // The gun's own offsets: the object that isn't a sight's modifier and names its WeaponOffsetData.
    bool Own(float& y, float& z) const {
        for (const auto& [n, o] : objects_)
            if (o.type != "WeaponAnimationConfigurationModifier" && Offsets(o, y, z))
                return true;
        return false;
    }
    // A sight's (its unlock's) modifiers: its offsets, its ZoomRenderFov, its aiming controller (the gun's own where it has none).
    struct Modifiers {
        bool offsets = false, fov = false;
        float y = 0.0f, z = 0.0f, renderFov = 0.0f;
        std::string controller;
    };
    Modifiers Of(const std::string& unlock) const {
        Modifiers out;
        for (const auto& [n, o] : objects_) {
            if (o.type != "WeaponAimingSimulationModifier")
                for (const std::string& line : o.lines)
                    if (out.controller.empty() && line.rfind("AimingController: -> ", 0) == 0)
                        out.controller = Last(line);
        }
        for (const auto& [n, o] : objects_)
            for (size_t i = 0; i + 1 < o.lines.size(); ++i) {
                if (o.lines[i].rfind("UnlockAsset: -> ", 0) != 0 || Last(o.lines[i]) != unlock || o.lines[i + 1].rfind("Modifiers: [", 0) != 0)
                    continue;
                for (size_t k = i + 2; k < o.lines.size() && !o.lines[k].empty() && o.lines[k][0] == '['; ++k) {
                    const Object* m = Named(o.lines[k]);
                    if (!m)
                        continue;
                    if (m->type == "WeaponAnimationConfigurationModifier")
                        out.offsets = Offsets(*m, out.y, out.z);
                    else if (m->type == "WeaponZoomModifier")
                        out.fov = Number(*m, "ZoomRenderFov", out.renderFov);
                    else if (m->type == "WeaponAimingSimulationModifier")
                        for (const std::string& line : m->lines)
                            if (line.rfind("AimingController: -> ", 0) == 0)
                                out.controller = Last(line);
                }
            }
        return out;
    }
    // Where a sight's mesh sits (its socket object whose zoomed or unzoomed mesh it is): its bone and place, its forward.
    bool Socket(const std::string& unlock, const std::string& mesh, std::string& bone, float* at, float* forward) const {
        for (const auto& [n, o] : objects_) {
            if (o.type != "SocketData")
                continue;
            bool mine = false;
            std::string on;
            for (const std::string& line : o.lines) {
                if (line.rfind("UnlockAsset: -> ", 0) == 0)
                    mine = Last(line) == unlock;
                else if (line.rfind("BoneName: ", 0) == 0)
                    on = line.substr(10);
            }
            if (!mine)
                continue;
            for (const std::string& line : o.lines) {
                const Object* s = Named(line);
                if (!s || s->type != "WeaponRegularSocketObjectData")
                    continue;
                bool its = false;
                for (const std::string& l : s->lines)
                    its = its || ((l.rfind("Asset1p: -> ", 0) == 0 || l.rfind("Asset1pzoom: -> ", 0) == 0) && Last(l) == mesh);
                if (its && Vec3(*s, "trans: Vec3", at) && Vec3(*s, "forward: Vec3", forward)) {
                    bone = on;
                    return true;
                }
            }
        }
        return false;
    }
    // The first line of any object that starts with the text (its end), "" none: a zoom level's FieldOfView.
    std::string First(const std::string& text) const {
        for (const auto& [n, o] : objects_)
            for (const std::string& line : o.lines)
                if (line.rfind(text, 0) == 0)
                    return line.substr(text.size());
        return {};
    }
    // An aiming controller's zoom levels, their files' names in order.
    std::vector<std::string> ZoomLevels() const {
        std::vector<std::string> out;
        for (const auto& [n, o] : objects_)
            for (size_t i = 0; i < o.lines.size(); ++i)
                if (o.lines[i].rfind("ZoomLevels: [", 0) == 0)
                    for (size_t k = i + 1; k < o.lines.size() && !o.lines[k].empty() && o.lines[k][0] == '['; ++k)
                        out.push_back(Last(o.lines[k]));
        return out;
    }

private:
    struct Object {
        std::string type;
        std::vector<std::string> lines;  // without their leading spaces
    };
    // The last part of a reference's path: "-> weapons/ump45/u_ump45_rx01 / <guid>" -> u_ump45_rx01.
    static std::string Last(const std::string& line) {
        const size_t from = line.find("-> ");
        if (from == std::string::npos)
            return {};
        const size_t end = line.find(" / ", from), stop = end == std::string::npos ? line.size() : end;
        const size_t slash = line.rfind('/', stop - 1);
        return line.substr(slash == std::string::npos || slash < from ? from + 3 : slash + 1, stop - (slash == std::string::npos || slash < from ? from + 3 : slash + 1));
    }
    // The object a line names ("... -> #48 WeaponOffsetData"); nullptr: none.
    const Object* Named(const std::string& line) const {
        const size_t at = line.find("-> #");
        int n = 0;
        if (at == std::string::npos || std::sscanf(line.c_str() + at, "-> #%d", &n) != 1)
            return nullptr;
        const auto it = objects_.find(n);
        return it == objects_.end() ? nullptr : &it->second;
    }
    static bool Number(const Object& o, const char* name, float& out) {
        const std::string head = std::string(name) + ": ";
        for (const std::string& line : o.lines)
            if (line.rfind(head, 0) == 0)
                return std::sscanf(line.c_str() + head.size(), "%f", &out) == 1;
        return false;
    }
    bool Offsets(const Object& o, float& y, float& z) const {
        for (const std::string& line : o.lines)
            if (line.rfind("WeaponOffsetModuleData: -> #", 0) == 0)
                if (const Object* d = Named(line))
                    return Number(*d, "WeaponZoomedOffsetY", y) && Number(*d, "WeaponZoomedOffsetZ", z);
        return false;
    }
    static bool Vec3(const Object& o, const char* header, float* out) {
        for (size_t i = 0; i + 3 < o.lines.size(); ++i)
            if (o.lines[i] == header)
                return std::sscanf(o.lines[i + 1].c_str(), "x: %f", out) == 1 && std::sscanf(o.lines[i + 2].c_str(), "y: %f", out + 1) == 1 &&
                       std::sscanf(o.lines[i + 3].c_str(), "z: %f", out + 2) == 1;
        return false;
    }
    std::map<int, Object> objects_;
};

}  // namespace zoomeye
