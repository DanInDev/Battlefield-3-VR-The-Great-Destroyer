// What the others see of a VR player, bfvr-sync's skeleton.lua and posesend.lua run in VU's own lua.dll against a made-up soldier (#21). SKIPs without VU.
// The soldier: a root, both arms straight ahead, the hands' knuckles, the gun with its magazine. Not how it looks: that the bones go where the flags
// say. What the real skeleton does with them is the bench's.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
}
std::string ReadText(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

struct Case {
    const char* what;
    const char* lua;  // returns true, or anything else (told)
};

const char* const kGame = R"lua(
function Vec3(x, y, z) return { x = x, y = y, z = z } end
function Vec4(x, y, z, w) return { x = x, y = y, z = z, w = w } end
function Quat(x, y, z, w) return { x = x, y = y, z = z, w = w } end
function QuatTransform(r, t) return { rotation = r, transAndScale = t } end
T = 0
os.clock = function() return T end -- (the skeleton's clock: a case moves it)
SharedUtils = { GetTimeMS = function() return 0 end }
-- the bones: [id] = { name, parent, place under it }
local list = { [0] = { 'Reference', -1, 0, 0, 0 }, [4] = { 'Hips', 0, 0, 0.9, 0 }, [5] = { 'Spine', 4, 0, 0.1, 0 }, [7] = { 'Spine2', 5, 0, 0.3, 0 },
	[8] = { 'LeftShoulder', 7, 0.05, 0.1, 0 }, [9] = { 'LeftArm', 8, 0.13, 0, 0 }, [11] = { 'LeftForeArm', 9, 0.05, -0.2, 0.18 }, [12] = { 'LeftForeArmRoll', 11, -0.025, 0.05, 0.12 }, [14] = { 'LeftHand', 12, -0.025, 0.05, 0.12 },
	[43] = { 'Neck', 7, 0, 0.2, 0 }, [45] = { 'Head', 43, 0, 0.1, 0 }, [210] = { 'CameraJoint', 45, 0, 0.05, 0.08 },
	[120] = { 'RightShoulder', 7, -0.05, 0.1, 0 }, [121] = { 'RightArm', 120, -0.13, 0, 0 }, [123] = { 'RightForeArm', 121, -0.05, -0.2, 0.18 }, [124] = { 'RightForeArmRoll', 123, 0.025, 0.05, 0.12 }, [126] = { 'RightHand', 124, 0.025, 0.05, 0.12 },
	[155] = { 'Wep_Root', 0, -0.15, 1.3, 0.45 }, [161] = { 'Wep_Mag', 155, 0, -0.02, 0.12 }, [162] = { 'Wep_Mag_Ammo', 155, 0, 0.01, 0.12 } }
-- (the left hand's palm to its right, the thumb up, the fingers ahead; the right hand its mirror image)
local function hand(wrist, first)
	for i, f in ipairs({ { 'Index', 0.03, first[1] }, { 'Middle', 0.01, first[2] }, { 'Ring', -0.01, first[3] }, { 'Pinky', -0.03, first[4] } }) do
		list[f[3]] = { f[1] .. '1', wrist, 0, f[2], 0.09 }
		list[f[3] + 1] = { f[1] .. '2', f[3], 0, 0, 0.04 }
		list[f[3] + 2] = { f[1] .. '3', f[3] + 1, 0, 0, 0.03 }
	end
	list[first[5]] = { 'Thumb2', wrist, 0, 0.05, 0.03 }
	list[first[5] + 1] = { 'Thumb3', first[5], 0, 0, 0.03 }
end
hand(14, { 31, 16, 21, 26, 36 })
hand(126, { 143, 128, 133, 138, 148 })
local hierarchy, boneNames = {}, {}
for i = 0, 212 do
	hierarchy[i + 1], boneNames[i + 1] = list[i] and list[i][2] or 0, list[i] and list[i][1] or ('bone' .. i)
end
if noMagazineBone then boneNames[162] = 'other' end
ResourceManager = { SearchForDataContainer = function() return {} end }
SkeletonAsset = function() return { hierarchy = hierarchy, boneNames = boneNames } end
function newSoldier()
	local s = { instanceId = {}, authoritativeYaw = 0, writes = {}, now = {} }
	s.worldTransform = { trans = Vec3(0, 0, 0), left = Vec3(1, 0, 0), up = Vec3(0, 1, 0), forward = Vec3(0, 0, 1) }
	for i = 0, 212 do
		local b = list[i] or { '', 0, 0, 0, 0 }
		s.now[i] = QuatTransform(Quat(0, 0, 0, 1), Vec4(b[3], b[4], b[5], 1))
	end
	s.ragdollComponent = { GetLocalTransform = function(_, i) return s.now[i] end,
		SetLocalTransform = function(_, i, qt) s.now[i], s.writes[i] = qt, true end }
	function s.world(i)
		local qt = s.now[i]
		local r, t = Q.ofQuat(qt.rotation), Q.v(qt.transAndScale.x, qt.transAndScale.y, qt.transAndScale.z)
		if hierarchy[i + 1] < 0 then return r, t end
		local pr, pt = s.world(hierarchy[i + 1])
		return Q.mul(pr, r), Q.add(pt, Q.rotate(pr, t))
	end
	function s.bend(i) local r = s.now[i].rotation return math.deg(2 * math.atan(r.z, r.w)) end
	return s
end
parts = { head = true, lean = false, left = true, right = true, wrists = true }
function posed(flags, pulls, s)
	s = s or newSoldier()
	S.newFrame()
	local said = S.apply(s, { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = Q.v(0.1, -0.25, 0.4), right = Q.v(-0.1, -0.2, 0.4), flags = flags,
		fingers = pulls }, parts)
	return s, said
end
-- One arm posed with the hand at `hand` (from the eye): its shoulder, elbow and hand, and how far the elbow hangs out of straight down (degrees).
function armOf(s, side)
	local a, e, h = side == 'left' and 9 or 121, side == 'left' and 11 or 123, side == 'left' and 14 or 126
	local _, S0 = s.world(a) local _, E = s.world(e) local _, H = s.world(h)
	local dir = Q.unit(Q.sub(H, S0))
	local function flat(v) return Q.unit(Q.sub(v, Q.scale(dir, Q.dot(v, dir)))) end
	local c = Q.dot(flat(Q.sub(E, S0)), flat(Q.v(0, -1, 0)))
	return S0, E, H, math.deg(math.acos(math.max(-1, math.min(1, c))))
end
function hold(s, left, right, turns)
	T = T + 1 / 72 S.newFrame()
	S.apply(s, { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = left, right = right, flags = 3, turns = turns, calmState = s.calm }, parts)
	return s
end
function near(a, b, within) return Q.length(Q.sub(a, b)) < within end
)lua";

const Case kCases[] = {
    {"o1 the gun on the sling: the right hand opens and makes a fist as the controller's squeezed (before: stayed curled round no grip)",
     R"lua(local open = posed(3 + 8 + 64, { 0, 0, 0, 0 }) local fist = posed(3 + 8 + 64, { 0, 0, 1, 1 })
return math.abs(open.bend(128) - 5) < 1 and math.abs(fist.bend(128) - 80) < 1 and math.abs(fist.bend(143) - 80) < 1 and math.abs(fist.bend(148) - 35) < 1
	or string.format('open %.0f, fist %.0f %.0f %.0f', open.bend(128), fist.bend(128), fist.bend(143), fist.bend(148)))lua"},
    {"o2 the item in the left hand (flag 128): the right's free too",
     "local s = posed(3 + 8 + 128, { 1, 1, 1, 0 }) return math.abs(s.bend(133) - 80) < 1 or s.bend(133)"},
    {"o3 the gun in the right hand: its grip fingers left to the animation, the trigger finger alone",
     "local s = posed(3 + 8 + 16, { 1, 0, 1, 1 }) return s.writes[143] and not s.writes[128] and not s.writes[148] and not s.writes[16] or 'written'"},
    {"o4 the magazine out and in the left hand: at that hand's palm, its rounds with it, upright with its front ahead",
     R"lua(local s, said = posed(3 + 8 + 2048 + 8192, { 1, 0, 1, 0 })
local _, wrist = s.world(14) local _, knuckle = s.world(16) local r, mag = s.world(161) local _, rounds = s.world(162)
local palm = Q.add(wrist, Q.scale(Q.sub(knuckle, wrist), S.palmK))
local up, ahead = Q.rotate(r, Q.v(0, 1, 0)), Q.rotate(r, Q.v(0, 0, 1))
return near(mag, palm, 0.06) and near(Q.sub(rounds, mag), Q.scale(up, 0.03), 0.001) and up.y > 0.8 and ahead.z > 0.8 and string.find(said, 'mag left', 1, true) ~= nil
	or string.format('%s: %.1f cm off, up %.2f ahead %.2f', said, 100 * Q.length(Q.sub(mag, palm)), up.y, ahead.z))lua"},
    {"o5 ... and in the right (flag 4096), that hand's fingers round it",
     R"lua(local s, said = posed(3 + 8 + 4096 + 8192, { 0, 0, 1, 0 }) local _, wrist = s.world(126) local _, mag = s.world(161)
return near(mag, wrist, 0.12) and math.abs(s.bend(128) - 40) < 1 or said .. s.bend(128))lua"},
    {"o6 the hand's fingers go round the magazine, not through it into a fist",
     "local s = posed(3 + 8 + 2048 + 8192, { 1, 1, 1, 0 }) return math.abs(s.bend(16) - 40) < 1 and math.abs(s.bend(31) - 40) < 1 or s.bend(16)"},
    {"o7 out and in neither hand: out of sight, with the mark that keeps it through the animation",
     "local s, said = posed(3 + 8 + 8192, { 0, 0, 1, 0 }) local _, mag = s.world(161) return mag.y < -20 and math.abs(s.now[161].transAndScale.w - 1.0001) < 1e-6 or said"},
    {"o8 a fresh magazine in the hand while the gun has its own: the gun keeps it",
     "local s = posed(3 + 8 + 2048, { 1, 0, 1, 0 }) return not s.writes[161] or 'moved'"},
    {"o9 pushed home: left to the animation again; 'set mags off': never touched",
     R"lua(local s = posed(3 + 8 + 2048 + 8192, { 1, 0, 1, 0 }) s.writes = {} posed(3 + 8 + 16, { 1, 0, 1, 0 }, s) local after = s.writes[161]
parts.mags = false local off = posed(3 + 8 + 2048 + 8192, { 1, 0, 1, 0 }) parts.mags = nil return not after and not off.writes[161] or 'written')lua"},
    {"o10 the same pose twenty frames on: the magazine stays put (nothing adds up)",
     R"lua(local s = posed(3 + 8 + 2048 + 8192, { 1, 0, 1, 0 }) local _, a = s.world(161) for i = 1, 20 do posed(3 + 8 + 2048 + 8192, { 1, 0, 1, 0 }, s) end
local _, b = s.world(161) return near(a, b, 0.001) or Q.length(Q.sub(a, b)))lua"},
    {"o14 a spawn: the arms left to the game till the gun sits still in the hand 0.2 s, not before 1.2 s, then posed",
     R"lua(local s, w = newSoldier(), {} local at
for ms = 0, 2000, 10 do s.now[155].transAndScale.y = ms < 1500 and 1.0 + ms * 0.0003 or 1.45 if S.mayPose(s, w, 'a', false, ms) and not at then at = ms end end
return at and at >= 1690 and at <= 1730 or tostring(at))lua"},
    {"o15 a change of gun waits again; the knife or M67 at the palm, and the same gun back after it, don't",
     R"lua(local s, w = newSoldier(), {} for ms = -600, 1000, 10 do S.mayPose(s, w, 'a', false, ms) end
local settled, knife, back = S.mayPose(s, w, 'a', false, 1010), S.mayPose(s, w, 'k', true, 1020), S.mayPose(s, w, 'a', false, 1030)
local other = S.mayPose(s, w, 'b', false, 1040) local later = S.mayPose(s, w, 'b', false, 1400) later = S.mayPose(s, w, 'b', false, 1610)
return settled and knife and back and not other and later or 'got ' .. tostring(settled) .. tostring(knife) .. tostring(back) .. tostring(other) .. tostring(later))lua"},
    {"o16 a gun never still: posed after 2.5 s all the same; a new life waits again",
     R"lua(local s, w = newSoldier(), {} local at
for ms = 0, 3000, 10 do s.now[155].transAndScale.y = 1.3 + (ms // 10 % 2) * 0.02 if S.mayPose(s, w, 'a', false, ms) and not at then at = ms end end
local again = S.mayPose(newSoldier(), w, 'a', false, 3010) return at == 2510 and not again or tostring(at))lua"},
    {"o11 how often: 30 a second alone; near, as the server steps, at most 60; kept to 14 m once near",
     R"lua(return P.Rate(30, 60, nil, 60) == 30 and P.Rate(30, 60, 5, 30) == 30 and P.Rate(30, 60, 5, 60) == 60 and P.Rate(30, 60, 5, 120) == 60 and P.Rate(30, 60, 5, nil) == 30 and P.Rate('30', '45', 5, 60) == 45
	and P.Rate(30, 60, 13, 60, false) == 30 and P.Rate(30, 60, 13, 60, true) == 60 and P.Rate(30, 60, 15, 60, true) == 30)lua"},
    {"o12 the frame nearest the time: 72 fps gives 36 a second (24 before), 90 and 120 give 30, 20 gives each frame",
     R"lua(local function sent(fps, rate) local n, since = 0, 0 for i = 1, fps * 10 do since = since + 1 / fps if P.Due(since, 1 / fps, rate) then n, since = n + 1, 0 end end return n / 10 end
local a, b, c, d = sent(72, 30), sent(90, 30), sent(120, 30), sent(20, 30)
return math.abs(a - 36) < 0.2 and math.abs(b - 30) < 0.2 and math.abs(c - 30) < 0.2 and math.abs(d - 20) < 0.2 or a .. ' ' .. b .. ' ' .. c .. ' ' .. d)lua"},
    {"o17 the elbows hang: the animation's raised out to the side, a VR player's hands in front bring them down, the same on both sides, the hands in place",
     R"lua(local s = newSoldier() s.calm = {}
s.now[121].rotation = Quat(0, 0, -0.5, 0.866) s.now[9].rotation = Quat(0, 0, 0.5, 0.866)
local _, _, _, before = armOf(s, 'right')
for i = 1, 40 do hold(s, Q.v(0.12, -0.25, 0.35), Q.v(-0.12, -0.25, 0.35)) end
local _, le, lh, l = armOf(s, 'left') local _, re, rh, r = armOf(s, 'right')
local _, eye = s.world(210)
return before > 60 and l < 35 and r < 35 and math.abs(l - r) < 1 and near(lh, Q.add(eye, Q.v(0.12, -0.25, 0.35)), 0.002) and near(rh, Q.add(eye, Q.v(-0.12, -0.25, 0.35)), 0.002)
	or string.format('before %.0f, left %.0f right %.0f, hands %.3f %.3f', before, l, r, lh.y - eye.y, rh.y - eye.y))lua"},
    {"o18 no snap: the hand carried from the hip to over the head, across the chest and out to the side: the elbow never moves over 4 times as far as the hand",
     R"lua(local s = newSoldier() s.calm = {}
local way = { { -0.25, -0.65, -0.05 }, { -0.15, -0.25, 0.35 }, { -0.2, 0.3, 0.1 }, { 0.15, -0.2, 0.3 }, { -0.6, -0.1, 0.15 }, { -0.25, -0.6, -0.2 }, { -0.25, -0.65, -0.05 } }
local worst, at, was, wasH = 0, nil, nil, nil
for i = 1, 30 do hold(s, Q.v(0.2, -0.5, 0.1), Q.v(way[1][1], way[1][2], way[1][3])) end
for w = 1, #way - 1 do for i = 0, 99 do local k, a, b = i / 100, way[w], way[w + 1]
	hold(s, Q.v(0.2, -0.5, 0.1), Q.v(a[1] + (b[1] - a[1]) * k, a[2] + (b[2] - a[2]) * k, a[3] + (b[3] - a[3]) * k))
	local _, e, h = armOf(s, 'right')
	if was then local by = Q.length(Q.sub(e, was)) / math.max(0.004, Q.length(Q.sub(h, wasH))) if by > worst then worst, at = by, w .. ':' .. i end end
	was, wasH = e, h end end
return worst < 4 or string.format('%.1f at %s', worst, at))lua"},
    {"o19 the elbow stays a hinge: the forearm's and the upper arm's own axis across the joint is the one square to the bent arm",
     R"lua(local s = newSoldier() s.calm = {}
local function hinge() local a, e, h = armOf(s, 'right') return Q.unit(Q.cross(Q.sub(e, a), Q.sub(h, e))) end
local was, rA, rF = hinge(), (s.world(121)), (s.world(123))
local inA, inF = Q.rotate(Q.conj(rA), was), Q.rotate(Q.conj(rF), was)
for i = 1, 40 do hold(s, Q.v(0.3, -0.5, 0.1), Q.v(-0.35, -0.1, 0.25)) end
local now = hinge()
local a, f = Q.dot(Q.rotate((s.world(121)), inA), now), Q.dot(Q.rotate((s.world(123)), inF), now)
return a > 0.999 and f > 0.999 or string.format('%.3f %.3f', a, f))lua"},
    {"o20 the hand turned over: the forearm's roll bone takes half of it",
     R"lua(local h = math.sqrt(0.5) local function roll(turns) local s = newSoldier() s.calm = {} for i = 1, 40 do hold(s, Q.v(0.2, -0.2, 0.4), Q.v(-0.2, -0.2, 0.4), turns) end
	return s.now[12].rotation, s.now[14].rotation end
local a, b = roll({ 0, 0, 0, 1, 0, 0, 0, 1 }), roll({ 0, 0, h, h, 0, 0, 0, 1 })
local by = math.deg(2 * math.acos(math.min(1, math.abs(Q.dot(a, b) + a.w * b.w))))
return by > 30 and by < 60 or by)lua"},
    {"o21 a soldier turned round since the spawn, its synced yaw still the old one (the client's never changes): the hands go in front of the body as it is now",
     R"lua(local s = newSoldier() s.calm = {} s.now[0].rotation = Quat(0, 1, 0, 0)
s.worldTransform.forward, s.worldTransform.left = Vec3(0, 0, -1), Vec3(-1, 0, 0)
for i = 1, 40 do hold(s, Q.v(0.12, -0.25, 0.35), Q.v(-0.12, -0.25, 0.35)) end
local _, eye = s.world(210) local _, _, h = armOf(s, 'right') return near(h, Q.add(eye, Q.v(0.12, -0.25, -0.35)), 0.002) or h.z - eye.z)lua"},
    {"o22 the animation's hips shaken 2 mm a frame and its shoulders swung: the elbows hold still (under a fifth of it), and a crouch still comes through",
     R"lua(local s = newSoldier() s.calm = {} parts.lean, parts.calm = nil, 0.6
local worst, was, y = 0, nil, nil
for i = 1, 200 do local j = i % 2 == 0 and 0.001 or -0.001
	s.now[4] = QuatTransform(Quat(0, 0, 0, 1), Vec4(j, 0.9 + j, j, 1)) s.now[120] = QuatTransform(Quat(0, 0, j * 5, 1), Vec4(-0.05, 0.1, 0, 1))
	hold(s, Q.v(0.12, -0.25, 0.35), Q.v(-0.12, -0.25, 0.35))
	local a, e = armOf(s, 'right') if i > 100 then worst = math.max(worst, Q.length(Q.sub(e, was))) y = a.y end was = e end
for i = 1, 100 do s.now[4] = QuatTransform(Quat(0, 0, 0, 1), Vec4(0, 0.6, 0, 1)) hold(s, Q.v(0.12, -0.25, 0.35), Q.v(-0.12, -0.25, 0.35)) end
local down = armOf(s, 'right') parts.lean, parts.calm = false, nil
return worst < 0.0007 and math.abs(y - down.y - 0.3) < 0.01 or string.format('%.2f mm, crouch %.3f', worst * 1000, y - down.y))lua"},
    {"o23 lying down: the elbows on the ground, not in it",
     R"lua(local s = newSoldier() s.calm = {} s.now[4] = QuatTransform(Quat(0, 0, 0, 1), Vec4(0, -0.33, 0, 1))
for i = 1, 40 do hold(s, Q.v(0.12, -0.2, 0.25), Q.v(-0.12, -0.2, 0.25)) end
local _, l = armOf(s, 'left') local _, r = armOf(s, 'right') return l.y > 0.05 and r.y > 0.05 and l.x > r.x + 0.3 or l.y .. ' ' .. r.y)lua"},
    {"o24 'set elbows off': as before, the elbow on the animation's side",
     R"lua(local s = newSoldier() s.calm = {} parts.elbows = false s.now[121].rotation = Quat(0, 0, -0.5, 0.866)
for i = 1, 40 do hold(s, Q.v(0.12, -0.25, 0.35), Q.v(-0.12, -0.25, 0.35)) end
local _, _, _, r = armOf(s, 'right') parts.elbows = nil return r > 45 or r)lua"},
};
const Case kNoBone = {"o13 a skeleton without a magazine bone: said, nothing written, the rest of the pose as ever",
                      "local s, said = posed(3 + 8 + 2048 + 8192, { 1, 0, 1, 0 }) return string.find(said, 'no mag bone', 1, true) ~= nil and s.writes[155] and not s.writes[161] or said"};

}  // namespace

int main() {
    char local[MAX_PATH] = {};
    GetEnvironmentVariableA("LOCALAPPDATA", local, MAX_PATH);
    const std::string folder = std::string(local) + "\\VeniceUnleashed\\client\\vubin";
    SetDllDirectoryA(folder.c_str());
    HMODULE lua = LoadLibraryA((folder + "\\lua.dll").c_str());
    if (!lua) {
        printf("SKIP  o1-o24 VU's lua.dll isn't on this PC\n");
        return 0;
    }
    auto newState = reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(lua, "?luaL_newstate@@YAPAUlua_State@@XZ"));
    auto libs = reinterpret_cast<void(__cdecl*)(void*)>(GetProcAddress(lua, "?luaL_openlibs@@YAXPAUlua_State@@@Z"));
    auto load = reinterpret_cast<int(__cdecl*)(void*, const char*, size_t, const char*, const char*)>(GetProcAddress(lua, "?luaL_loadbufferx@@YAHPAUlua_State@@PBDI11@Z"));
    auto call = reinterpret_cast<int(__cdecl*)(void*, int, int, int, intptr_t, void*)>(GetProcAddress(lua, "?lua_pcallk@@YAHPAUlua_State@@HHHHP6AH0HH@Z@Z"));
    auto text = reinterpret_cast<const char*(__cdecl*)(void*, int, size_t*)>(GetProcAddress(lua, "?lua_tolstring@@YAPBDPAUlua_State@@HPAI@Z"));
    if (!newState || !libs || !load || !call || !text) {
        Check(false, "VU's lua.dll has the functions this test calls");
        return 1;
    }
    const std::string ext = "server\\mods\\bfvr-sync\\ext\\";
    const std::string math = ReadText(ext + "Client\\qmath.lua"), skeleton = ReadText(ext + "Client\\skeleton.lua"), send = ReadText(ext + "Shared\\posesend.lua");
    if (math.empty() || skeleton.empty() || send.empty()) {
        Check(false, "the Lua files read (run from the project's folder)");
        return 1;
    }
    auto run = [&](const Case& c, const char* before) {
        void* state = newState();
        libs(state);
        const std::string whole = std::string(before) + "\nQ = (function()\n" + math + "\nend)()\n" + kGame + "\nrequire = function() return Q end\nS = (function()\n" + skeleton +
                                  "\nend)()\nP = (function()\n" + send + "\nend)()\nlocal function case()\n" + c.lua +
                                  "\nend\nlocal got = case()\nif got ~= true then error('got ' .. tostring(got), 0) end\n";
        const bool ok = !load(state, whole.data(), whole.size(), "=others", nullptr) && !call(state, 0, 0, 0, 0, nullptr);
        Check(ok, c.what);
        if (!ok)
            printf("      %s\n", text(state, -1, nullptr) ? text(state, -1, nullptr) : "?");
    };
    for (const Case& c : kCases)
        run(c, "");
    run(kNoBone, "noMagazineBone = true");
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
