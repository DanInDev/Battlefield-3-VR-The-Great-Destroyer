-- A soldier's skeleton in model space, and a VR pose put on it: the head turned, both arms bent (two-bone IK) so the hands are
-- where the VR player's controllers are; the gun is attached to the right hand bone and follows it.
-- Only SetLocalTransform shows on a soldier being drawn (docs/VU-LUA.md, "Answered 2026-12-01"); its getter reads the animated
-- local pose, or what we wrote the frame before (then the stored animated one is used, so nothing compounds).
-- Bone ids from Animations/Skeletons/VeniceAntSke01; parents from the asset's hierarchy at the first use.

local Q = require('qmath')

local S = {}

S.ids = { hips = 4, spine = 5, spine2 = 7, leftarm = 9, leftforearm = 11, lefthand = 14, neck = 43, head = 45, rightarm = 121, rightforearm = 123,
	righthand = 126, weapon = 155, camera = 210 }

local parents = nil -- [bone id] = parent id (-1: the root)
local names = {}
S.error = nil

local function loadHierarchy()
	if parents ~= nil then
		return true
	end
	local container = ResourceManager:SearchForDataContainer('Animations/Skeletons/VeniceAntSke01')
	if container == nil then
		S.error = 'skeleton asset not loaded'
		return false
	end
	local skeleton = SkeletonAsset(container)
	local list = {}
	for i = 1, #skeleton.hierarchy do
		list[i - 1] = skeleton.hierarchy[i]
	end
	for i = 1, #skeleton.boneNames do
		names[i - 1] = skeleton.boneNames[i]
	end
	parents = list
	return true
end

-- The bone of that name, or nil.
local ids = nil
function S.idOf(name)
	if not loadHierarchy() then
		return nil
	end
	if ids == nil then
		ids = {}
		for id, n in pairs(names) do
			ids[n] = id
		end
	end
	return ids[name]
end

function S.nameOf(bone)
	return names[bone] or '?'
end

function S.parentOf(bone)
	if not loadHierarchy() then
		return nil
	end
	return parents[bone]
end

-- 'id:name<parent' for every bone below `bone` (the fingers' chains, issue #21: found by name, not guessed).
function S.below(bone)
	if not loadHierarchy() then
		return S.error or '?'
	end
	local out = {}
	for id, p in pairs(parents) do
		local b = p
		while b ~= nil and b >= 0 and b ~= bone do
			b = parents[b]
		end
		if b == bone then
			table.insert(out, id)
		end
	end
	table.sort(out)
	for i, id in ipairs(out) do
		out[i] = string.format('%d:%s<%d', id, names[id] or '?', parents[id])
	end
	return table.concat(out, ' ')
end

-- Profile (bfvr.sync report 'perf:'): engine reads and writes and the seconds in them, summed until the report takes them.
S.clockKind = (os ~= nil and os.clock ~= nil) and 'os.clock' or 'ms'
local clock = (os ~= nil and os.clock ~= nil) and os.clock or function()
	return SharedUtils:GetTimeMS() / 1000
end
S.clock = clock
S.prof = { reads = 0, writes = 0, tRead = 0, tWrite = 0 }

-- Per soldier and bone: the animated local pose and what we wrote last ({ base = {r, t}, wrote = {r, t} }).
local memory = setmetatable({}, { __mode = 'k' })

local function same(a, b)
	return math.abs(a.t.x - b.t.x) + math.abs(a.t.y - b.t.y) + math.abs(a.t.z - b.t.z) < 1e-4 and
		math.abs(a.r.x * b.r.x + a.r.y * b.r.y + a.r.z * b.r.z + a.r.w * b.r.w) > 0.99999
end

-- Bones whose place under their parent never changes (their length): read once a soldier and again every `kLengthFrames`, their
-- turn every frame. Not the root, AITrajectory, the hips, the gun or the camera bone: those move under their parents; nor the lower spine (5), which
-- leanBody moves.
S.fast = true
local kLengthFrames = 120
local constantLength = {}
for _, b in ipairs({ 6, 7, 8, 9, 10, 11, 12, 13, 14, 43, 44, 45, 120, 121, 122, 123, 124, 125, 126 }) do
	constantLength[b] = true
end
local frame = 0
S.tag = 1.0001 -- ('set tag 1' turns the tag off: the VR mod then leaves the pose to the animation on simulation frames)
function S.newFrame()
	frame = frame + 1
end

-- The animated local pose of a bone this frame: { r = quat, t = vec, s = scale } or nil. In fast mode the tables are the bone's own,
-- refilled each frame (nothing made per frame); the caller uses them within the frame.
-- The soldier being posed: its memory, looked up once per soldier (S.use), not at each bone.
local cur = nil
local function use(soldier)
	local key = soldier.instanceId
	local m = memory[key]
	if m == nil then
		m = { model = {} }
		memory[key] = m
	end
	cur = m
	return m
end

local function animated(soldier, ragdoll, bone)
	local m = cur
	local entry = m[bone]
	local c0 = clock()
	local qt = ragdoll:GetLocalTransform(bone)
	if qt == nil then
		S.prof.tRead = S.prof.tRead + (clock() - c0)
		return nil
	end
	local rot = qt.rotation
	local rx, ry, rz, rw = rot.x, rot.y, rot.z, rot.w
	local tx, ty, tz, s
	local lengthKept = S.fast and constantLength[bone] and entry ~= nil and entry.lengthAt ~= nil and frame - entry.lengthAt < kLengthFrames
	if lengthKept then
		local t = entry.base.t
		tx, ty, tz, s = t.x, t.y, t.z, entry.base.s
	else
		local ts = qt.transAndScale
		tx, ty, tz, s = ts.x, ts.y, ts.z, ts.w
	end
	S.prof.tRead = S.prof.tRead + (clock() - c0)
	S.prof.reads = S.prof.reads + 1
	if entry ~= nil and entry.base ~= nil and math.abs(qt.transAndScale.w - 1.0002) < 0.00003 then
		return entry.base -- (a pose of ours the VR mod put back over the animation, remotepose.cpp: not the animation's)
	end
	if entry ~= nil and entry.wrote ~= nil then
		local w = entry.wrote
		local own = math.abs(tx - w.t.x) + math.abs(ty - w.t.y) + math.abs(tz - w.t.z) < 1e-4 and
			math.abs(rx * w.r.x + ry * w.r.y + rz * w.r.z + rw * w.r.w) > 0.99999
		if S.checking and bone == S.ids.righthand then
			-- (issue #66: how often the game's animation replaced the hand we wrote the frame before, and how many frames apart)
			local fr = S.fresh
			fr.of = fr.of + 1
			if not own then
				fr.n = fr.n + 1
				if fr.at ~= nil and #fr.gaps < 512 then
					table.insert(fr.gaps, frame - fr.at)
				end
				fr.at = frame
			end
		end
		if own then
			return entry.base -- our own write read back: the animation's pose from before it
		end
	end
	if not S.fast or entry == nil then
		entry = { base = { r = Q.new(rx, ry, rz, rw), t = Q.v(tx, ty, tz), s = s }, lengthAt = entry and entry.lengthAt, box = entry and entry.box }
		m[bone] = entry
	else
		local b = entry.base
		b.r.x, b.r.y, b.r.z, b.r.w = rx, ry, rz, rw
		b.t.x, b.t.y, b.t.z, b.s = tx, ty, tz, s
		entry.wrote = nil
	end
	if not lengthKept then
		entry.lengthAt = frame
	end
	return entry.base
end

local function write(soldier, ragdoll, bone, r, t, s)
	local n = math.sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w)
	if n < 1e-9 then
		return
	end
	local qx, qy, qz, qw = r.x / n, r.y / n, r.z / n, r.w / n
	local c0 = clock()
	-- (a scale of 1 written as 1.0001, invisible: the VR mod's tag for 'ours', which it keeps through the game's animation on simulation
	-- frames, remotepose.cpp, issue #66)
	local scale = s or 1
	if math.abs(scale - 1) < 0.001 then
		scale = S.tag
	end
	ragdoll:SetLocalTransform(bone, QuatTransform(Quat(qx, qy, qz, qw), Vec4(t.x, t.y, t.z, scale)))
	S.prof.tWrite = S.prof.tWrite + (clock() - c0)
	S.prof.writes = S.prof.writes + 1
	local entry = cur ~= nil and cur[bone] or nil
	if entry ~= nil then
		-- (copied: the caller's tables are the bone's own in fast mode, refilled next frame)
		local w = entry.box
		if w == nil then
			w = { r = Q.identity(), t = Q.v(0, 0, 0) }
			entry.box = w
		end
		w.r.x, w.r.y, w.r.z, w.r.w = qx, qy, qz, qw
		w.t.x, w.t.y, w.t.z = t.x, t.y, t.z
		entry.wrote = w
	end
end

-- Model-space poses of the bones asked for and their ancestors: [bone] = { r, t } (and .loc = the animated local).
-- dst = parent * local: the turn p.r * l.r and the place p.t + p.r(l.t), into dst's own tables.
local function composeInto(dst, p, l)
	local a, b, v = p.r, l.r, l.t
	local r, t = dst.r, dst.t
	r.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y
	r.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x
	r.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
	r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z
	local tx, ty, tz = 2 * (a.y * v.z - a.z * v.y), 2 * (a.z * v.x - a.x * v.z), 2 * (a.x * v.y - a.y * v.x)
	t.x = p.t.x + v.x + a.w * tx + (a.y * tz - a.z * ty)
	t.y = p.t.y + v.y + a.w * ty + (a.z * tx - a.x * tz)
	t.z = p.t.z + v.z + a.w * tz + (a.x * ty - a.y * tx)
end

-- Fast mode: the chain into the soldier's own tables (cur.model), each bone once a frame (a frame stamp, not a new table).
local function modelFast(soldier, ragdoll, bones)
	local store = cur.model
	local out = {}
	local function solve(bone)
		local e = store[bone]
		if e ~= nil and e.frame == frame then
			-- (solved earlier this frame, a later pass posing again: its ancestors into out too, which the arms need; before 2026-12-14
			-- they were left out and a second pass failed at the upper arm, so 'set passes' never posed twice)
			out[bone] = e
			local parent = parents[bone]
			if parent ~= nil and parent >= 0 and out[parent] == nil then
				solve(parent)
			end
			return e
		end
		local loc = animated(soldier, ragdoll, bone)
		if loc == nil then
			return nil
		end
		if e == nil then
			e = { r = Q.identity(), t = Q.v(0, 0, 0) }
			store[bone] = e
		end
		local parent = parents[bone]
		if parent == nil or parent < 0 then
			e.r.x, e.r.y, e.r.z, e.r.w = loc.r.x, loc.r.y, loc.r.z, loc.r.w
			e.t.x, e.t.y, e.t.z = loc.t.x, loc.t.y, loc.t.z
		else
			local p = solve(parent)
			if p == nil then
				return nil
			end
			composeInto(e, p, loc)
		end
		e.loc, e.frame = loc, frame
		out[bone] = e
		return e
	end
	for _, bone in ipairs(bones) do
		if solve(bone) == nil then
			return nil
		end
	end
	return out
end

function S.model(soldier, ragdoll, bones)
	if not loadHierarchy() then
		return nil
	end
	use(soldier)
	if S.fast then
		return modelFast(soldier, ragdoll, bones)
	end
	local out = {}
	local function solve(bone)
		if out[bone] ~= nil then
			return out[bone]
		end
		local loc = animated(soldier, ragdoll, bone)
		if loc == nil then
			return nil
		end
		local parent = parents[bone]
		local result
		if parent == nil or parent < 0 then
			result = { r = loc.r, t = loc.t, loc = loc }
		else
			local p = solve(parent)
			if p == nil then
				return nil
			end
			result = { r = Q.normalize(Q.mul(p.r, loc.r)), t = Q.add(p.t, Q.rotate(p.r, loc.t)), loc = loc }
		end
		out[bone] = result
		return result
	end
	for _, bone in ipairs(bones) do
		if solve(bone) == nil then
			return nil
		end
	end
	return out
end

-- ---- Fast mode's maths: plain numbers into scratch tables made once (issue #5) ----

local scratch = { q1 = Q.identity(), q2 = Q.identity(), want = Q.identity(), tmp = Q.identity(), prev = Q.identity(), loc = Q.identity(),
	moved = Q.v(0, 0, 0), turn = Q.identity(), axis = Q.identity() }

-- o = a * b (o must not be a or b)
local function mulInto(o, a, b)
	o.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y
	o.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x
	o.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
	o.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z
	return o
end

-- o = conj(a) * b
local function conjMulInto(o, a, b)
	local ax, ay, az, aw = -a.x, -a.y, -a.z, a.w
	o.x = aw * b.x + ax * b.w + ay * b.z - az * b.y
	o.y = aw * b.y - ax * b.z + ay * b.w + az * b.x
	o.z = aw * b.z + ax * b.y - ay * b.x + az * b.w
	o.w = aw * b.w - ax * b.x - ay * b.y - az * b.z
	return o
end

local function copyInto(o, a)
	o.x, o.y, o.z, o.w = a.x, a.y, a.z, a.w
	return o
end

-- q v q* for a vector given as numbers
local function rotate3(q, x, y, z)
	local tx, ty, tz = 2 * (q.y * z - q.z * y), 2 * (q.z * x - q.x * z), 2 * (q.x * y - q.y * x)
	return x + q.w * tx + (q.y * tz - q.z * ty), y + q.w * ty + (q.z * tx - q.x * tz), z + q.w * tz + (q.x * ty - q.y * tx)
end

-- o = the shortest turn taking direction a onto direction b (Q.fromTo's maths)
local function fromToInto(o, ax, ay, az, bx, by, bz)
	local la, lb = math.sqrt(ax * ax + ay * ay + az * az), math.sqrt(bx * bx + by * by + bz * bz)
	if la < 1e-9 or lb < 1e-9 then
		o.x, o.y, o.z, o.w = 0, 0, 0, 1
		return o
	end
	ax, ay, az, bx, by, bz = ax / la, ay / la, az / la, bx / lb, by / lb, bz / lb
	local d = ax * bx + ay * by + az * bz
	if d < -0.999999 then
		local px, py, pz = 0, -az, ay
		if px * px + py * py + pz * pz < 1e-6 then
			px, py, pz = az, 0, -ax
		end
		local n = math.sqrt(px * px + py * py + pz * pz)
		o.x, o.y, o.z, o.w = px / n, py / n, pz / n, 0
		return o
	end
	local x, y, z, w = ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx, 1 + d
	local n = math.sqrt(x * x + y * y + z * z + w * w)
	o.x, o.y, o.z, o.w = x / n, y / n, z / n, w / n
	return o
end

local function axisAngleInto(o, ax, ay, az, angle)
	local s = math.sin(angle / 2)
	o.x, o.y, o.z, o.w = ax * s, ay * s, az * s, math.cos(angle / 2)
	return o
end

-- The bones from `top` down to `bottom` (both in), top first: cached per pair.
local chains = {}
local function chainOf(top, bottom)
	local key = top * 1000 + bottom
	local list = chains[key]
	if list == nil then
		list = {}
		local b = bottom
		while b ~= nil and b >= 0 do
			table.insert(list, 1, b)
			if b == top then
				break
			end
			b = parents[b]
		end
		chains[key] = list
	end
	return list
end

-- The elbow's side of a natural arm (#21, #66), as a direction in the body's axes: down, a little out to its own side and back; back most of all
-- for a hand hanging or at the hip, further out as the hand rises over the shoulder. Until 2026-12-28 the elbow kept to the side the soldier's own
-- animation had it on: the rifle hold's raised right elbow, whatever the VR player's hands did, and its sway.
-- up, ahead: the unit direction from the shoulder to the hand. The answer's out (to the arm's own side), up and ahead.
function S.elbowSide(up)
	local rise, low = math.max(0, up), math.max(0, -up)
	return 0.35 + 0.35 * rise, -(1 - 0.5 * rise - 0.5 * low), -(0.3 + 0.9 * low)
end

S.elbowLag = 0.07 -- s: the elbow's side follows through this

-- That side for the arm now, at right angles to the unit (world) direction d, eased from the last frame's so the elbow never snaps where the side is ill
-- defined (the hand straight along it). state: the pose's own, one per arm. Plain numbers all through, as armFast: two arms a frame for every player.
local function elbowPole(state, dt, f, out, dx, dy, dz)
	local L, U, F = f.left, f.up, f.forward
	local o, u, a = S.elbowSide(dx * U.x + dy * U.y + dz * U.z)
	o = o * out
	local wx, wy, wz = L.x * o + U.x * u + F.x * a, L.y * o + U.y * u + F.y * a, L.z * o + U.z * u + F.z * a
	local along = wx * dx + wy * dy + wz * dz
	wx, wy, wz = wx - dx * along, wy - dy * along, wz - dz * along
	local n = math.sqrt(wx * wx + wy * wy + wz * wz)
	local sure = math.min(1, n / 0.4)
	if n < 1e-6 then
		wx, wy, wz, n = -dy, dx, 0, math.max(1e-6, math.sqrt(dx * dx + dy * dy))
	end
	wx, wy, wz = wx / n, wy / n, wz / n
	local was = state.pole
	if was == nil then
		was = Q.v(0, 0, 0)
		state.pole = was
	else
		local x, y, z = L.x * was.x + U.x * was.y + F.x * was.z, L.y * was.x + U.y * was.y + F.y * was.z, L.z * was.x + U.z * was.y + F.z * was.z
		along = x * dx + y * dy + z * dz
		x, y, z = x - dx * along, y - dy * along, z - dz * along
		n = math.sqrt(x * x + y * y + z * z)
		if n > 1e-6 then
			local k = (1 - math.exp(-dt / S.elbowLag)) * sure
			x, y, z = x / n, y / n, z / n
			x, y, z = x + (wx - x) * k, y + (wy - y) * k, z + (wz - z) * k
			n = math.sqrt(x * x + y * y + z * z)
			if n > 1e-3 then
				wx, wy, wz = x / n, y / n, z / n
			end
		end
	end
	was.x, was.y, was.z = wx * L.x + wy * L.y + wz * L.z, wx * U.x + wy * U.y + wz * U.z, wx * F.x + wy * F.y + wz * F.z
	return wx, wy, wz
end

-- o = the turn of a bone and its joint's hinge together: direction a with hinge n onto direction b with hinge m (each pair unit and at right angles).
local function hingeInto(o, ax, ay, az, nx, ny, nz, bx, by, bz, mx, my, mz)
	local cx, cy, cz = ay * nz - az * ny, az * nx - ax * nz, ax * ny - ay * nx
	local ex, ey, ez = by * mz - bz * my, bz * mx - bx * mz, bx * my - by * mx
	local xx, xy, xz = bx * ax + mx * nx + ex * cx, bx * ay + mx * ny + ex * cy, bx * az + mx * nz + ex * cz -- (the turn's matrix, row by row)
	local yx, yy, yz = by * ax + my * nx + ey * cx, by * ay + my * ny + ey * cy, by * az + my * nz + ey * cz
	local zx, zy, zz = bz * ax + mz * nx + ez * cx, bz * ay + mz * ny + ez * cy, bz * az + mz * nz + ez * cz
	local x, y, z, w
	if xx + yy + zz > 0 then
		x, y, z, w = zy - yz, xz - zx, yx - xy, 1 + xx + yy + zz
	elseif xx > yy and xx > zz then
		x, y, z, w = 1 + xx - yy - zz, yx + xy, xz + zx, zy - yz
	elseif yy > zz then
		x, y, z, w = yx + xy, 1 + yy - xx - zz, zy + yz, xz - zx
	else
		x, y, z, w = xz + zx, zy + yz, 1 + zz - xx - yy, yx - xy
	end
	local n = 1 / math.max(1e-9, math.sqrt(x * x + y * y + z * z + w * w))
	o.x, o.y, o.z, o.w = x * n, y * n, z * n, w * n
	return o
end

-- o = from a to b by k, the shorter way (o may be b)
local function nlerpInto(o, a, b, k)
	local sign = (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w) < 0 and -1 or 1
	local x, y, z, w = a.x + (sign * b.x - a.x) * k, a.y + (sign * b.y - a.y) * k, a.z + (sign * b.z - a.z) * k, a.w + (sign * b.w - a.w) * k
	local n = 1 / math.max(1e-9, math.sqrt(x * x + y * y + z * z + w * w))
	o.x, o.y, o.z, o.w = x * n, y * n, z * n, w * n
	return o
end

-- The arm bent to a natural elbow: the hand to `target` as arm() puts it, the elbow on elbowPole's side, both bones turned with the elbow's hinge (the
-- shortest turn alone bent the forearm sideways out of its joint), and the hand's twist shared out along the forearm's roll bones.
local natural = { q1 = Q.identity(), q2 = Q.identity(), s1 = Q.identity(), s2 = Q.identity(), rel = Q.identity(), roll = Q.identity(), none = Q.identity() }
local function armNatural(soldier, ragdoll, m, ua, fa, h, target, turn, state, dt, f, out, floor)
	local S0, E0, H0 = m[ua].t, m[fa].t, m[h].t
	local ux, uy, uz = E0.x - S0.x, E0.y - S0.y, E0.z - S0.z
	local fx, fy, fz = H0.x - E0.x, H0.y - E0.y, H0.z - E0.z
	local a, b = math.sqrt(ux * ux + uy * uy + uz * uz), math.sqrt(fx * fx + fy * fy + fz * fz)
	if a < 0.01 or b < 0.01 then
		return false
	end
	ux, uy, uz, fx, fy, fz = ux / a, uy / a, uz / a, fx / b, fy / b, fz / b
	local dx, dy, dz = target.x - S0.x, target.y - S0.y, target.z - S0.z
	local d = math.sqrt(dx * dx + dy * dy + dz * dz)
	if d > 1e-6 then
		dx, dy, dz = dx / d, dy / d, dz / d
	else
		dx, dy, dz = 0, -1, 0
	end
	-- (the last 4% of the reach taken up gently: near straight a millimetre at the hand moved the elbow a centimetre)
	local soft, rest = (a + b) * 0.96, (a + b) * 0.039
	if d > soft then
		d = soft + rest * (1 - math.exp((soft - d) / rest))
	end
	d = math.max(math.abs(a - b) + 0.01, d)
	local px, py, pz = elbowPole(state, dt, f, out, dx, dy, dz)
	local along = (a * a - b * b + d * d) / (2 * d)
	local up = math.sqrt(math.max(0, a * a - along * along))
	-- (lying down the elbows go out along the ground, not into it)
	local g = math.sqrt(math.max(0, 1 - dy * dy))
	if up > 0.01 and g > 0.05 then
		local least = (floor + 0.06 - S0.y - dy * along) / (up * g)
		local ox, oy, oz = -dx * dy / g, g, -dz * dy / g -- (straight up, at right angles to the hand's direction)
		if px * ox + py * oy + pz * oz < least then
			least = math.min(1, least)
			local sx, sy, sz = oy * dz - oz * dy, oz * dx - ox * dz, ox * dy - oy * dx
			local side = math.sqrt(1 - least * least)
			if (sx * f.left.x + sy * f.left.y + sz * f.left.z) * out < 0 then
				side = -side
			end
			px, py, pz = ox * least + sx * side, oy * least + sy * side, oz * least + sz * side
		end
	end
	local ex, ey, ez = dx * along + px * up, dy * along + py * up, dz * along + pz * up -- the new elbow, from the shoulder
	local vx, vy, vz = ex / a, ey / a, ez / a -- the upper arm's new way, and the forearm's
	local gx, gy, gz = (dx * d - ex) / b, (dy * d - ey) / b, (dz * d - ez) / b
	-- both bones turned with the hinge where the animated arm is bent enough to have one, the shortest way where it's straight, between them a blend
	local q1, q2 = natural.q1, natural.q2
	local nx, ny, nz = uy * fz - uz * fy, uz * fx - ux * fz, ux * fy - uy * fx
	local bent = math.sqrt(nx * nx + ny * ny + nz * nz)
	local w = math.max(0, math.min(1, (bent - 0.08) / 0.2))
	if w > 0 then
		nx, ny, nz = nx / bent, ny / bent, nz / bent
		local mx, my, mz = py * dz - pz * dy, pz * dx - px * dz, px * dy - py * dx
		hingeInto(q1, ux, uy, uz, nx, ny, nz, vx, vy, vz, mx, my, mz)
		hingeInto(q2, fx, fy, fz, nx, ny, nz, gx, gy, gz, mx, my, mz)
	end
	if w < 1 then
		local s1 = fromToInto(natural.s1, ux, uy, uz, vx, vy, vz)
		local x, y, z = rotate3(s1, fx, fy, fz)
		local s2 = mulInto(natural.s2, fromToInto(natural.rel, x, y, z, gx, gy, gz), s1)
		nlerpInto(q1, s1, w > 0 and q1 or s1, w)
		nlerpInto(q2, s2, w > 0 and q2 or s2, w)
	end
	local handTurn = turn or natural.none
	-- the hand's twist about the forearm against the forearm's own: past 120 degrees it fades out again, so it never flips over at 180
	local tmp, want, prev, loc = scratch.tmp, scratch.want, scratch.prev, scratch.loc
	tmp.x, tmp.y, tmp.z, tmp.w = -q2.x, -q2.y, -q2.z, q2.w
	local rel = mulInto(natural.rel, handTurn, tmp)
	local twist = 2 * math.atan(rel.x * gx + rel.y * gy + rel.z * gz, rel.w)
	twist = twist > math.pi and twist - 2 * math.pi or (twist < -math.pi and twist + 2 * math.pi or twist)
	if math.abs(twist) > 2 * math.pi / 3 then
		twist = (twist > 0 and 1 or -1) * (math.pi - math.abs(twist)) * 2
	end
	local chain = chainOf(ua, h)
	local first = 1
	while chain[first] ~= fa do
		first = first + 1
	end
	copyInto(prev, m[parents[ua]].r)
	for i, bone in ipairs(chain) do
		local e = m[bone]
		if bone == ua then
			mulInto(want, q1, e.r)
		elseif bone == fa then
			mulInto(want, q2, e.r)
		elseif bone == h then
			mulInto(want, handTurn, e.r)
		elseif i > first then
			mulInto(tmp, q2, e.r)
			mulInto(want, axisAngleInto(natural.roll, gx, gy, gz, twist * (i - first) / (#chain - first)), tmp)
		else
			mulInto(want, prev, e.loc.r)
		end
		if i >= first or bone == ua then
			write(soldier, ragdoll, bone, conjMulInto(loc, prev, want), e.loc.t, e.loc.s)
		end
		copyInto(prev, want)
	end
	local moved = scratch.moved
	moved.x, moved.y, moved.z = S0.x + dx * d - H0.x, S0.y + dy * d - H0.y, S0.z + dz * d - H0.z
	return true, moved
end

-- Fast mode's two-bone IK: arm()'s maths with no tables made per frame. Returns ok and the hand's move (scratch.moved, valid
-- until the next call).
local function armFast(soldier, ragdoll, m, ua, fa, h, target, turn)
	local s, e, hh = m[ua].t, m[fa].t, m[h].t
	local sex, sey, sez = e.x - s.x, e.y - s.y, e.z - s.z
	local ehx, ehy, ehz = hh.x - e.x, hh.y - e.y, hh.z - e.z
	local a = math.sqrt(sex * sex + sey * sey + sez * sez)
	local b = math.sqrt(ehx * ehx + ehy * ehy + ehz * ehz)
	if a < 0.01 or b < 0.01 then
		return false
	end
	local tx, ty, tz = target.x - s.x, target.y - s.y, target.z - s.z
	local d = math.sqrt(tx * tx + ty * ty + tz * tz)
	local most = (a + b) * 0.999
	if d > most then
		local k = most / d
		tx, ty, tz, d = tx * k, ty * k, tz * k, most
	end
	local least = math.abs(a - b) + 0.01
	if d < least then
		if d < 1e-9 then
			tx, ty, tz = 0, -least, 0
		else
			local k = least / d
			tx, ty, tz = tx * k, ty * k, tz * k
		end
		d = least
	end
	local dx, dy, dz = tx / d, ty / d, tz / d
	-- the bend's side: the current elbow's offset from the shoulder-hand line
	local proj = sex * dx + sey * dy + sez * dz
	local px, py, pz = sex - dx * proj, sey - dy * proj, sez - dz * proj
	local pl = math.sqrt(px * px + py * py + pz * pz)
	if pl < 1e-4 then
		px, py, pz = 0, -1, 0
	else
		px, py, pz = px / pl, py / pl, pz / pl
	end
	local along = (a * a - b * b + d * d) / (2 * d)
	local up = math.sqrt(math.max(0, a * a - along * along))
	local e1x, e1y, e1z = dx * along + px * up, dy * along + py * up, dz * along + pz * up -- the new elbow, from the shoulder
	local q1 = fromToInto(scratch.q1, sex, sey, sez, e1x, e1y, e1z)
	local rx, ry, rz = rotate3(q1, ehx, ehy, ehz) -- the forearm carried by q1
	local q2 = fromToInto(scratch.q2, rx, ry, rz, tx - e1x, ty - e1y, tz - e1z)
	-- Down the chain from the upper arm: the bones set take their wanted turn, the roll bones between ride on their parent.
	local prev = copyInto(scratch.prev, m[parents[ua]].r)
	local want, tmp, loc = scratch.want, scratch.tmp, scratch.loc
	for _, bone in ipairs(chainOf(ua, h)) do
		if bone == ua then
			mulInto(want, q1, m[ua].r)
		elseif bone == fa then
			mulInto(tmp, q1, m[fa].r)
			mulInto(want, q2, tmp)
		elseif bone == h then
			if turn ~= nil then
				mulInto(want, turn, m[h].r) -- the hand's animated turn, turned as the VR player's wrist is (issue #18)
			else
				copyInto(want, m[h].r) -- the hand keeps its animated turn
			end
		else
			mulInto(want, prev, m[bone].loc.r)
		end
		if bone == ua or bone == fa or bone == h then
			write(soldier, ragdoll, bone, conjMulInto(loc, prev, want), m[bone].loc.t, m[bone].loc.s)
		end
		copyInto(prev, want)
	end
	local moved = scratch.moved
	moved.x, moved.y, moved.z = s.x + tx - hh.x, s.y + ty - hh.y, s.z + tz - hh.z
	return true, moved
end

-- Two-bone IK in model space: upper arm `ua`, forearm `fa`, hand `h`; the hand goes to `target` (model space), its model rotation
-- kept as animated (the gun keeps pointing where the game aims), the elbow bending in the plane it bends in now.
local function arm(soldier, ragdoll, m, ua, fa, h, target, turn)
	if S.fast then
		return armFast(soldier, ragdoll, m, ua, fa, h, target, turn)
	end
	local S0, E0, H0 = m[ua].t, m[fa].t, m[h].t
	local a, b = Q.length(Q.sub(E0, S0)), Q.length(Q.sub(H0, E0))
	if a < 0.01 or b < 0.01 then
		return false
	end
	local toT = Q.sub(target, S0)
	local d = Q.length(toT)
	local most = (a + b) * 0.999
	if d > most then
		toT = Q.scale(toT, most / d)
		d = most
	end
	if d < math.abs(a - b) + 0.01 then
		d = math.abs(a - b) + 0.01
		toT = Q.scale(Q.unit(toT), d)
	end
	local dir = Q.unit(toT)
	-- the bend's side: the current elbow's offset from the shoulder-hand line
	local pole = Q.sub(Q.sub(E0, S0), Q.scale(dir, Q.dot(Q.sub(E0, S0), dir)))
	if Q.length(pole) < 1e-4 then
		pole = Q.v(0, -1, 0)
	end
	pole = Q.unit(pole)
	local along = (a * a - b * b + d * d) / (2 * d)
	local up = math.sqrt(math.max(0, a * a - along * along))
	local E1 = Q.add(S0, Q.add(Q.scale(dir, along), Q.scale(pole, up)))
	local T1 = Q.add(S0, toT)
	-- upper arm: turned so the elbow is at E1
	local q1 = Q.fromTo(Q.sub(E0, S0), Q.sub(E1, S0))
	-- forearm: carried by q1, then turned so the hand is at T1
	local handAfter = Q.add(E1, Q.rotate(q1, Q.sub(H0, E0)))
	local q2 = Q.fromTo(Q.sub(handAfter, E1), Q.sub(T1, E1))
	local wanted = { [ua] = Q.mul(q1, m[ua].r), [fa] = Q.mul(q2, Q.mul(q1, m[fa].r)), [h] = turn ~= nil and Q.mul(turn, m[h].r) or m[h].r } -- the hand keeps its animated turn (or turned: issue #18)
	-- New model rotations along the chain: a bone we set takes its wanted one, the roll bones between (RightArmRoll, RightForeArmRoll)
	-- ride on their parent with their own animated local turn.
	local newR = {}
	local function modelR(bone)
		if newR[bone] ~= nil then
			return newR[bone]
		end
		local r
		if wanted[bone] ~= nil then
			r = wanted[bone]
		elseif bone == parents[ua] then
			r = m[bone].r
		else
			r = Q.mul(modelR(parents[bone]), m[bone].loc.r)
		end
		newR[bone] = r
		return r
	end
	for _, bone in ipairs({ ua, fa, h }) do
		write(soldier, ragdoll, bone, Q.mul(Q.conj(modelR(parents[bone])), wanted[bone]), m[bone].loc.t, m[bone].loc.s)
	end
	return true, Q.sub(T1, H0)
end

-- The check: where a bone is by the chain the engine holds now (our last writes included, nothing replaced), in the world.
local function rawWorld(ragdoll, bone)
	local chain = {}
	local b = bone
	while b ~= nil and b >= 0 do
		table.insert(chain, 1, b)
		b = parents[b]
	end
	local r, t = Q.identity(), Q.v(0, 0, 0)
	for _, id in ipairs(chain) do
		local qt = ragdoll:GetLocalTransform(id)
		if qt == nil then
			return nil
		end
		local lr, lt = Q.ofQuat(qt.rotation), Q.v(qt.transAndScale.x, qt.transAndScale.y, qt.transAndScale.z)
		t = Q.add(t, Q.rotate(r, lt))
		r = Q.normalize(Q.mul(r, lr))
	end
	return t, r
end

-- [side] = { target = the target written last frame, samples = cm off it, one a frame (a frame where the animation had already
-- replaced our bones reads the animation's hand: S.checkSummary gives the median and the 90th percentile, not one frame's).
S.check = {}

local function checkHand(ragdoll, side, bone)
	local c = S.check[side]
	if c ~= nil and c.target ~= nil then
		local at = rawWorld(ragdoll, bone)
		if at ~= nil then
			c.samples = c.samples or {}
			if #c.samples < 1024 then
				table.insert(c.samples, Q.length(Q.sub(at, c.target)) * 100)
			end
		end
	end
end

-- Issue #66 (the mirror's jerk): the animation's refreshes of the hand we write (S.fresh: of = reads of our own hand bone, n = those the
-- animation had replaced, gaps = frames between them), and the soldier's animated eye in its own body frame, frame to frame (S.eyeJumps, cm).
S.fresh = { of = 0, n = 0, gaps = {}, at = nil }
S.eyeJumps = { samples = {}, last = nil }

local function pct(s, p)
	return s[math.max(1, math.floor(#s * p + 0.5))]
end

function S.jitterSummary()
	local fr, e = S.fresh, S.eyeJumps
	local gaps = 'gaps -'
	if #fr.gaps > 0 then
		table.sort(fr.gaps)
		gaps = string.format('gaps %d/%d/%d frames (min/median/max)', fr.gaps[1], pct(fr.gaps, 0.5), fr.gaps[#fr.gaps])
	end
	local eye = 'eye -'
	if #e.samples > 0 then
		table.sort(e.samples)
		eye = string.format('eye moved %.1f/%.1f/%.1fcm a frame (median/p90/max) over %d', pct(e.samples, 0.5), pct(e.samples, 0.9), e.samples[#e.samples], #e.samples)
	end
	local text = string.format('animation replaced the hand %d of %d frames, %s; %s', fr.n, fr.of, gaps, eye)
	S.fresh = { of = 0, n = 0, gaps = {}, at = nil }
	S.eyeJumps = { samples = {}, last = nil }
	return text
end

-- Does the soldier's right hand still hold what we wrote last (true), the animation's pose (false), or was nothing written yet (nil)?
-- The pass probe (issue #66) asks it in every update pass, to find where in a frame the animation puts its own pose back.
function S.handIsOurs(soldier)
	local m = memory[soldier.instanceId]
	local entry = m ~= nil and m[S.ids.righthand] or nil
	local w = entry ~= nil and entry.wrote or nil
	local ragdoll = soldier.ragdollComponent
	if w == nil or ragdoll == nil then
		return nil
	end
	local qt = ragdoll:GetLocalTransform(S.ids.righthand)
	if qt == nil then
		return nil
	end
	local r, t = qt.rotation, qt.transAndScale
	return math.abs(t.x - w.t.x) + math.abs(t.y - w.t.y) + math.abs(t.z - w.t.z) < 1e-4 and
		math.abs(r.x * w.r.x + r.y * w.r.y + r.z * w.r.z + r.w * w.r.w) > 0.99999
end

-- The getter probe (issue #66, 'set check on'): at the frame's end, the right hand as each of the ragdoll's getters gives it, and how
-- often each one jumps away for one frame and comes back (a pop). The drawn arm pops though the local pose holds ours every frame:
-- which store does the drawing read? (2026-12-14: with our pose on, the active and interpolated world stores popped 1 frame in 4,
-- the simulation frames, whatever pass we posed in; with it off nothing popped. 'Render' is no per-bone store: the same matrix for
-- every bone, the soldier's own, and writing it tore the mesh.)
local getterNames = { 'GetLocalTransform', 'GetActiveLocalTransform', 'GetInterpolatedLocalTransform', 'GetWorldTransform',
	'GetActiveWorldTransform', 'GetInterpolatedWorldTransform', 'GetRenderTransform' }
local getterStats = {}
function S.probeGetters(soldier)
	local ragdoll = soldier ~= nil and soldier.ragdollComponent or nil
	if ragdoll == nil then
		return
	end
	for _, name in ipairs(getterNames) do
		local st = getterStats[name]
		if st == nil then
			st = { n = 0, moved = 0, pops = 0, fails = 0 }
			getterStats[name] = st
		end
		local ok, qt = pcall(function()
			return ragdoll[name](ragdoll, S.ids.righthand)
		end)
		if not ok or qt == nil then
			st.fails = st.fails + 1
		else
			local r, t = qt.rotation, qt.transAndScale
			local v = { r.x, r.y, r.z, r.w, t.x, t.y, t.z }
			if r.w < 0 then
				v[1], v[2], v[3], v[4] = -r.x, -r.y, -r.z, -r.w
			end
			local function d(a, b)
				local sum = 0
				for i = 1, 7 do
					sum = sum + math.abs(a[i] - b[i])
				end
				return sum
			end
			if st.b ~= nil then
				st.n = st.n + 1
				local ab, bc = d(st.a or st.b, st.b), d(st.b, v)
				if bc > 1e-3 then
					st.moved = st.moved + 1
				end
				if st.a ~= nil and ab > 2e-3 and bc > 2e-3 and d(st.a, v) < 0.5 * math.min(ab, bc) then
					st.pops = st.pops + 1
				end
			end
			st.a, st.b = st.b, v
		end
	end
end
function S.getterSummary()
	local out = {}
	for _, name in ipairs(getterNames) do
		local st = getterStats[name]
		if st ~= nil then
			table.insert(out, string.format('%s %d/%d/%d%s', string.gsub(string.gsub(name, '^Get', ''), 'Transform$', ''), st.pops, st.moved, st.n,
				st.fails > 0 and (' fail ' .. st.fails) or ''))
		end
	end
	getterStats = {}
	return table.concat(out, ', ')
end

-- 'median/p90 cm over N frames' for a side, and the samples cleared.
function S.checkSummary(side)
	local c = S.check[side]
	if c == nil or c.samples == nil or #c.samples == 0 then
		return '-'
	end
	local s = c.samples
	table.sort(s)
	local text = string.format('%.1f/%.1fcm over %d', s[math.floor((#s + 1) / 2)], s[math.max(1, math.floor(#s * 0.9))], #s)
	c.samples = {}
	return text
end

-- Is `bone` below `ancestor` in the skeleton? (remembered: asked for every bone read, several times a frame)
local belowKept = {}
local function below(bone, ancestor)
	local key = bone * 1000 + ancestor
	local known = belowKept[key]
	if known == nil then
		known = false
		local b = parents[bone]
		while b ~= nil and b >= 0 and not known do
			known, b = b == ancestor, parents[b]
		end
		belowKept[key] = known
	end
	return known
end

local function nlerp(a, b, k)
	local sign = (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w) < 0 and -1 or 1
	return Q.normalize(Q.new(a.x + (sign * b.x - a.x) * k, a.y + (sign * b.y - a.y) * k, a.z + (sign * b.z - a.z) * k, a.w + (sign * b.w - a.w) * k))
end

-- A read bone turned by q (world) about the place p and moved by `by` (nil: not), in its own tables (dozens a frame: nothing made).
local function carry(e, p, q, by)
	local t, r = e.t, e.r
	local px, py, pz = p.x, p.y, p.z
	local x, y, z = rotate3(q, t.x - px, t.y - py, t.z - pz)
	if by ~= nil then
		x, y, z = x + by.x, y + by.y, z + by.z
	end
	t.x, t.y, t.z = px + x, py + y, pz + z
	local ax, ay, az, aw, bx, by, bz, bw = q.x, q.y, q.z, q.w, r.x, r.y, r.z, r.w
	x, y, z = aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx, aw * bz + ax * by - ay * bx + az * bw
	local w = aw * bw - ax * bx - ay * by - az * bz
	local n = 1 / math.sqrt(x * x + y * y + z * z + w * w)
	r.x, r.y, r.z, r.w = x * n, y * n, z * n, w * n
end

-- The lean: the lower spine turned so the eye moves by `offset` (world, flat); every bone above it in `m` is carried along, so
-- the arms and the gun are solved from where the leaning body puts them.
-- The torso calmed first (the owner, headset 2026-12-14: "the torso sways a lot"): the lower spine's turn in the body frame (the hips' and
-- the spine's own idle sway, the walk's roll) follows the animation through the calm's lag, as the eye and head do (calmFactor), so the
-- torso stays steady and still crouches, goes prone and turns with the body (the body frame turns with the soldier's yaw, never lagged).
-- Returns whether it leaned.
-- steady: the lower spine's place over the feet follows through the same lag, at most S.sway off (#66, 2026-12-28: the animated hips jumped 0.8 mm a frame
-- standing still and 1.5 in the walk's sway, and the shoulders and elbows with them, while the hands were steady already).
S.sway = 0.03 -- m
local function leanBody(soldier, ragdoll, m, offset, f, calmState, ck, steady)
	local spine = S.ids.spine
	if m[spine] == nil or m[parents[spine]] == nil then
		return false
	end
	local leaning = offset ~= nil and Q.length(offset) >= 0.01
	local q = nil
	if ck ~= nil and ck < 1 and f ~= nil then
		local body = Q.axisAngle(0, 1, 0, math.atan(f.forward.x, f.forward.z))
		local inBody = Q.normalize(Q.mul(Q.conj(body), m[spine].r))
		local was = calmState.torso
		calmState.torso = was ~= nil and nlerp(was, inBody, ck) or inBody
		q = Q.normalize(Q.mul(Q.mul(body, calmState.torso), Q.conj(m[spine].r)))
	end
	if not leaning and q == nil then
		return false
	end
	q = q or Q.identity()
	local p, place, by = m[spine].t, m[spine].loc.t, nil
	if steady and ck ~= nil and ck < 1 then
		local feet = soldier.worldTransform.trans
		local rel = Q.sub(p, Q.v(feet.x, feet.y, feet.z))
		local now = Q.v(Q.dot(rel, f.left), Q.dot(rel, f.up), Q.dot(rel, f.forward))
		local off = calmState.spineAt ~= nil and Q.scale(Q.sub(calmState.spineAt, now), 1 - ck) or Q.v(0, 0, 0)
		local far = Q.length(off)
		if far > S.sway then
			off = Q.scale(off, S.sway / far)
		end
		calmState.spineAt = Q.add(now, off)
		by = Q.add(Q.add(Q.scale(f.left, off.x), Q.scale(f.up, off.y)), Q.scale(f.forward, off.z))
		place = Q.add(place, Q.rotate(Q.conj(m[parents[spine]].r), by))
	end
	if leaning then
		local toEye = Q.rotate(q, Q.sub(m[S.ids.camera].t, p))
		q = Q.mul(Q.fromTo(toEye, Q.add(toEye, offset)), q)
	end
	write(soldier, ragdoll, spine, Q.mul(Q.conj(m[parents[spine]].r), Q.mul(q, m[spine].r)), place, m[spine].loc.s)
	p = Q.v(p.x, p.y, p.z) -- (the spine's own place moves in the loop)
	for bone, e in pairs(m) do
		if bone == spine or below(bone, spine) then
			carry(e, p, q, by)
		end
	end
	return leaning
end

-- Everything read of the body from `bone` up turned by q (world) about the bone's own place: the bone written, those above it carried in m.
local function turnFrom(soldier, ragdoll, m, bone, q)
	local at = m[bone].t
	local p = Q.v(at.x, at.y, at.z)
	write(soldier, ragdoll, bone, Q.mul(Q.conj(m[parents[bone]].r), Q.mul(q, m[bone].r)), m[bone].loc.t, m[bone].loc.s)
	for b, e in pairs(m) do
		if b == bone or below(b, bone) then
			carry(e, p, q)
		end
	end
end

-- The shoulders (#21, #66): the upper spine and the two collar bones follow the animation through the calm's lag as the lower spine does (theirs moved
-- the elbows by a millimetre a frame while the hands stood still), and the line across the shoulders turns at most S.blade off square to the body: the
-- rifle hold's bladed stance put the right shoulder far back and the left far forward of a VR player's.
S.blade = math.rad(15)
local function settleShoulders(soldier, ragdoll, m, f, calmState, ck)
	local ids = S.ids
	local body = Q.axisAngle(0, 1, 0, math.atan(f.forward.x, f.forward.z))
	local kept = calmState.upper or {}
	calmState.upper = kept
	local head = m[ids.head] ~= nil and Q.ofQuat(m[ids.head].r) or nil -- (the look stays where it was: the VR player's own turn goes on top of it)
	for _, bone in ipairs({ ids.spine2, parents[ids.rightarm], parents[ids.leftarm] }) do
		if m[bone] ~= nil and (bone == ids.spine2 or below(bone, ids.spine2)) then
			local inBody = Q.normalize(Q.mul(Q.conj(body), m[bone].r))
			local now = kept[bone] ~= nil and nlerp(kept[bone], inBody, ck) or inBody
			kept[bone] = now
			local q = Q.mul(Q.mul(body, now), Q.conj(m[bone].r))
			if bone == ids.spine2 and m[ids.rightarm] ~= nil and m[ids.leftarm] ~= nil then
				local across = Q.rotate(q, Q.sub(m[ids.leftarm].t, m[ids.rightarm].t))
				local yaw = math.atan(Q.dot(across, f.forward), Q.dot(across, f.left)) -- (the left shoulder ahead: positive)
				local off = yaw - math.max(-S.blade, math.min(S.blade, yaw))
				if math.abs(yaw) < math.pi / 2 and off ~= 0 then
					q = Q.mul(Q.axisAngle(0, 1, 0, off), q)
				end
			end
			turnFrom(soldier, ragdoll, m, bone, Q.normalize(q))
		end
	end
	if head ~= nil then
		m[ids.head].r = head
	end
end

-- The gun bone moved with the right hand (when it doesn't hang below it): its world turn kept, its place moved as far as the hand.
-- place: where the weapon bone goes instead (an item held at the palm, heldPlace), its turn still turn's.
local function carryGun(soldier, ragdoll, m, moved, turn, place)
	local gun, hand = S.ids.weapon, S.ids.righthand
	if m[gun] == nil or below(gun, hand) then
		return false
	end
	local parent = parents[gun]
	if m[parent] == nil or below(parent, S.ids.rightarm) or parent == S.ids.rightarm then
		return false -- (a parent in the bent arm: its new place would be needed; not seen so far)
	end
	local pR, pT = m[parent].r, m[parent].t
	local t = Q.add(m[gun].t, moved)
	local r = m[gun].r
	if turn ~= nil then
		-- (turned with the right hand about where the hand now is: the gun's cant, issue #18)
		local handAt = Q.add(m[hand].t, moved)
		t = Q.add(handAt, Q.rotate(turn, Q.sub(m[gun].t, m[hand].t)))
		r = Q.mul(turn, r)
	end
	t = place or t
	write(soldier, ragdoll, gun, Q.mul(Q.conj(pR), r), Q.rotate(Q.conj(pR), Q.sub(t, pT)), m[gun].loc.s)
	return true, { r = r, t = t }
end

-- "Model space" is the world: the root bone (0, Reference) carries the soldier's world transform, so the chain gives world
-- positions (2026-12-01: hips 0.9 m and the head 1.49 m above the feet, CameraJoint 0.10 m from the camera). The body frame of a
-- soldier: up, its aim's flat forward (yaw = atan2(dz, dx) - pi/2, as the game syncs it for every soldier) and left = up x forward
-- (the soldier transform's own left row, checked).
--
-- Since 2026-12-28 the forward is the transform's own forward row for everyone, not soldier.authoritativeYaw: on the client that one keeps the value of the
-- spawn (bench: 3.664 through half and quarter turns, walking and not, while the transform turned), so after a turn the arms and the gun were posed the old way
-- round and the elbows and shoulders splayed to reach them.
local function frameOf(soldier)
	local up = Q.v(0, 1, 0)
	local fw = soldier.worldTransform.forward
	local forward = Q.v(fw.x, 0, fw.z)
	if Q.length(forward) < 0.01 then
		local yaw = soldier.authoritativeYaw or 0
		forward = Q.v(-math.sin(yaw), 0, math.cos(yaw))
	end
	forward = Q.unit(forward)
	return { up = up, forward = forward, left = Q.cross(up, forward) }
end

-- A seated soldier's axes: its transform's.
function S.seatFrame(soldier)
	local t = soldier.worldTransform
	return { up = Q.v(t.up.x, t.up.y, t.up.z), forward = Q.v(t.forward.x, t.forward.y, t.forward.z), left = Q.v(t.left.x, t.left.y, t.left.z) }
end

-- A pose vector (body frame: x left, y up, z forward) into the world.
local function toWorld(f, v)
	return Q.add(Q.add(Q.scale(f.left, v.x), Q.scale(f.up, v.y)), Q.scale(f.forward, v.z))
end

-- A wrist's turn as the VR mod sends it (in the right controller's aim frame, OpenXR's: x right, y up, z back) as a turn in the world,
-- through the animated gun's own frame (Wep_Root: x left, y up, z forward, measured 2026-12-01): the aim frame is the gun's turned half
-- round about up, which flips the turn's x and z. nil for none, or a turn of less than a degree.
local function turnInWorld(m, x, y, z, w)
	if x == nil or m[S.ids.weapon] == nil then
		return nil
	end
	local local_ = Q.normalize(Q.new(-x, y, -z, w))
	if 2 * math.acos(math.min(1, math.abs(local_.w))) < 0.0175 then
		return nil
	end
	local g = m[S.ids.weapon].r
	return Q.normalize(Q.mul(Q.mul(g, local_), Q.conj(g)))
end

-- The fingers (issue #21): the bending joints of each finger, from VeniceAntSke01 as `set bones on` listed it (2026-12-14): <Finger>0 is the
-- palm's bone, 1-3 bend, 4 is the tip; the thumb's 1 sits in the palm, 2-3 bend.
S.fingers = {
	left = { index = { 31, 32, 33 }, middle = { 16, 17, 18 }, ring = { 21, 22, 23 }, pinky = { 26, 27, 28 }, thumb = { 36, 37 } },
	right = { index = { 143, 144, 145 }, middle = { 128, 129, 130 }, ring = { 133, 134, 135 }, pinky = { 138, 139, 140 }, thumb = { 148, 149 } },
}
-- Each finger bone bends about this axis of its own, closing for a positive angle. Measured on the bench (2026-12-14, `set bones on`'s
-- 'finger axes' lines): every finger bone lies along its x, and the animation's grip bends the middle and outer joints +33..+89 degrees
-- about +z on both hands. ('set fingeraxis' overrides it.)
S.fingerAxis = { 0, 0, 1 }
-- The joints' bends (degrees about that axis; proximal, middle, outer), set outright rather than added, because the animation's grip
-- already bends them up to ~90 and more on top folds a finger into the palm. 'anim': the animation's own bend at that joint.
local kOpenHand = { 5, 5, 5 }
local kFist = { 80, 95, 65 }
local kThumbOpen, kThumbClosed = { 5, 5 }, { 35, 50 } -- the thumb's two bending joints (Thumb2, 3: along x, bending about +z as the fingers)
local kAround, kThumbAround = { 40, 55, 35 }, { 25, 30 } -- round a magazine held in the hand
local kFingerOff = { 8, 10, 5 }           -- the trigger finger laid straight along the receiver, off the trigger
local kFingerOn = { 'anim+8', 'anim', 'anim' } -- on it and pressed through: the animation's finger on the trigger, the knuckle 8 more

-- The bend of a joint's turn about the axis (the twist of a swing-twist split, swing first), in (-pi, pi].
local function bendOf(r, ax)
	local a = 2 * math.atan(r.x * ax[1] + r.y * ax[2] + r.z * ax[3], r.w)
	if a > math.pi then
		a = a - 2 * math.pi
	elseif a <= -math.pi then
		a = a + 2 * math.pi
	end
	return a
end

-- A target as above: a number, 'anim' or 'anim+N', in radians against the joint's own animated bend.
local function targetOf(spec, animatedBend)
	if type(spec) == 'number' then
		return math.rad(spec)
	end
	local more = tonumber(string.match(spec, '^anim([+-]%d+)$') or '0')
	return animatedBend + math.rad(more)
end

-- Each joint of `bones` bent to between `from` (k 0) and `to` (k 1), its swing (the spread, the animation's) kept.
local function curl(soldier, ragdoll, bones, from, to, k)
	local ax = S.fingerAxis
	k = math.max(0, math.min(1, k or 0))
	for i, bone in ipairs(bones) do
		local base = animated(soldier, ragdoll, bone)
		if base ~= nil then
			local now = bendOf(base.r, ax)
			local a, b = targetOf(from[i] or from[#from], now), targetOf(to[i] or to[#to], now)
			local want = a + (b - a) * k
			write(soldier, ragdoll, bone, Q.mul(base.r, Q.axisAngle(ax[1], ax[2], ax[3], want - now)), base.t, base.s)
		end
	end
end

-- Which axis closes a finger (issue #21), measured rather than guessed: forward kinematics of a finger's chain from its palm bone (<F>0)
-- as the animation has it, then each axis's small curl of the bending joints. The axis along the bone hardly moves the tip; the closing one
-- moves it the way the finger already curls (the animation's grip), the spreading one across. Per axis: the tip's move in cm for 0.3 rad
-- and its cosine against the existing curl. `bones` = { palm, 1, 2, 3, tip }.
function S.fingerProbe(soldier, bones)
	local ragdoll = soldier.ragdollComponent
	if ragdoll == nil then
		return 'no ragdoll'
	end
	use(soldier)
	local locals = {}
	for i = 2, #bones do
		local b = animated(soldier, ragdoll, bones[i])
		if b == nil then
			return 'no pose for bone ' .. bones[i]
		end
		locals[i] = b
	end
	local function tip(axis, angle)
		local p, R = Q.v(0, 0, 0), Q.identity()
		local at = {}
		for i = 2, #bones do
			p = Q.add(p, Q.rotate(R, locals[i].t))
			at[i] = p
			local r = locals[i].r
			if axis ~= nil and i < #bones then
				r = Q.mul(r, Q.axisAngle(axis[1], axis[2], axis[3], angle))
			end
			R = Q.mul(R, r)
		end
		return p, at
	end
	local t0, at = tip(nil, 0)
	local seg = Q.sub(at[3], at[2])
	local sl = math.sqrt(Q.dot(seg, seg))
	local rel = Q.sub(t0, at[3])
	local along = Q.dot(rel, seg) / (sl * sl)
	local curlDir = Q.sub(rel, Q.scale(seg, along))
	local cl = math.sqrt(Q.dot(curlDir, curlDir))
	local out = { string.format('curl %.1fcm', cl * 100) }
	-- each joint's own animated turn (a curled finger's is mostly its bend: the axis with its sign) and the next bone's offset (the length axis)
	for i = 2, #bones do
		local r, t = locals[i].r, locals[i].t
		local s = math.sqrt(r.x * r.x + r.y * r.y + r.z * r.z)
		local ang = 2 * math.atan(s, r.w) * (r.w < 0 and -1 or 1)
		table.insert(out, string.format('[%d t %.3f,%.3f,%.3f turn %.0fdeg about %.2f,%.2f,%.2f]', bones[i], t.x, t.y, t.z, math.deg(ang),
			s > 1e-6 and r.x / s or 0, s > 1e-6 and r.y / s or 0, s > 1e-6 and r.z / s or 0))
	end
	for _, a in ipairs({ { 'x', { 1, 0, 0 } }, { 'y', { 0, 1, 0 } }, { 'z', { 0, 0, 1 } } }) do
		local t1 = tip(a[2], 0.3)
		local d = Q.sub(t1, t0)
		local dl = math.sqrt(Q.dot(d, d))
		local cos = (dl > 1e-6 and cl > 1e-6) and Q.dot(d, curlDir) / (dl * cl) or 0
		table.insert(out, string.format('%s+ %.1fcm cos %.2f', a[1], dl * 100, cos))
	end
	return table.concat(out, ', ')
end

-- The bends (degrees about S.fingerAxis) the engine holds now at these joints, read raw: what the others see (issue #21's check).
function S.bendsNow(soldier, bones)
	local ragdoll = soldier.ragdollComponent
	if ragdoll == nil then
		return 'no ragdoll'
	end
	local out = {}
	for _, bone in ipairs(bones) do
		local qt = ragdoll:GetLocalTransform(bone)
		table.insert(out, qt == nil and '-' or string.format('%.0f', math.deg(bendOf(qt.rotation, S.fingerAxis))))
	end
	return table.concat(out, '/')
end

-- The fingers by the pulls { left grip, left trigger, right grip, right trigger }: the right's trigger finger follows its trigger (the
-- others stay on the pistol grip as animated); the left on the gun stays as animated; a free left hand closes with its grip, its index
-- with its trigger; a free right hand (rightFree: the gun on the sling, or the item in the left) does the same (#21: it stayed curled round a
-- grip that wasn't there). magLeft, magRight: that hand is round a magazine. Returns what was done.
local function freeHand(soldier, ragdoll, f, grip, trigger, mag)
	local closed, thumb = mag and kAround or kFist, mag and kThumbAround or kThumbClosed
	if mag then
		grip, trigger = 1, 1
	end
	for _, name in ipairs({ 'middle', 'ring', 'pinky' }) do
		curl(soldier, ragdoll, f[name], kOpenHand, closed, grip)
	end
	curl(soldier, ragdoll, f.index, kOpenHand, closed, trigger)
	curl(soldier, ragdoll, f.thumb, kThumbOpen, thumb, grip)
end
local function fingers(soldier, ragdoll, pulls, leftOnGun, rightFree, magLeft, magRight)
	local f = S.fingers
	local done = 'trigger'
	if rightFree or magRight then
		freeHand(soldier, ragdoll, f.right, pulls[3], pulls[4], magRight)
		done = magRight and 'right mag' or 'right'
	else
		curl(soldier, ragdoll, f.right.index, kFingerOff, kFingerOn, pulls[4])
	end
	if leftOnGun and not magLeft then
		return done
	end
	freeHand(soldier, ragdoll, f.left, pulls[1], pulls[2], magLeft)
	return done .. (magLeft and '+left mag' or '+left')
end

-- The gun's own magazine in the VR player's hand (#21; flags 2048 left, 4096 right, 8192 out of the gun). The soldier's skeleton carries the gun's
-- parts (Wep_Root 155, its Wep_Mag 161, Wep_Mag_Ammo 162; read from the client's VeniceAntSke01, 2026-12-27), so the drawn gun's magazine goes where
-- that bone goes. In the hand: its top toward the thumb, its front where the fingers point, S.magAt from the palm (its left, up, forward). Out and in
-- neither hand (dropped, in the pouch): S.magGone under the ground, not shrunk, as a scale of its own would lose the mark (S.tag) that keeps it
-- through the animation. With another one in the hand while the gun still has its own there is only the one bone: it stays in the gun.
S.magAt = Q.v(0, 0.05, 0)
S.magGone = 30
S.magLast = '-'
local kMagParts = { 'Wep_Mag', 'Wep_Mag_Ammo' }
-- hand: { r, t: the wrist as it now is; index, pinky, middle: the knuckles from the wrist } or nil. gun: the drawn gun's { r, t } as it now is.
local function magazine(soldier, ragdoll, m, gun, hand)
	local frame, at
	if hand ~= nil then
		local up = Q.sub(hand.index, hand.pinky)
		local ul = Q.length(up)
		if ul < 1e-4 then
			return false
		end
		up = Q.scale(up, 1 / ul)
		local ahead = Q.sub(hand.middle, Q.scale(up, Q.dot(hand.middle, up)))
		local al = Q.length(ahead)
		if al < 1e-4 then
			return false
		end
		ahead = Q.scale(ahead, 1 / al)
		frame = Q.fromBasis(Q.cross(up, ahead), up, ahead)
		at = Q.add(Q.add(hand.t, Q.scale(hand.middle, S.palmK)), Q.rotate(frame, S.magAt))
	end
	local mag = S.idOf(kMagParts[1])
	if mag == nil or m[mag] == nil then
		return false
	end
	local back = Q.conj(gun.r)
	local moved = false
	for _, name in ipairs(kMagParts) do
		local bone = S.idOf(name)
		if bone ~= nil and m[bone] ~= nil and parents[bone] == S.ids.weapon then
			local loc = m[bone].loc
			if hand ~= nil then
				local apart = Q.sub(loc.t, m[mag].loc.t) -- (the rounds from the magazine, in the gun's frame)
				write(soldier, ragdoll, bone, Q.mul(back, Q.mul(frame, loc.r)), Q.rotate(back, Q.sub(Q.add(at, Q.rotate(frame, apart)), gun.t)), loc.s)
			else
				write(soldier, ragdoll, bone, loc.r, Q.add(loc.t, Q.rotate(back, Q.v(0, -S.magGone, 0))), loc.s)
			end
			moved = true
		end
	end
	return moved
end

-- Whether the hands may be posed (#21). How the hand holds this gun is read once, as the posing begins: from then on the VR mod keeps our bones through
-- the animation (remotepose.cpp), and it is never seen again. So a soldier posed from its spawn's first frame, or one that changed gun, had the gun
-- floating beside the hand, 10-15 cm off, for the rest of its life (bench, 2026-12-27). After either the arms are left to the game's own draw
-- animation till the gun sits still in the hand: not before kLetGo (the VR mod puts ours back for 250 ms more; kNewLife at a spawn), at the latest after kLongest.
-- state: kept per soldier shown; gun: a word for what it holds, nil unknown; item: the knife or the M67 at the palm (heldPlace: needs no hold read).
local kLetGo, kNewLife, kStill, kLongest = 350, 1200, 200, 2500 -- ms (a new soldier stands still with its gun low before it's raised)
function S.mayPose(soldier, state, gun, item, now)
	if state.soldier ~= soldier.instanceId then
		state.soldier, state.gun, state.since, state.least = soldier.instanceId, gun, now, kNewLife
		state.stillAt, state.hold = nil, nil
	elseif gun ~= nil and gun ~= state.gun and not item then
		state.gun, state.since, state.least = gun, now, kLetGo
		state.stillAt, state.hold = nil, nil
	end
	if state.since == nil then
		return true
	end
	local waited = now - state.since
	if waited > kLongest then
		state.since = nil
		return true
	end
	if waited < state.least or not loadHierarchy() then
		return false
	end
	local ragdoll = soldier.ragdollComponent
	if ragdoll == nil then
		return false
	end
	local ht, hr = rawWorld(ragdoll, S.ids.righthand)
	local gt, gr = rawWorld(ragdoll, S.ids.weapon)
	if ht == nil or gt == nil then
		return false
	end
	local back = Q.conj(hr)
	local t, r = Q.rotate(back, Q.sub(gt, ht)), Q.mul(back, gr)
	local h = state.hold
	if h == nil or Q.length(Q.sub(t, h.t)) > 0.004 or math.abs(Q.dot(r, h.r) + r.w * h.r.w) < 0.9998 then
		state.hold, state.stillAt = { t = t, r = r }, now -- (moved against the hand: over 4 mm or 2.3 degrees since it was last still)
		return false
	end
	if now - state.stillAt < kStill then
		return false
	end
	state.since, state.hold, state.stillAt = nil, nil, nil
	return true
end

-- Puts a VR pose on the soldier: { yaw, pitch, roll (relative to the aim), left = vec, right = vec (relative to the eye) }.
-- parts: { head = bool, left = bool, right = bool }. Returns a short word on what was done.
-- Slerp-free blend of two turns by k, the shorter way, made unit (close enough for a frame's step).

-- The calm (config.calm, 0 off .. 1): another soldier's own animation (breathing, the idle sway, the walk's bob, the gun's sway) moved the
-- VR player's hands and head with it, because the hands are placed from the soldier's animated eye and the head turned on top of the
-- animated head. With calm the eye's place in the body (feet to eye, in the body frame) and the head's animated turn follow the animation
-- through a lag of calm * 0.25 s: the slow moves (crouching, a lean) still come through, the shake doesn't. State per pose table (the
-- shown pose is kept per player).
local function calmFactor(state, calm)
	local now = clock()
	local dt = state.at ~= nil and math.max(0, math.min(0.1, now - state.at)) or 0
	state.at, state.dt = now, dt
	if calm == nil or calm <= 0 then
		return 1
	end
	return 1 - math.exp(-dt / (calm * 0.25))
end

-- The gun turned to point where the VR player's right controller points (issue #66 follow-up, flag 32): the shortest turn from the
-- animated gun's forward (Wep_Root's z, measured 2026-12-01) to the aim, whose yaw is the body frame's forward and pitch the one sent.
-- The game's own aim would point it near there for a real player, but late, with its sway, and not at all on the mirror's stand-in.
-- Checked 2026-12-14 (fake point / pointdown, seen side on): level with aim off, 30 degrees up and down with it; the chain reads 30.0.
-- (Seen from in front a gun pointed at the camera foreshortens to a near-vertical line: judge it side on.)
local function aimFix(m, f, pitch)
	local g = m[S.ids.weapon]
	if g == nil or pitch == nil then
		return nil
	end
	local fwd = Q.rotate(g.r, Q.v(0, 0, 1))
	local dir = Q.add(Q.scale(f.forward, math.cos(pitch)), Q.scale(f.up, math.sin(pitch)))
	return Q.fromTo(fwd, dir)
end

-- The VR player's controller as the pose line gives it (the body frame's forward is the right controller's ray flattened, the aim its pitch, the
-- cant its roll: posewire.h Make and Cant) as the turn taking its aim axes (OpenXR's: x right, y up, z back) to the world. cant: radians, the
-- right axis turned toward the up (posewire::Cant's alpha).
local function aimWorld(f, pitch, cant)
	local fwd = Q.add(Q.scale(f.forward, math.cos(pitch)), Q.scale(f.up, math.sin(pitch)))
	local back = Q.scale(fwd, -1)
	local r0 = Q.scale(f.left, -1) -- (level, square to the ray: the ray turns about it)
	local u0 = Q.cross(back, r0)
	local c, s = math.cos(cant or 0), math.sin(cant or 0)
	return Q.fromBasis(Q.add(Q.scale(r0, c), Q.scale(u0, s)), Q.sub(Q.scale(u0, c), Q.scale(r0, s)), back)
end
-- The held thing's own frame in the controller's aim axes, as the VR player's own view draws it there: the gun's Wep_Root (x left, y up, z to the
-- muzzle) along the ray, its top up (half a turn about y); the knife's frame (its blade towards -y) as the game's
-- hand holds it, the blade out past the little finger (razorhold.h, #119: the mod's log says it, "Knife: held at ... its axes"); the M67 upright in the controller's frame
-- (GrenadeInHand: as it is). The remote's weapon bone has the 1P draw's frame bone's axes (shotgun-shells.md: x left, y up, z to the muzzle).
S.heldBase = { gun = Q.new(0, 1, 0, 0), knife = Q.fromBasis(Q.v(0.069, 0.330, 0.941), Q.v(0.162, 0.927, -0.337), Q.v(-0.984, 0.176, 0.011)), grenade = Q.identity() }
-- The cant the pose line sends (the right wrist's turn, flag 4: a turn about the aim's z), as its angle.
local function cantOf(pose)
	local t = pose.turns
	if t == nil or t[7] == nil or t[8] == nil then
		return 0
	end
	return 2 * math.atan(t[7], t[8])
end
-- The turn that takes the drawn weapon from its animated frame to the controller's frame with what's held in it (base): its whole turn, the
-- ray's yaw and pitch and the wrist's roll, not the animation's roll and yaw kept as the shortest turn of its forward (aimFix) kept them. The
-- hand turned by it too keeps its animated grip on it. aim: aimWorld's (the left controller's for an item in the left).
local function heldFix(m, aim, base)
	local g = m[S.ids.weapon]
	if g == nil or aim == nil then
		return nil
	end
	return Q.normalize(Q.mul(Q.mul(aim, base), Q.conj(g.r)))
end
-- Where the item's frame bone goes: as the VR player's own view puts it, at the glove's palm and moved in the controller's aim axes (itemrows.h: the
-- knife's frame where the game's hold has it, razorhold.h; the M67 at the palm). The animation's own place for it, carried with the hand
-- as a gun's is, floated 15-20 cm off the fist (the knife) and 10 cm ahead of it (the M67), bench 2026-12-16 side on. The palm: S.palmK of the way
-- from the wrist to the middle finger's first knuckle, as the hand now is (handAt, the hand's world turn's change turn).
-- (The knife: its frame bone from that point of the VR glove in the game's hold, kniferows.h kHold, handpose.cpp kRightJoint, armik.h kWrist.)
S.heldAt = { knife = Q.v(-0.025, -0.016, -0.012), grenade = Q.v(0, 0, 0) }
S.palmK = 0.7
local function heldPlace(m, hand, knuckle, handAt, turn, aim, what)
	if m[knuckle] == nil or m[hand] == nil or handAt == nil or aim == nil or S.heldAt[what] == nil then
		return nil
	end
	local rel = Q.sub(m[knuckle].t, m[hand].t)
	if turn ~= nil then
		rel = Q.rotate(turn, rel)
	end
	return Q.add(Q.add(handAt, Q.scale(rel, S.palmK)), Q.rotate(aim, S.heldAt[what]))
end

-- The gun on the sling (flag 64: the VR player's gun is in neither hand: let go of onto the sling, lying, or flying to a hand). The owner,
-- headset 2026-12-14: the others' gun stayed at the right hand with the hand empty. It hangs where BF4-VR's and our own sling hang it
-- (bodyzones' kSling, BF4-VR sling_point: 0.10 m right, 0.50 down, 0.12 ahead of the eyes), barrel S.slingPitch degrees down, its top
-- facing forward, the grip (where the animation's right hand holds it) at that point. grip: the animated right hand on the gun's frame.
S.slingPoint = Q.v(-0.10, -0.50, 0.12)
S.slingPitch = 75
local function gripOnGun(m)
	local gun, hand = S.ids.weapon, S.ids.righthand
	if m[gun] == nil or m[hand] == nil then
		return nil
	end
	return Q.rotate(Q.conj(m[gun].r), Q.sub(m[hand].t, m[gun].t))
end
local function slingGun(soldier, ragdoll, m, f, eye, grip)
	local gun = S.ids.weapon
	if m[gun] == nil or eye == nil or grip == nil or below(gun, S.ids.righthand) then
		return false
	end
	local parent = parents[gun]
	if m[parent] == nil or parent == S.ids.rightarm or below(parent, S.ids.rightarm) then
		return false
	end
	local body = Q.axisAngle(0, 1, 0, math.atan(f.forward.x, f.forward.z))
	local r = Q.normalize(Q.mul(Q.axisAngle(f.left.x, f.left.y, f.left.z, math.rad(S.slingPitch)), body))
	local t = Q.sub(Q.add(eye, toWorld(f, S.slingPoint)), Q.rotate(r, grip))
	local pR, pT = m[parent].r, m[parent].t
	write(soldier, ragdoll, gun, Q.mul(Q.conj(pR), r), Q.rotate(Q.conj(pR), Q.sub(t, pT)), m[gun].loc.s)
	m[gun].r, m[gun].t = r, t
	return true
end

-- The weapon in the left hand (flag 128: the VR player's M67 drawn in the off hand, #54): the drawn weapon, which the game holds in the right,
-- carried with the left instead: where the animation's right hand holds it (grip, gripOnGun) put at the left hand, its animated turn kept and
-- turned with the left wrist's turn when that follows. moved: how far arm() moved the left hand.
local function leftCarry(soldier, ragdoll, m, moved, grip, turn, place)
	local gun, hand = S.ids.weapon, S.ids.lefthand
	if m[gun] == nil or m[hand] == nil or grip == nil or below(gun, S.ids.righthand) then
		return false
	end
	local parent = parents[gun]
	if m[parent] == nil or parent == S.ids.rightarm or below(parent, S.ids.rightarm) or parent == S.ids.leftarm or below(parent, S.ids.leftarm) then
		return false
	end
	local r = turn ~= nil and Q.normalize(Q.mul(turn, m[gun].r)) or m[gun].r
	local t = place or Q.sub(Q.add(m[hand].t, moved or Q.v(0, 0, 0)), Q.rotate(r, grip))
	local pR, pT = m[parent].r, m[parent].t
	write(soldier, ragdoll, gun, Q.mul(Q.conj(pR), r), Q.rotate(Q.conj(pR), Q.sub(t, pT)), m[gun].loc.s)
	m[gun].r, m[gun].t = r, t
	return true
end

-- Shake measure (the report's motion line, 'set motion on'): the drawn right hand's place and the drawn gun's forward as the engine holds
-- them now, frame to frame: the mean of each frame's distance from the middle of its neighbours (mm; a smooth path gives ~0) and the
-- same for the gun's direction (degrees).
S.shake = { n = 0, hand = 0, gun = 0 }
function S.noteDrawn(soldier)
	local ragdoll = soldier ~= nil and soldier.ragdollComponent or nil
	if ragdoll == nil then
		return
	end
	local p = rawWorld(ragdoll, S.ids.righthand)
	local _, gr = rawWorld(ragdoll, S.ids.weapon)
	if p == nil or gr == nil then
		return
	end
	local d = Q.rotate(gr, Q.v(0, 0, 1))
	local h = S.shake
	h.pitch = math.deg(math.asin(math.max(-1, math.min(1, d.y))))
	if h.p2 ~= nil then
		local mid = Q.scale(Q.add(h.p2, p), 0.5)
		local dm = Q.unit(Q.add(h.d2, d))
		h.n = h.n + 1
		h.hand = h.hand + Q.length(Q.sub(h.p1, mid)) * 1000
		h.gun = h.gun + math.deg(math.acos(math.max(-1, math.min(1, Q.dot(h.d1, dm)))))
	end
	h.p2, h.d2, h.p1, h.d1 = h.p1, h.d1, p, d
end
function S.shakeSummary()
	local h = S.shake
	local text = string.format('drawn gun pitch now %.1f degrees; ', h.pitch or 0) .. (h.n > 0 and string.format('drawn hand shake %.2f mm, gun %.3f degrees a frame (over %d frames)', h.hand / h.n, h.gun / h.n, h.n) or 'no drawn frames')
	h.n, h.hand, h.gun = 0, 0, 0
	return text
end

-- The arms as drawn (the report's motion line): each side's shoulder joint from its collar bone (cm, out/up/ahead), the elbow's rise out of straight
-- down about the shoulder-hand line (degrees, 90 level with it) and the elbow's shake as noteDrawn's hand's (mm).
S.armSeen = {}
function S.noteArms(soldier)
	local ragdoll = soldier.ragdollComponent
	local f = frameOf(soldier)
	local r, l = rawWorld(ragdoll, S.ids.rightarm), rawWorld(ragdoll, S.ids.leftarm)
	if r ~= nil and l ~= nil then
		S.armSeen.blade = math.deg(math.atan(Q.dot(Q.sub(l, r), f.forward), Q.dot(Q.sub(l, r), f.left)))
	end
	for _, side in ipairs({ 'right', 'left' }) do
		local ua, out = S.ids[side .. 'arm'], side == 'left' and 1 or -1
		local c, s, e, h = rawWorld(ragdoll, parents[ua]), rawWorld(ragdoll, ua), rawWorld(ragdoll, S.ids[side .. 'forearm']), rawWorld(ragdoll, S.ids[side .. 'hand'])
		if c == nil or s == nil or e == nil or h == nil then
			return
		end
		local x = Q.sub(s, c)
		local dir = Q.unit(Q.sub(h, s))
		local function perp(v) return Q.unit(Q.sub(v, Q.scale(dir, Q.dot(v, dir)))) end
		local flare = math.deg(math.acos(math.max(-1, math.min(1, Q.dot(perp(Q.sub(e, s)), perp(Q.v(0, -1, 0)))))))
		local v = S.armSeen[side] or { n = 0, shake = 0, flare = 0 }
		S.armSeen[side] = v
		v.shoulder = Q.v(Q.dot(x, f.left) * out * 100, x.y * 100, Q.dot(x, f.forward) * 100)
		if v.b ~= nil then
			v.n, v.flare = v.n + 1, v.flare + flare
			v.shake = v.shake + Q.length(Q.sub(v.b, Q.scale(Q.add(v.a, e), 0.5))) * 1000
		end
		v.a, v.b = v.b or e, e
	end
end
function S.armSummary()
	local out = { string.format('shoulders %.0f degrees off square', S.armSeen.blade or 0) }
	for side, v in pairs(S.armSeen) do
		if side ~= 'blade' and v.n > 0 then
			table.insert(out, string.format('%s elbow %.0f degrees out, shake %.2f mm, shoulder %.1f/%.1f/%.1f cm', side, v.flare / v.n, v.shake / v.n,
				v.shoulder.x, v.shoulder.y, v.shoulder.z))
		end
	end
	S.armSeen = {}
	return table.concat(out, '; ')
end

function S.apply(soldier, pose, parts)
	local ragdoll = soldier.ragdollComponent
	if ragdoll == nil then
		return 'no ragdoll'
	end
	local ids = S.ids
	local need = { ids.head }
	local body = parts.right or parts.left or parts.lean ~= false
	if body then
		table.insert(need, ids.camera)
	end
	if parts.right then
		table.insert(need, ids.righthand)
		table.insert(need, ids.weapon)
		table.insert(need, S.fingers.right.middle[1]) -- (the palm of an item in the hand: heldPlace)
	end
	if parts.left then
		table.insert(need, ids.lefthand)
		table.insert(need, ids.weapon) -- (the left wrist's turn goes through the gun's frame: issue #18)
		table.insert(need, S.fingers.left.middle[1])
	end
	local function has(flag)
		return math.floor((pose.flags or 0) / flag) % 2 == 1
	end
	local magOut = parts.mags ~= false and body and has(8192)
	local magHand = magOut and ((has(2048) and parts.left and 'left') or (has(4096) and parts.right and 'right')) or nil
	if magOut then
		for _, name in ipairs(kMagParts) do
			local bone = S.idOf(name)
			if bone ~= nil then
				table.insert(need, bone)
			end
		end
		if magHand ~= nil then
			local f = S.fingers[magHand]
			table.insert(need, f.index[1])
			table.insert(need, f.pinky[1])
		end
	end
	local m = S.model(soldier, ragdoll, need)
	if m == nil then
		return 'no pose'
	end
	local f = frameOf(soldier)
	if parts.seat and m[ids.head] ~= nil then
		-- (a vehicle's seat, issue #24: the head put along the soldier's own transform, which tilts with the vehicle and turns and rises with a
		-- gunner's gun, and turned from there: the bone is x up, y forward, z left. Not onto the animated head: a passenger's looks about by
		-- itself, 35 degrees aside, and a gunner's already looks up with the gun; measured in the Growler, 2026-12-25)
		f = S.seatFrame(soldier)
		local r, rest = m[ids.head].r, Q.fromBasis(f.up, f.forward, f.left)
		r.x, r.y, r.z, r.w = rest.x, rest.y, rest.z, rest.w
	end
	local natural = parts.elbows ~= false -- ('set elbows off': the shoulders and the elbows' sides as the animation has them, as before 0.2.46)
	local done = {}
	pose.calmState = pose.calmState or {}
	local calmState = pose.calmState
	local ck = calmFactor(calmState, parts.calm and tonumber(parts.calm) or 0)
	if parts.lean ~= false and leanBody(soldier, ragdoll, m, pose.head ~= nil and toWorld(f, Q.v(pose.head.x, 0, pose.head.z)) or nil, f,
		calmState, parts.torso ~= false and ck or nil, natural) then
		table.insert(done, 'lean')
	end
	if natural and body and (parts.right or parts.left) then
		settleShoulders(soldier, ragdoll, m, f, calmState, ck)
	end
	local eye = body and m[ids.camera].t or nil -- the soldier's eye as its skeleton has it: the VR player's hands are measured from their eyes
	if eye ~= nil and ck < 1 then
		-- (the eye's place in the body, steadied: see calmFactor)
		local feet = soldier.worldTransform.trans
		local rel = Q.sub(eye, Q.v(feet.x, feet.y, feet.z))
		local v = Q.v(Q.dot(rel, f.left), Q.dot(rel, f.up), Q.dot(rel, f.forward))
		local e = calmState.eye
		if e == nil or Q.length(Q.sub(e, v)) > 0.6 then
			e = v -- (first, or a jump no animation makes: a respawn, a seat)
		else
			e = Q.add(e, Q.scale(Q.sub(v, e), ck))
		end
		calmState.eye = e
		eye = Q.add(Q.v(feet.x, feet.y, feet.z), toWorld(f, e))
	end
	-- the gun on the sling (flag 64), its grip read before the arm moves; else the gun's aim (flag 32): one turn for the right hand, the gun
	-- and the left hand's seat on it, under the wrists' own turns
	local away = parts.sling ~= false and math.floor((pose.flags or 0) / 64) % 2 == 1
	local inLeft = not away and parts.itemleft ~= false and math.floor((pose.flags or 0) / 128) % 2 == 1
	local grip = (away or inLeft) and gripOnGun(m) or nil
	-- (No aim sent: level ahead. With the VR mod keeping the written bones through the animation (remotepose.cpp, tag 1.0001) the Lua reads its
	-- own kept values back, so a written bone's "animated" turn is the one it had when posing began: the spawn's lowered rifle hung straight down,
	-- bench 2026-12-14. A pose with its aim is set outright and never was.)
	-- The held thing turned as the controller holds it (parts.held, on unless 'set held off'): the gun along the ray with the wrist's roll; the knife
	-- (flag 256) with its blade along the ray and the M67 (flag 512) upright in the hand, as the VR player's own view draws them at the controller.
	-- Off: the gun's forward turned to the aim alone (aimFix), the animation's roll kept, the right wrist's cant on top.
	local held = parts.held ~= false and parts.aim ~= false and not away
	local what = math.floor((pose.flags or 0) / 256) % 2 == 1 and 'knife' or (math.floor((pose.flags or 0) / 512) % 2 == 1 and 'grenade' or 'gun')
	local aimR = held and aimWorld(f, pose.aim or 0, parts.wrists ~= false and cantOf(pose) or 0) or nil -- ('set wrists off': no roll, as before)
	local fix
	if held and not inLeft then
		fix = heldFix(m, aimR, S.heldBase[what])
	else
		fix = not away and not inLeft and parts.aim ~= false and aimFix(m, f, pose.aim or 0) or nil
	end
	local leftFix = nil -- (the item in the left, flag 128 with 256 or 512: the left controller's frame, its turn from the right one's sent as the left's)
	if held and inLeft and what ~= 'gun' and pose.turns ~= nil and pose.turns[4] ~= nil then
		local rel = Q.normalize(Q.new(pose.turns[1], pose.turns[2], pose.turns[3], pose.turns[4]))
		leftFix = heldFix(m, Q.mul(aimR, rel), S.heldBase[what])
		S.heldLast = leftFix and { soldier = soldier, what = what, target = Q.mul(Q.mul(aimR, rel), S.heldBase[what]), at = clock() } or S.heldLast
	elseif fix ~= nil and held then
		S.heldLast = { soldier = soldier, what = what, target = Q.mul(aimR, S.heldBase[what]), at = clock() }
	end
	if S.checking then
		checkHand(ragdoll, 'right', ids.righthand)
		checkHand(ragdoll, 'left', ids.lefthand)
		if eye ~= nil then
			local feet = soldier.worldTransform.trans
			local rel = Q.sub(eye, Q.v(feet.x, feet.y, feet.z))
			local v = Q.v(Q.dot(rel, f.left), Q.dot(rel, f.up), Q.dot(rel, f.forward))
			local e = S.eyeJumps
			if e.last ~= nil and #e.samples < 1024 then
				table.insert(e.samples, Q.length(Q.sub(v, e.last)) * 100)
			end
			e.last = v
		end
	end
	local function bend(side, ua, fa, h, target, turn)
		if not natural then
			return arm(soldier, ragdoll, m, ua, fa, h, target, turn)
		end
		calmState[side] = calmState[side] or {}
		return armNatural(soldier, ragdoll, m, ua, fa, h, target, turn, calmState[side], calmState.dt or 0, f, side == 'left' and 1 or -1, soldier.worldTransform.trans.y)
	end
	local rightAt, rightTurn, gunCarried, gunNow = nil, nil, false, nil
	local handNow = {} -- (each hand's wrist where it was put and its turn's change: the magazine's)
	if parts.right and pose.right ~= nil then
		local target = Q.add(eye, toWorld(f, pose.right))
		local turn = parts.wrists ~= false and pose.turns ~= nil and turnInWorld(m, pose.turns[5], pose.turns[6], pose.turns[7], pose.turns[8]) or nil
		local canted = turn ~= nil
		if fix ~= nil and held then
			turn = fix -- (the cant in it already)
		elseif fix ~= nil then
			turn = turn and Q.normalize(Q.mul(fix, turn)) or fix
		end
		-- (on the bench the aim's turn on the hand alone, the gun bone alone and both looked the same, 30 degrees up as the chain read:
		-- the drawn gun isn't turned twice; both are kept so the hand and gun stay together)
		local ok, moved = bend('right', ids.rightarm, ids.rightforearm, ids.righthand, target, turn)
		if ok and moved ~= nil and m[ids.righthand] ~= nil then
			-- (where the right hand and the gun went, for the left hand's seat on the gun below; moved is scratch, reused by the next arm)
			rightAt = Q.add(m[ids.righthand].t, Q.v(moved.x, moved.y, moved.z))
			rightTurn = turn
			handNow.right = { t = rightAt, turn = turn }
		end
		if ok and inLeft then
			table.insert(done, 'right')
			S.check.right = S.check.right or {}
			S.check.right.target = target
		elseif ok and away then
			table.insert(done, slingGun(soldier, ragdoll, m, f, eye, grip) and 'right+sling' or 'right')
			S.check.right = S.check.right or {}
			S.check.right.target = target
		elseif ok then
			local place = held and what ~= 'gun' and fix ~= nil and heldPlace(m, ids.righthand, S.fingers.right.middle[1], rightAt, turn, aimR, what) or nil
			gunCarried, gunNow = carryGun(soldier, ragdoll, m, moved, turn, place)
			table.insert(done, gunCarried and ('right+' .. what .. (fix and (held and '+held' or '+aim') or '') .. (canted and '+cant' or '')) or 'right')
			S.check.right = S.check.right or {}
			S.check.right.target = target
		end
	end
	if parts.left and pose.left ~= nil then
		local target = Q.add(eye, toWorld(f, pose.left))
		local turn = parts.wrists ~= false and pose.turns ~= nil and turnInWorld(m, pose.turns[1], pose.turns[2], pose.turns[3], pose.turns[4]) or nil
		local leftOn = math.floor((pose.flags or 0) / 16) % 2 == 1
		if leftFix ~= nil then
			turn = leftFix
		elseif fix ~= nil and leftOn then
			turn = turn and Q.normalize(Q.mul(fix, turn)) or fix -- (the left hand on the gun turns with it)
		end
		-- The left hand on the gun seated where the game's own animation grips this gun (its handguard, or the foregrip when one is fitted),
		-- carried with the gun as the right hand moved and turned it, instead of at the controller's place: the others' gun isn't the VR
		-- player's to the millimetre, and a hand beside it looked off. Only when that seat is near the controller's place (the animation's left
		-- hand on the gun, not off at a reload or a gesture); 'set gunseat off' for the controller's place as before. seat: the gap in cm.
		local seated, gapSeen = nil, nil
		if leftOn and gunCarried and rightAt ~= nil and parts.gunseat ~= false and m[ids.lefthand] ~= nil then
			local rel = Q.sub(m[ids.lefthand].t, m[ids.righthand].t)
			local seat = Q.add(rightAt, rightTurn ~= nil and Q.rotate(rightTurn, rel) or rel)
			local gap = Q.length(Q.sub(seat, target))
			gapSeen = gap
			if gap < 0.35 then
				target, turn, seated = seat, rightTurn, gap
			end
		end
		local ok, moved = bend('left', ids.leftarm, ids.leftforearm, ids.lefthand, target, turn)
		if ok and moved ~= nil and m[ids.lefthand] ~= nil then
			handNow.left = { t = Q.add(m[ids.lefthand].t, Q.v(moved.x, moved.y, moved.z)), turn = turn }
		end
		if ok then
			local place = nil
			if leftFix ~= nil and moved ~= nil then
				local rel = Q.normalize(Q.new(pose.turns[1], pose.turns[2], pose.turns[3], pose.turns[4]))
				place = heldPlace(m, ids.lefthand, S.fingers.left.middle[1], Q.add(m[ids.lefthand].t, Q.v(moved.x, moved.y, moved.z)), turn, Q.mul(aimR, rel), what)
			end
			local carried = inLeft and leftCarry(soldier, ragdoll, m, moved, grip, turn, place)
			table.insert(done, (turn and 'left+turn' or 'left') .. (carried and ('+' .. (leftFix and what .. '+held' or 'item')) or '') ..
				(seated and string.format('+seat%.0fcm', seated * 100) or (gapSeen and string.format('+free%.0fcm', gapSeen * 100) or '')))
			S.check.left = S.check.left or {}
			S.check.left.target = target
		end
	end
	if magOut and gunNow ~= nil then
		local hand, now = nil, magHand ~= nil and handNow[magHand] or nil
		if now ~= nil then
			local bones, wrist = S.fingers[magHand], m[magHand == 'left' and ids.lefthand or ids.righthand]
			local function from(bone)
				local rel = Q.sub(m[bone].t, wrist.t)
				return now.turn ~= nil and Q.rotate(now.turn, rel) or rel
			end
			hand = { t = now.t, index = from(bones.index[1]), pinky = from(bones.pinky[1]), middle = from(bones.middle[1]) }
		end
		S.magLast = magazine(soldier, ragdoll, m, gunNow, hand) and (hand ~= nil and 'mag ' .. magHand or 'mag gone') or 'no mag bone'
		table.insert(done, S.magLast)
	end
	if parts.fingers ~= false and pose.fingers ~= nil and (parts.right or parts.left) then
		local leftOnGun = math.floor((pose.flags or 0) / 16) % 2 == 1
		table.insert(done, 'fingers:' .. fingers(soldier, ragdoll, pose.fingers, leftOnGun, away or inLeft, parts.mags ~= false and has(2048),
			parts.mags ~= false and has(4096)))
	end
	if parts.head and pose.yaw ~= nil and ck < 1 and m[ids.head] ~= nil then
		-- (the head's animated turn steadied as the eye is: the bob and sway calmed, the VR player's own turn put on top as before)
		local h = calmState.head
		calmState.head = h and nlerp(h, m[ids.head].r, ck) or Q.normalize(m[ids.head].r)
		local c = calmState.head
		m[ids.head].r.x, m[ids.head].r.y, m[ids.head].r.z, m[ids.head].r.w = c.x, c.y, c.z, c.w
	end
	if parts.head and pose.yaw ~= nil and S.fast then
		-- yaw about up, then pitch about left, then roll about forward, on the animated head (no tables made: issue #5)
		local turn, axis, tmp, loc = scratch.turn, scratch.axis, scratch.tmp, scratch.loc
		axisAngleInto(turn, f.up.x, f.up.y, f.up.z, pose.yaw)
		axisAngleInto(axis, f.left.x, f.left.y, f.left.z, -(pose.pitch or 0))
		mulInto(tmp, turn, axis)
		axisAngleInto(axis, f.forward.x, f.forward.y, f.forward.z, pose.roll or 0)
		mulInto(turn, tmp, axis)
		mulInto(tmp, turn, m[ids.head].r)
		write(soldier, ragdoll, ids.head, conjMulInto(loc, m[parents[ids.head]].r, tmp), m[ids.head].loc.t, m[ids.head].loc.s)
		table.insert(done, 'head')
	elseif parts.head and pose.yaw ~= nil then
		local turn = Q.mul(Q.axisAngle(f.up.x, f.up.y, f.up.z, pose.yaw), Q.axisAngle(f.left.x, f.left.y, f.left.z, -(pose.pitch or 0)))
		turn = Q.mul(turn, Q.axisAngle(f.forward.x, f.forward.y, f.forward.z, pose.roll or 0))
		local headR = Q.mul(turn, m[ids.head].r)
		write(soldier, ragdoll, ids.head, Q.mul(Q.conj(m[parents[ids.head]].r), headR), m[ids.head].loc.t, m[ids.head].loc.s)
		table.insert(done, 'head')
	end
	return #done > 0 and table.concat(done, '+') or 'nothing'
end

-- Diagnostics: model-space positions of the main bones, and the chain's names.
-- The held line of the report: the drawn weapon bone as the engine has it now against the frame written for it last (held, flag 256/512), and
-- where its pointing axis points (the gun's muzzle z, the knife's blade -y, the M67's top y): degrees up and left of the body's forward.
S.heldAxis = { gun = Q.v(0, 0, 1), knife = Q.v(0, -1, 0), grenade = Q.v(0, 1, 0) }
function S.heldSummary()
	local h = S.heldLast
	if h == nil or clock() - h.at > 2 then
		return 'nothing held posed in the last 2 s'
	end
	local ok, ragdoll = pcall(function() return h.soldier.ragdollComponent end)
	if not ok or ragdoll == nil then
		return 'no ragdoll'
	end
	local _, r = rawWorld(ragdoll, S.ids.weapon)
	if r == nil then
		return 'no weapon bone'
	end
	local off = math.deg(2 * math.acos(math.min(1, math.abs(Q.dot(r, h.target) + r.w * h.target.w))))
	local f = frameOf(h.soldier)
	local function where(q)
		local d = Q.rotate(q, S.heldAxis[h.what])
		return string.format('%.0f up %.0f left', math.deg(math.asin(math.max(-1, math.min(1, Q.dot(d, f.up))))), math.deg(math.atan(Q.dot(d, f.left), Q.dot(d, f.forward))))
	end
	return string.format('%s: drawn %.1f degrees off the frame written; points %s (written %s)', h.what, off, where(r), where(h.target))
end

function S.describe(soldier)
	local ragdoll = soldier.ragdollComponent
	if ragdoll == nil then
		return 'no ragdoll'
	end
	local ids = S.ids
	local list = { ids.hips, ids.head, ids.rightarm, ids.rightforearm, ids.righthand, ids.leftarm, ids.lefthand, ids.weapon, ids.camera }
	if not loadHierarchy() then
		return 'no hierarchy (' .. tostring(S.error) .. ')'
	end
	-- (straight from the engine's chain: the posing's own memory is neither read nor disturbed)
	local parts = {}
	for _, bone in ipairs(list) do
		local t = rawWorld(ragdoll, bone)
		if t == nil then
			return 'no pose for ' .. S.nameOf(bone)
		end
		table.insert(parts, string.format('%s=%.2f,%.2f,%.2f', S.nameOf(bone), t.x, t.y, t.z))
	end
	local function chainOf(from)
		local chain = {}
		local b = from
		while b ~= nil and b >= 0 and #chain < 12 do
			table.insert(chain, string.format('%d:%s', b, S.nameOf(b)))
			b = parents[b]
		end
		return table.concat(chain, '<')
	end
	-- The hands' and the gun's turn as the animation has them, their own axes in the soldier's body frame (left, up, forward): what the
	-- controllers' turns will be measured against for the others' view of the wrists (issue #18).
	local f = frameOf(soldier)
	local axes = {}
	for _, bone in ipairs({ ids.righthand, ids.lefthand, ids.weapon }) do
		local _, r = rawWorld(ragdoll, bone)
		local words = {}
		for _, a in ipairs({ { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }) do
			local v = Q.rotate(r, Q.v(a[1], a[2], a[3]))
			table.insert(words, string.format('(%.2f %.2f %.2f)', Q.dot(v, f.left), Q.dot(v, f.up), Q.dot(v, f.forward)))
		end
		table.insert(axes, S.nameOf(bone) .. ' x' .. words[1] .. ' y' .. words[2] .. ' z' .. words[3])
	end
	return table.concat(parts, ' ') .. ' | weapon ' .. chainOf(ids.weapon) .. ' | axes in left/up/forward: ' .. table.concat(axes, '; ')
end

-- Whether the head holds the animation's own turn: not one of ours, whose scale carries the mark (1.0001 written, 1.0002 put back by the VR mod).
-- A soldier not drawn isn't animated, so ours stays in it for as long as that takes.
function S.headIsAnimated(soldier)
	local ragdoll = soldier.ragdollComponent
	local qt = ragdoll ~= nil and S.ids ~= nil and S.ids.head ~= nil and ragdoll:GetLocalTransform(S.ids.head) or nil
	return qt ~= nil and math.abs(qt.transAndScale.w - 1.00015) > 0.0001
end

-- A seated soldier (issue #24): the synced yaw, the transform's left/up/forward and the head's and the upper spine's own axes in the world.
function S.describeSeat(soldier)
	local ragdoll = soldier.ragdollComponent
	if ragdoll == nil or not loadHierarchy() then
		return nil
	end
	local w = soldier.worldTransform
	local words = { string.format('yaw=%.2f left=%.2f,%.2f,%.2f up=%.2f,%.2f,%.2f fwd=%.2f,%.2f,%.2f', soldier.authoritativeYaw or 0, w.left.x, w.left.y,
		w.left.z, w.up.x, w.up.y, w.up.z, w.forward.x, w.forward.y, w.forward.z) }
	for _, bone in ipairs({ S.ids.head, S.ids.spine2 }) do
		local _, r = rawWorld(ragdoll, bone)
		if r == nil then
			return nil -- (not drawn: a closed vehicle)
		end
		for i, a in ipairs({ Q.v(1, 0, 0), Q.v(0, 1, 0), Q.v(0, 0, 1) }) do
			local v = Q.rotate(r, a)
			table.insert(words, string.format('%s%s=%.2f,%.2f,%.2f', S.nameOf(bone), ({ 'X', 'Y', 'Z' })[i], v.x, v.y, v.z))
		end
	end
	return table.concat(words, ' ')
end

return S
