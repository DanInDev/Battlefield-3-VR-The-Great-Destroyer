-- The mirror's body (bfvr.sync mirror me): VR_Stand walks, turns, crouches, jumps and shoots as the player it mirrors, so one player alone sees how
-- others see them on the move. The head, arms, gun and fingers come by the pose relay as any VR player's do; this is only what the game itself
-- carries for a real player (where the soldier is, its aim, its pose, its buttons). Engine-free: tools/mirrorbodytest.cpp.
--
-- The walk follows where the player really went, not their stick: a soldier's place is always known to the server, and it holds the copy to the
-- player's path however the two's speeds differ. Yaw as BF3 has it: forward (-sin, cos) in x, z, right (-cos, -sin), growing to the right.
local M = {}

M.run = 4.0 -- m/s that a full stick is taken for; the pull to the path makes up for a wrong guess
M.pull = 2.5 -- m/s asked for per metre off the path
M.near = 0.06 -- m off the path that is left alone, so a still player's copy stands still
M.lost = 2.5 -- m off the path (a wall between) ...
M.lostFor = 1.0 -- ... for this many seconds: the path starts again from where the copy is
M.jump = 3.0 -- m in one step is no walking (a respawn, a bench command that moved them): the path starts again

local pi2 = 2 * math.pi

function M.Wrap(a)
	return a - pi2 * math.floor(a / pi2)
end

-- The smallest turn from a to b, -pi..pi.
function M.Off(a, b)
	return M.Wrap(b - a + math.pi) - math.pi
end

-- A step on the ground (x, z) as someone turned by `turn` would make it: forward stays forward, right stays right.
function M.Turned(x, z, turn)
	local f, r, s, c = z, -x, math.sin(turn), math.cos(turn)
	return -f * s - r * c, f * c - r * s
end

-- turn: how far the copy's facing is from the player's (radians): 0 the same way, pi face to face.
function M.New(turn)
	return { turn = turn, from = nil, to = nil, last = nil, vx = 0, vz = 0, off = 0, lostTime = 0, restarts = 0 }
end

local function anchor(s, me, it)
	s.from, s.to = { x = me.x, z = me.z }, { x = it.x, z = it.z }
	s.last = { x = me.x, z = me.z }
	s.vx, s.vz, s.off, s.lostTime = 0, 0, 0, 0
end

local function unit(v)
	return math.max(-1, math.min(1, v))
end

-- One server step. me { x, z, yaw }, it { x, z }. Answers the copy's yaw, throttle (forward +) and strafe (right +), -1..1.
function M.Step(s, dt, me, it)
	local yaw = M.Wrap(me.yaw + s.turn)
	if dt <= 0 then
		return yaw, 0, 0
	end
	if s.from == nil then
		anchor(s, me, it)
	elseif math.sqrt((me.x - s.last.x) ^ 2 + (me.z - s.last.z) ^ 2) > M.jump then
		anchor(s, me, it)
		s.restarts = s.restarts + 1
	end
	-- (the player's speed, eased over about 0.1 s: a soldier's place moves in uneven steps)
	local k = math.min(1, dt / 0.1)
	s.vx = s.vx + ((me.x - s.last.x) / dt - s.vx) * k
	s.vz = s.vz + ((me.z - s.last.z) / dt - s.vz) * k
	s.last.x, s.last.z = me.x, me.z
	local px, pz = M.Turned(me.x - s.from.x, me.z - s.from.z, s.turn)
	local ex, ez = s.to.x + px - it.x, s.to.z + pz - it.z
	s.off = math.sqrt(ex * ex + ez * ez)
	s.lostTime = s.off > M.lost and s.lostTime + dt or 0
	if s.lostTime > M.lostFor then
		anchor(s, me, it)
		s.restarts = s.restarts + 1
		return yaw, 0, 0
	end
	local wx, wz = M.Turned(s.vx, s.vz, s.turn)
	if s.off > M.near then
		wx, wz = wx + ex * M.pull, wz + ez * M.pull
	end
	local sin, cos = math.sin(yaw), math.cos(yaw)
	local throttle, strafe = (-wx * sin + wz * cos) / M.run, (-wx * cos - wz * sin) / M.run
	if math.sqrt(throttle * throttle + strafe * strafe) < 0.05 then
		return yaw, 0, 0
	end
	return yaw, unit(throttle), unit(strafe)
end

return M
