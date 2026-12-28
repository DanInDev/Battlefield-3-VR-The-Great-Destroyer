-- bfvr-sync, client side (docs/VR-TOGETHER.md, docs/VR-SYNC-PLAN.md steps 4-6).
--   1. This player's VR pose from the VR mod on 127.0.0.1 (GET /pose, one line of numbers), when it answers.
--   2. Sent to the server 30 times a second (as fast as the server steps, at most 60, with another VR player within 12 m); the server checks it and hands it to everyone else.
--   3. Every other VR player's latest pose put on their soldier each frame: head turned, arms bent to the hands, the gun in the
--      right hand. Our own soldier is left alone (we see through its eyes).
-- Pose line (body frame, relative to the soldier's eye: x left, y up, z forward; metres, radians; angles relative to the aim):
--   seq time_ms head_x head_y head_z yaw pitch roll left_x left_y left_z right_x right_y right_z [flags]
-- and a second line "ammo <outs> <ins> <reloads>": magazines taken out and pushed home by hand, and X held, so far (issue #10). Each
-- new one goes to the server, which sets the gun's rounds; when it can't, it says 'tap' and the VR mod taps the game's own reload
-- (GET /ammo/tap).

local Q = require('qmath')
local S = require('skeleton')
local Objectives = require('objectives')
local HudElements = require('hudelements')
local EmptySwitch = require('__shared/emptyswitch')
local AutoReload = require('__shared/autoreload') -- (#130)
local WorldMarks = require('worldmarks')
local Suppression = require('suppression')
local PoseSend = require('__shared/posesend')
local CopyButton = require('copybutton') -- (the headset's button for a bot that copies this player)
local GunFeel = require('gunfeel')
require('shotcheck') -- (a bench check)
local GunSway = require('__shared/gunsway')
local Glare = require('glare')
local Lives = require('lives') -- (#72: a revive's guns are the ones that went down)
local GunLights = require('gunlights')
local Launcher = require('launcher') -- (#78: the launcher under the rifle by hand)

local config = { url = 'http://127.0.0.1:47290/pose', send = true, apply = true, head = true, left = true, right = true, lean = true, stress = false, full = 30,
	preview = true, fake = nil, wrists = true,
	elbows = true, rate = 30, closeRate = 60, mags = true, settle = true, stale = 1000, interp = 'auto', motion = false, aim = true, calm = 0.6, torso = true, sling = true, mark = false, tag = 1.0001, passes = '5', bones = false, fingers = true, seats = true, gunseat = true, held = true }
local bridge = { inFlight = false, nextTry = 0, ok = 0, failed = 0, pose = nil, at = 0, answeredAt = 0, lastText = '-' }
local relay = { since = 0, sent = 0, received = 0, rate = 30, rateAt = 0 }
local others = {} -- [name] = { target = pose, shown = pose, at = ms }
local applied = { frames = 0, last = '-', error = nil }

local magazines = { outs = nil, ins = nil, reloads = nil, shells = nil, glIns = nil, glOuts = nil, glMagOut0 = nil, glMagOut1 = nil, glMagIns = nil, sent = 0, taps = 0, set = 0, last = '-' }

-- The second line's counts: the first seen is where we start; each one more than last time is a magazine to tell the server about.
local function magazineCounts(line)
	local outs, ins, reloads, rest = string.match(line or '', '^ammo (%d+) (%d+) (%d+)(.*)$')
	outs, ins, reloads = tonumber(outs), tonumber(ins), tonumber(reloads)
	-- (then a shell pushed into a tube shotgun, #38, and a round into or out of the grenade launcher under the rifle, #39; a DLL from before
	-- sends fewer)
	local more = {}
	for word in string.gmatch(rest or '', '%d+') do
		table.insert(more, tonumber(word))
	end
	local shells, glIns, glOuts = more[1], more[2], more[3]
	-- (then the M26's magazine out with 0 or 1 left in its chamber, and in, #78)
	local glMagOut0, glMagOut1, glMagIns = more[4], more[5], more[6]
	if outs == nil or ins == nil or reloads == nil then
		return
	end
	if magazines.outs ~= nil then
		-- (out before in: a magazine knocked out by a fresh one and that one seated within one poll keep their order)
		for _ = magazines.outs + 1, outs do
			NetEvents:Send('bfvr:sync:ammo', 'out')
			magazines.sent = magazines.sent + 1
		end
		for _ = magazines.ins + 1, ins do
			NetEvents:Send('bfvr:sync:ammo', 'in')
			magazines.sent = magazines.sent + 1
		end
		for _ = magazines.reloads + 1, reloads do
			NetEvents:Send('bfvr:sync:ammo', 'reload')
			magazines.sent = magazines.sent + 1
		end
		for _, c in ipairs({ { 'shells', shells, 'shell' }, { 'glOuts', glOuts, 'glout' }, { 'glIns', glIns, 'glin' },
			{ 'glMagOut0', glMagOut0, 'glmagout0' }, { 'glMagOut1', glMagOut1, 'glmagout1' }, { 'glMagIns', glMagIns, 'glmagin' } }) do
			local before = magazines[c[1]]
			if c[2] ~= nil and before ~= nil then
				for _ = before + 1, c[2] do
					NetEvents:Send('bfvr:sync:ammo', c[3])
					magazines.sent = magazines.sent + 1
				end
			end
		end
	end
	magazines.outs, magazines.ins, magazines.reloads, magazines.shells, magazines.glIns, magazines.glOuts = outs, ins, reloads, shells, glIns, glOuts
	magazines.glMagOut0, magazines.glMagOut1, magazines.glMagIns = glMagOut0, glMagOut1, glMagIns
end

-- A grenade's throw from the VR mod (#54, src/throwwire.h): the third line "throw <seq> vl vu vf ol ou of [what]" (body frame; what a gadget's kind, #97). The first seq seen
-- is where we start; a newer one goes to our server (grenadethrow.lua), which writes it into the M67's shot and answers bfvr:sync:throwready,
-- told back to the mod (GET /throwready/<seq>/<1|0>) so it fires the game's throw.
local throws = { seq = nil, pending = nil, sent = 0, answered = 0, last = '-' }
local function throwLine(line)
	local seq, rest = string.match(line or '', '^throw (%d+)(.*)$')
	seq = tonumber(seq)
	if seq == nil then
		return
	end
	if throws.seq ~= nil and seq > throws.seq then
		local n = {}
		for word in string.gmatch(rest, '%S+') do
			table.insert(n, tonumber(word))
		end
		if #n == 6 or #n == 7 then
			throws.pending = seq
			throws.sent = throws.sent + 1
			NetEvents:Send('bfvr:sync:throw', n[1], n[2], n[3], n[4], n[5], n[6], n[7] or 0)
		end
	end
	throws.seq = seq
end

NetEvents:Subscribe('bfvr:sync:throwready', function(ok, line)
	local seq = throws.pending or 0
	throws.pending = nil
	throws.answered = throws.answered + 1
	throws.last = tostring(line)
	Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/throwready/' .. seq .. '/' .. (ok and 1 or 0))), function(response) end)
end)

local function parse(text)
	local first, second = string.match(text, '^([^\n]*)\n?(.*)$')
	text = first or text
	-- (the ammo line, then the throw's: a DLL from before #54 sends the ammo line alone)
	local ammo, third = string.match(second or '', '^([^\n]*)\n?(.*)$')
	magazineCounts(ammo)
	throwLine(third)
	local n = {}
	for word in string.gmatch(text, '%S+') do
		local v = tonumber(word)
		if v == nil then
			return nil
		end
		table.insert(n, v)
	end
	if #n < 14 then
		return nil
	end
	for i = 3, 14 do
		if not Q.finite(n[i]) then
			return nil
		end
	end
	local pose = { head = Q.v(n[3], n[4], n[5]), yaw = n[6], pitch = n[7], roll = n[8], left = Q.v(n[9], n[10], n[11]),
		right = Q.v(n[12], n[13], n[14]), flags = n[15] or 0 }
	-- (flag 4: the wrists' turns follow, in the right aim's frame: the left grip's away from its usual seat, the gun's cant; issue #18)
	local flags = n[15] or 0
	local after = 16
	-- (flag 32: the aim's pitch follows, last, the turns' and fingers' places always written before it: posewire.h)
	local aimed = math.floor(flags / 32) % 2 == 1 and #n >= 28
	if #n >= 23 and (aimed or math.floor(flags / 4) % 2 == 1) then
		if math.floor(flags / 4) % 2 == 1 then
			pose.turns = { n[16], n[17], n[18], n[19], n[20], n[21], n[22], n[23] }
		end
		after = 24
	end
	-- (flag 8: the fingers follow, issue #21: left grip, left trigger, right grip, right trigger; flag 16: the left hand on the gun)
	if math.floor(flags / 8) % 2 == 1 and #n >= after + 3 then
		pose.fingers = { n[after], n[after + 1], n[after + 2], n[after + 3] }
	end
	if aimed then
		pose.aim = n[28]
	end
	return pose
end

-- In a vehicle's seat (issue #24) the VR mod gives the head's yaw in the game's world (flag 1024): told in our own body's axes, which sit along the seat (a
-- gunner's along the gun, raised with it; measured in the Growler, 2026-12-25: the driver's stayed at -157 with the camera 40 degrees either way). nil: out of it again.
local function fromSeat(pose)
	if math.floor((pose.flags or 0) / 1024) % 2 ~= 1 then
		return pose
	end
	local me = PlayerManager:GetLocalPlayer()
	if me == nil or me.soldier == nil or not me.inVehicle then
		return nil
	end
	pose.yaw, pose.pitch, pose.roll = Q.lookFromSeat(S.seatFrame(me.soldier), pose.yaw, pose.pitch, pose.roll)
	pose.flags = pose.flags - 1024
	return pose
end

-- 1. The local VR mod's pose. One request in flight; none for 2 s after a failure (no VR mod running: a plain VU player).
local function poll(now)
	if bridge.inFlight or now < bridge.nextTry then
		return
	end
	-- (in a vehicle's seat the VR mod gives the head's yaw in the world, not from the aim: issue #24, fromSeat; an older one takes the same path as /pose)
	local me = PlayerManager:GetLocalPlayer()
	local seat = me ~= nil and me.soldier ~= nil and me.inVehicle or false
	if seat ~= bridge.seat then
		bridge.seat, bridge.seatAt = seat, now -- (the answers of the next moment are still the other kind's: left out)
	end
	bridge.inFlight = true
	Net:GetHTTPAsync(seat and config.url .. '/seat' or config.url, function(response)
		bridge.inFlight = false
		local t = SharedUtils:GetTimeMS()
		local pose = response ~= nil and response.status == 200 and parse(response.body) or nil
		if response ~= nil and (response.status == 200 or response.status == 503) then
			bridge.answeredAt = t -- (#130: the VR mod is here, a pose or not)
		end
		local mine = pose ~= nil and fromSeat(pose) or nil
		if pose ~= nil and (mine == nil or t - (bridge.seatAt or -1000) < 60) then
			bridge.ok = bridge.ok + 1 -- (a seat's answer after getting out, or the other way: left out)
		elseif pose ~= nil then
			bridge.pose, bridge.at, bridge.ok = pose, t, bridge.ok + 1
			bridge.lastText = response.body
		elseif response ~= nil and response.status == 503 and string.find(response.body or '', '^throw ') then
			-- (the VR mod is there with no pose: no headset session, the bench. Its throw's line alone, asked for 4 times a second, #54)
			throwLine(response.body)
			bridge.failed = bridge.failed + 1
			bridge.nextTry = t + 250
		else
			bridge.failed = bridge.failed + 1
			bridge.nextTry = t + 2000
		end
	end)
end

-- A made-up pose for tests with nobody in a headset: 'sweep' turns the head and circles the hands, 'reach' holds the gun out.
local function fakePose(now)
	local t = now / 1000
	local still = {
		reach = { 0, 0, 0, Q.v(-0.05, -0.25, 0.55), Q.v(-0.12, -0.2, 0.45) },           -- the gun held out, both hands on it
		up = { 0, 0, 0, Q.v(0.25, -0.55, 0.05), Q.v(-0.2, 0.3, 0.2) },                -- right hand above the head, left down
		side = { 0, 0, 0, Q.v(0.65, -0.2, 0.1), Q.v(-0.15, -0.3, 0.3) },               -- left arm out to the left
		look = { 1.0, 0, 0, Q.v(-0.05, -0.25, 0.55), Q.v(-0.12, -0.2, 0.45) },          -- head turned 57 degrees left
		down = { 0, -0.6, 0, Q.v(-0.05, -0.25, 0.55), Q.v(-0.12, -0.2, 0.45) },         -- head looking down
		leanleft = { 0, 0, 0, Q.v(-0.05, -0.25, 0.55), Q.v(-0.12, -0.2, 0.45), Q.v(0.28, 0, 0) },   -- peeking left, gun up
		leanright = { 0, 0, 0, Q.v(-0.05, -0.25, 0.55), Q.v(-0.12, -0.2, 0.45), Q.v(-0.28, 0, 0) }, -- peeking right
	}
	-- the wrists' turns (issue #18), the hands held out: 'twist' the left hand turned 90 degrees about the aim's x, 'cant' the gun 30
	local h45, h15 = math.sqrt(0.5), math.sin(math.pi / 12)
	local turned = { twist = { h45, 0, 0, h45, 0, 0, 0, 1 }, cant = { 0, 0, 0, 1, 0, 0, h15, math.cos(math.pi / 12) } }
	if turned[config.fake] ~= nil then
		local r = still.reach
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = r[4], right = r[5], flags = 7, turns = turned[config.fake] }
	end
	-- the fingers (issue #21): { left grip, left trigger, right grip, right trigger }, the left hand free (out to the side) or on the gun
	local fingered = {
		fist = { 1, 1, 1, 0, false },     -- the free left hand a fist, the right finger off the trigger
		open = { 0, 0, 1, 0, false },     -- the free left hand open
		trigger = { 0, 0, 1, 1, true },   -- both on the gun, the trigger pulled
		ready = { 0, 0, 1, 0, true },     -- both on the gun, the finger off the trigger
		-- (the reload by hand, #21: the magazine in the left hand out ahead, the gun in the right; then out and in neither)
		mag = { 1, 0, 1, 0, false, 2048 + 8192 },
		magout = { 0, 0, 1, 0, false, 8192 },
		-- (the gun on the sling, both hands free: the right a fist, or open)
		rightfist = { 0, 0, 1, 1, false, 64 },
		rightopen = { 1, 1, 0, 0, false, 64 },
		flex = nil,                       -- the free left hand opening and closing, the trigger pulled and let go (2 s)
	}
	if config.fake == 'flex' then
		local c = 0.5 + 0.5 * math.sin(2 * math.pi * t / 2)
		local s = still.side
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = s[4], right = s[5], flags = 8 + 3, fingers = { c, c, 1, c } }
	end
	local fg = fingered[config.fake]
	if fg ~= nil then
		local s = (fg[5] or fg[6] ~= nil) and still.reach or still.side
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = s[4], right = s[5], flags = 8 + 3 + (fg[5] and 16 or 0) + (fg[6] or 0),
			fingers = { fg[1], fg[2], fg[3], fg[4] } }
	end
	local s = still[config.fake]
	if s ~= nil then
		return { head = s[6] or Q.v(0, 0, 0), yaw = s[1], pitch = s[2], roll = s[3], left = s[4], right = s[5], flags = 0 }
	end
	-- the weapon in the left hand (flag 128, #54's M67 in the off hand): 'leftitem' the left held out ahead, the right at the side
	if config.fake == 'leftitem' then
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = Q.v(0.15, -0.15, 0.45), right = Q.v(-0.22, -0.55, 0.05), flags = 3 + 128 }
	end
	-- the knife or the M67 drawn at the controller (flags 256, 512; with the turns 4 and the aim 32): 'knifeup' held out, the blade 45 degrees up;
	-- 'knifeside' level, the wrist rolled 90 degrees (the blade's edge up on its side); 'grenade' the M67 in the right held out; 'leftgrenade' in the
	-- left held out, its controller tipped 90 degrees forward (its top ahead), the right at the side
	local h45 = math.sqrt(0.5)
	local items = {
		knifeup = { 3 + 4 + 32 + 256, 0.7854, { 0, 0, 0, 1, 0, 0, 0, 1 } },
		knifeside = { 3 + 4 + 32 + 256, 0, { 0, 0, 0, 1, 0, 0, h45, h45 } },
		grenade = { 3 + 4 + 32 + 512, 0, { 0, 0, 0, 1, 0, 0, 0, 1 } },
		leftgrenade = { 3 + 4 + 32 + 128 + 512, 0, { -h45, 0, 0, h45, 0, 0, 0, 1 } },
	}
	local it = items[config.fake]
	if it ~= nil then
		local left = config.fake == 'leftgrenade' and Q.v(0.15, -0.15, 0.45) or Q.v(0.25, -0.55, 0.05)
		local right = config.fake == 'leftgrenade' and Q.v(-0.22, -0.55, 0.05) or Q.v(-0.1, -0.2, 0.5)
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = left, right = right, flags = it[1], turns = it[3], aim = it[2] }
	end
	-- the gun in neither hand (flag 64): 'sling' the hands at the sides, 'slingreach' held out empty: the gun on the sling either way
	if config.fake == 'sling' or config.fake == 'slingreach' then
		local r = config.fake == 'sling' and still.side or still.reach
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = r[4], right = r[5], flags = 3 + 64 }
	end
	-- the gun's aim (flag 32): 'point' held out pointing 30 degrees up, 'pointdown' 30 down
	local aims = { point = 0.5236, pointdown = -0.5236 }
	if aims[config.fake] ~= nil then
		local r = still.reach
		return { head = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0, left = r[4], right = r[5], flags = 3 + 32, aim = aims[config.fake] }
	end
	-- (sweep: the gun's aim nods 20 degrees up and down too, flag 32)
	local a = 2 * math.pi * t / 3
	return { head = Q.v(0, 0, 0), yaw = 0.7 * math.sin(2 * math.pi * t / 4), pitch = 0.3 * math.sin(2 * math.pi * t / 5), roll = 0,
		left = Q.v(0.25 + 0.12 * math.cos(a), -0.3 + 0.12 * math.sin(a), 0.35), right = Q.v(-0.25 + 0.12 * math.cos(a + math.pi),
			-0.3 + 0.12 * math.sin(a + math.pi), 0.4), flags = 32, aim = 0.35 * math.sin(2 * math.pi * t / 3.5) }
end

local function ownPose(now)
	if config.fake ~= nil then
		return fakePose(now)
	end
	if bridge.pose ~= nil and now - bridge.at < config.stale then
		return bridge.pose
	end
	return nil
end

-- 2. To the server.
Events:Subscribe('Client:PostFrameUpdate', function(deltaTime)
	GunLights.step(config.url) -- (the gun's light and laser from the gun in the hand, #78)
	if S.noteOrder ~= nil then
		S.noteOrder('F')
	end
	if S.checking then
		local st = PlayerManager:GetPlayerByName('VR_Stand')
		if st ~= nil and st.soldier ~= nil then
			pcall(S.probeGetters, st.soldier)
		end
	end
	if S.poseIn ~= nil then
		S.poseIn(deltaTime, 9) -- ('set passes 5+9': posing again here, after every update pass; issue #66)
	end
	local now = SharedUtils:GetTimeMS()
	if config.fake == nil then
		poll(now)
	end
	relay.since = relay.since + deltaTime
	if now >= relay.rateAt then
		-- (how often, looked at twice a second: faster with another VR player close by, never faster than the server steps)
		relay.rateAt = now + 500
		local nearest = nil
		local me = PlayerManager:GetLocalPlayer()
		if me ~= nil and me.soldier ~= nil then
			local at = me.soldier.worldTransform.trans
			for name, _ in pairs(others) do
				local other = PlayerManager:GetPlayerByName(name)
				if other ~= nil and other.id ~= me.id and other.soldier ~= nil then
					local d = other.soldier.worldTransform.trans:Distance(at)
					nearest = nearest ~= nil and math.min(nearest, d) or d
				end
			end
		end
		local ok, tick = pcall(function() return SharedUtils:GetTickrate() end)
		relay.rate = PoseSend.Rate(config.rate, config.closeRate, nearest, ok and tick or nil, relay.rate > (tonumber(config.rate) or 30))
	end
	if not config.send or not PoseSend.Due(relay.since, deltaTime, relay.rate) then
		return
	end
	relay.since = 0
	local p = ownPose(now)
	if p == nil then
		return
	end
	local t = (config.wrists and p.turns) or nil
	local f = (config.fingers and p.fingers) or nil
	local flags = p.flags or 0
	if t == nil and math.floor(flags / 4) % 2 == 1 then
		flags = flags - 4
	end
	if f == nil and math.floor(flags / 8) % 2 == 1 then
		flags = flags - 8
	end
	local aim = (config.aim ~= false and p.aim) or nil
	if aim == nil and math.floor(flags / 32) % 2 == 1 then
		flags = flags - 32
	end
	if aim ~= nil then
		-- (the aim's pitch last, the turns' and fingers' places filled: identity and zeros, their flags saying they're none)
		t, f = t or { 0, 0, 0, 1, 0, 0, 0, 1 }, f or { 0, 0, 0, 0 }
		NetEvents:SendUnreliableOrdered('bfvr:sync:pose', p.head.x, p.head.y, p.head.z, p.yaw, p.pitch, p.roll, p.left.x, p.left.y, p.left.z,
			p.right.x, p.right.y, p.right.z, flags, t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8], f[1], f[2], f[3], f[4], aim)
	elseif f ~= nil then
		t = t or { 0, 0, 0, 1, 0, 0, 0, 1 } -- (the fingers ride after the turns)
		NetEvents:SendUnreliableOrdered('bfvr:sync:pose', p.head.x, p.head.y, p.head.z, p.yaw, p.pitch, p.roll, p.left.x, p.left.y, p.left.z,
			p.right.x, p.right.y, p.right.z, flags, t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8], f[1], f[2], f[3], f[4])
	elseif t ~= nil then
		NetEvents:SendUnreliableOrdered('bfvr:sync:pose', p.head.x, p.head.y, p.head.z, p.yaw, p.pitch, p.roll, p.left.x, p.left.y, p.left.z,
			p.right.x, p.right.y, p.right.z, flags, t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8])
	else
		NetEvents:SendUnreliableOrdered('bfvr:sync:pose', p.head.x, p.head.y, p.head.z, p.yaw, p.pitch, p.roll, p.left.x, p.left.y, p.left.z,
			p.right.x, p.right.y, p.right.z, flags)
	end
	relay.sent = relay.sent + 1
end)

-- A clock in ms finer than GetTimeMS' whole milliseconds (an 8 ms frame read to the ms moves a pose 12% unevenly): os.clock where the
-- sandbox has it (wall time on Windows), else GetTimeMS.
local function preciseMS()
	if os ~= nil and os.clock ~= nil then
		return os.clock() * 1000
	end
	return SharedUtils:GetTimeMS()
end

NetEvents:Subscribe('bfvr:sync:from', function(name, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags, a1, a2, a3, a4, b1, b2, b3, b4,
	f1, f2, f3, f4, aim)
	local pose = { head = Q.v(hx, hy, hz), yaw = yaw, pitch = pitch, roll = roll, left = Q.v(lx, ly, lz), right = Q.v(rx, ry, rz), flags = flags }
	-- (the turns and the fingers by their flags when the aim follows: their places are filled then whether there are any or not)
	local hasAim = aim ~= nil and math.floor((flags or 0) / 32) % 2 == 1
	if b4 ~= nil and (not hasAim or math.floor((flags or 0) / 4) % 2 == 1) then
		pose.turns = { a1, a2, a3, a4, b1, b2, b3, b4 }
	end
	if f4 ~= nil and (not hasAim or math.floor((flags or 0) / 8) % 2 == 1) then
		pose.fingers = { f1, f2, f3, f4 }
	end
	if hasAim then
		pose.aim = aim
	end
	local entry = others[name]
	if entry == nil then
		entry = { target = pose, shown = pose, at = SharedUtils:GetTimeMS(), snaps = {}, gap = 33, jit = 5 }
		others[name] = entry
	else
		entry.target, entry.at = pose, SharedUtils:GetTimeMS()
	end
	local now = preciseMS()
	-- Snapshot interpolation (config.interp): each pose kept with a time on a steadied clock. The arrivals' own times carry the network's
	-- and the frames' jitter (a pose a frame late, the next on time: a stop and a jump); the steadied time follows the arrivals' mean
	-- spacing and is pulled a tenth of the way to each real arrival, so a late or early pose moves the clock a little, not the motion.
	local snaps = entry.snaps
	local last = snaps[#snaps]
	local t = now
	if last ~= nil then
		local gap = now - (entry.lastArrival or now)
		if gap > 0 and gap < 500 then
			entry.jit = entry.jit + (math.abs(gap - entry.gap) - entry.jit) * 0.1
			entry.gap = entry.gap + (gap - entry.gap) * 0.1
		end
		local expected = last.t + entry.gap
		t = expected + (now - expected) * 0.1
		if t < last.t + 1 or math.abs(now - t) > 250 then
			t = math.max(last.t + 1, now - (math.abs(now - t) > 250 and 0 or 250))
		end
	end
	entry.lastArrival = now
	table.insert(snaps, { t = t, pose = pose })
	if #snaps > 20 then
		table.remove(snaps, 1)
	end
	relay.received = relay.received + 1
end)

local function lerp(a, b, k)
	return a + (b - a) * k
end

local function lerpV(a, b, k)
	return Q.v(lerp(a.x, b.x, k), lerp(a.y, b.y, k), lerp(a.z, b.z, k))
end

-- An angle's blend by the shorter way round (a yaw from 3.1 to -3.1 turns 0.08 rad, not 6.2).
local function lerpAngle(a, b, k)
	local d = (b - a) % (2 * math.pi)
	if d > math.pi then
		d = d - 2 * math.pi
	end
	return a + d * k
end

-- The delay a received pose is shown at (ms): the arrivals' mean spacing plus three times their jitter, so the pose after the one being
-- shown has nearly always arrived; 'set interp <ms>' fixes it, 'set interp off' goes back to easing toward the newest pose. The delay
-- drifts toward that aim by at most 2% of each frame's time: set afresh each frame, it wobbled with the estimates and the shown hand's speed
-- changed 13-17% frame to frame against 3% at a fixed delay (bench, 2026-12-14); drifting, the motion is 2% faster or slower at most.
local function interpDelay(entry, frameMS)
	local fixed = tonumber(config.interp)
	if fixed ~= nil then
		return fixed
	end
	local aim = math.max(40, math.min(250, entry.gap + 3 * entry.jit + 8))
	if entry.delay == nil then
		entry.delay = aim
	elseif frameMS ~= nil then
		local step = 0.02 * frameMS
		entry.delay = entry.delay + math.max(-step, math.min(step, aim - entry.delay))
	end
	return entry.delay
end

-- The pose at time rt between the two kept poses about it, into entry.mix (made once): positions and angles straight between them, the
-- wrists' turns and the fingers blended as the easing does; before the oldest the oldest, past the newest the newest (no guessing ahead).
local function poseAt(entry, rt)
	local snaps = entry.snaps
	local a, b = snaps[1], snaps[#snaps]
	if a == nil then
		return entry.target, 0
	end
	local k = 0
	if rt >= b.t then
		a, k = b, 0
	elseif rt > a.t then
		for i = #snaps - 1, 1, -1 do
			if snaps[i].t <= rt then
				a, b = snaps[i], snaps[i + 1]
				k = (rt - a.t) / math.max(1, b.t - a.t)
				break
			end
		end
	end
	local pa, pb = a.pose, (k > 0 and b.pose or a.pose)
	local m = entry.mix
	if m == nil then
		m = { head = Q.v(0, 0, 0), left = Q.v(0, 0, 0), right = Q.v(0, 0, 0) }
		entry.mix = m
	end
	m.yaw, m.pitch, m.roll = lerpAngle(pa.yaw, pb.yaw, k), lerpAngle(pa.pitch, pb.pitch, k), lerpAngle(pa.roll, pb.roll, k)
	for _, part in ipairs({ 'head', 'left', 'right' }) do
		local x, y = pa[part], pb[part]
		m[part].x, m[part].y, m[part].z = lerp(x.x, y.x, k), lerp(x.y, y.y, k), lerp(x.z, y.z, k)
	end
	m.flags = pb.flags
	if pa.aim ~= nil and pb.aim ~= nil then
		m.aim = lerp(pa.aim, pb.aim, k)
	else
		m.aim = pb.aim
	end
	if pa.fingers ~= nil and pb.fingers ~= nil then
		m.fingers = m.fingers or { 0, 0, 0, 0 }
		for i = 1, 4 do
			m.fingers[i] = lerp(pa.fingers[i], pb.fingers[i], k)
		end
	else
		m.fingers = pb.fingers
	end
	if pa.turns ~= nil and pb.turns ~= nil then
		m.turns = m.turns or { 0, 0, 0, 1, 0, 0, 0, 1 }
		for base = 0, 4, 4 do
			local dot = 0
			for i = 1, 4 do
				dot = dot + pa.turns[base + i] * pb.turns[base + i]
			end
			local sign, len = dot < 0 and -1 or 1, 0
			for i = 1, 4 do
				m.turns[base + i] = lerp(pa.turns[base + i], sign * pb.turns[base + i], k)
				len = len + m.turns[base + i] * m.turns[base + i]
			end
			len = math.sqrt(len)
			for i = 1, 4 do
				m.turns[base + i] = len > 1e-6 and m.turns[base + i] / len or (i == 4 and 1 or 0)
			end
		end
	else
		m.turns = pb.turns
	end
	return m, b.t - rt
end

-- How evenly a shown hand moves (the report's 'motion:' line, per player): its speed each frame, and how much that speed changes from one
-- frame to the next against the mean speed. Easing toward a pose that steps 30 times a second makes the speed a saw (high change);
-- moving straight between poses keeps it even. 'ahead': how much later than the shown time the pose being moved toward is (ms, mean).
local motion = {}
local function noteMotion(name, s, ahead, entry)
	local m = motion[name]
	if m == nil then
		m = { n = 0, speed = 0, change = 0, ahead = 0, held = 0 }
		motion[name] = m
	end
	m.gap, m.jit, m.delay = entry.gap, entry.jit, interpDelay(entry)
	local p = s.right
	local t = preciseMS()
	local dt = m.t ~= nil and (t - m.t) / 1000 or 0
	m.t = t
	if m.x ~= nil and dt > 0 then
		local v = math.sqrt((p.x - m.x) ^ 2 + (p.y - m.y) ^ 2 + (p.z - m.z) ^ 2) / dt
		if m.v ~= nil then
			m.n, m.speed, m.change = m.n + 1, m.speed + v, m.change + math.abs(v - m.v)
			m.ahead = m.ahead + ahead
			if ahead <= 0 then
				m.held = m.held + 1
			end
		end
		m.v = v
	end
	m.x, m.y, m.z = p.x, p.y, p.z
end
local function motionSummary()
	local words = {}
	for name, m in pairs(motion) do
		if m.n > 0 then
			table.insert(words, string.format('%s %d frames: speed %.2f m/s, frame-to-frame change %.0f%% of it; the next pose %.0f ms ahead, %d frames held (none to go to); poses every %.1f ms, jitter %.1f ms, shown %.0f ms late',
				name, m.n, m.speed / m.n, 100 * m.change / math.max(1e-6, m.speed), m.ahead / m.n, m.held, m.gap or 0, m.jit or 0, m.delay or 0)
				.. string.format('; its yaw moved %.2f degrees a frame (max %.2f), its place %.1f mm (max %.1f)', math.deg((m.yawSum or 0) / math.max(1, m.frames2 or 0)),
					math.deg(m.yawMax or 0), 1000 * (m.posSum or 0) / math.max(1, m.frames2 or 0), 1000 * (m.posMax or 0)))
		end
		motion[name] = nil
	end
	return table.concat(words, '; ')
end

-- 3. On every other VR player's soldier, each frame (in the update pass where SetLocalTransform shows: 5).
local frameTime = 1 / 60
local frames = { count = 0, time = 0, fps = 0 }
local engineFrame, posedFrame = 0, -1
local simFrame = false -- (pass 1 ran this frame: a simulation frame, issue #66)
Events:Subscribe('Engine:Update', function(deltaTime)
	if S.noteOrder ~= nil then
		S.noteOrder('E')
	end
	frameTime = deltaTime
	frames.count, frames.time = frames.count + 1, frames.time + deltaTime
	engineFrame = engineFrame + 1
	simFrame = false
	-- (#106: the guns this soldier carries, their switch to the primary on empty off here too, every 2 s or so: each gun once.)
	if engineFrame % 120 == 0 then
		local me = PlayerManager:GetLocalPlayer()
		if me ~= nil and me.soldier ~= nil and me.soldier.weaponsComponent ~= nil then
			EmptySwitch.Sweep(me.soldier.weaponsComponent.weapons)
		end
	end
end)

-- The update passes the poses are put on in (config.passes, 'set passes 5,1'): the first of them in a frame smooths and poses, the later
-- ones put the same pose on again, in case the animation put its own back in between (issue #66: on the bench it did every third frame).
local applyIn, applyInFrom = {}, nil
local function passWanted(pass)
	if pass == 1 then
		simFrame = true
	end
	-- 'set passes sim': pose only on simulation frames, in pass 2, just after the animation put its own pose on (passes 4, 0, 1 run
	-- only on those frames, before it); the engine's own blending between simulation poses draws the frames between
	if config.passes == 'sim' then
		return pass == 2 and simFrame
	end
	if applyInFrom ~= config.passes then
		applyIn, applyInFrom = {}, config.passes
		for word in string.gmatch(tostring(config.passes), '%d+') do
			applyIn[tonumber(word)] = true
		end
	end
	return applyIn[pass] == true
end

-- The pass probe (with 'set check on'): in each pass, whether VR_Stand's right hand still holds what we wrote (issue #66).
local probe = {}
-- The order of a frame's events (issue #66): each update pass with o (the hand is still what we wrote) or x (the animation's again), our
-- pose written (W), Engine:Update (E) and Client:PostFrameUpdate (F), one string per frame from E to E, counted ('set check on').
local order = { now = '', counts = {} }
local function noteOrder(mark)
	if not S.checking then
		return
	end
	if mark == 'E' then
		if order.now ~= '' then
			order.counts[order.now] = (order.counts[order.now] or 0) + 1
		end
		order.now = ''
	end
	if #order.now < 60 then
		order.now = order.now .. mark
	end
end
S.noteOrder = noteOrder
local function orderSummary()
	local list = {}
	for k, n in pairs(order.counts) do
		table.insert(list, { k, n })
	end
	table.sort(list, function(a, b) return a[2] > b[2] end)
	local words = {}
	for i = 1, math.min(6, #list) do
		table.insert(words, list[i][1] .. ' x' .. list[i][2])
	end
	order.counts = {}
	return table.concat(words, ', ')
end

local function probePass(pass)
	local player = PlayerManager:GetPlayerByName('VR_Stand')
	local soldier = player ~= nil and player.soldier or nil
	if soldier == nil then
		return
	end
	local ours = S.handIsOurs(soldier)
	noteOrder(tostring(pass) .. (ours == nil and '?' or (ours and 'o' or 'x')))
	if ours == nil then
		return
	end
	local p = probe[pass]
	if p == nil then
		p = { calls = 0, ours = 0 }
		probe[pass] = p
	end
	p.calls = p.calls + 1
	if ours then
		p.ours = p.ours + 1
	end
end
local function probeSummary()
	local words = {}
	for pass = 0, 15 do
		local p = probe[pass]
		if p ~= nil then
			table.insert(words, string.format('%d:%d/%d', pass, p.ours, p.calls))
		end
	end
	probe = {}
	return #words > 0 and table.concat(words, ' ') or '-'
end

local headOnly = { head = true, lean = false, left = false, right = false }
-- While the hands wait for the gun to sit still in them (S.mayPose): the head and the lean go on.
local handsWait = { head = true, lean = true, left = false, right = false, fingers = false }
-- What another soldier holds, as a word that changes with it; nil when it can't be read.
local function gunWord(soldier)
	local ok, word = pcall(function()
		local c = soldier.weaponsComponent
		local w = c ~= nil and c.currentWeapon or nil
		return w ~= nil and (tostring(c.currentWeaponSlot) .. w.name) or nil
	end)
	return ok and word or nil
end
-- In a seat (issue #24): the head alone, the hands left to the seat's animation (the wheel, the gun), its turn held tighter (a neck in a
-- seat belt, the shoulders held by the seat): yaw, pitch, roll limits in radians.
local seated = { head = true, lean = false, left = false, right = false, fingers = false, seat = true }
local kSeatYaw, kSeatPitch, kSeatRoll = 1.2, 1.4, 0.4
local seatPose = { head = Q.v(0, 0, 0), left = Q.v(0, 0, 0), right = Q.v(0, 0, 0) }

-- The customize screen's preview soldier (issue #2): a soldier entity no player owns, on the screen's own stage far below the
-- world origin: (-10, -277.5, -6.3) on MP_Subway and (-10, -280.8, -6.3) on MP_001 (2026-12-01, issue #3). Recognised by being
-- more than 100 m down and within 30 m of that spot across, so no soldier on a level's low ground is taken for it. nil when the
-- screen isn't up.
local function findPreview()
	local owned = {}
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if player.soldier ~= nil then
			owned[player.soldier.instanceId] = true
		end
	end
	local iterator = EntityManager:GetIterator('ClientSoldierEntity')
	local entity = iterator:Next()
	while entity ~= nil do
		if not owned[entity.instanceId] then
			local soldier = SoldierEntity(entity)
			local t = soldier ~= nil and soldier.worldTransform.trans or nil
			if t ~= nil and t.y < -100 and (t.x + 10) ^ 2 + (t.z + 6.3) ^ 2 < 30 ^ 2 then
				return soldier
			end
		end
		entity = iterator:Next()
	end
	return nil
end

-- The preview faces the player, so it moves as a mirror image does: your right hand is its left, your turn to the left its turn
-- to its right. Its facing is its transform's (it has no synced aim).
local previewParts = { head = true, left = true, right = true, lean = true }
local mirrorPose = { head = Q.v(0, 0, 0), left = Q.v(0, 0, 0), right = Q.v(0, 0, 0), yaw = 0, pitch = 0, roll = 0 }
local function mirrored(p)
	local m = mirrorPose
	m.head.x, m.head.y, m.head.z = -p.head.x, p.head.y, p.head.z
	m.left.x, m.left.y, m.left.z = -p.right.x, p.right.y, p.right.z
	m.right.x, m.right.y, m.right.z = -p.left.x, p.left.y, p.left.z
	m.yaw, m.pitch, m.roll = -p.yaw, p.pitch, -p.roll
	return m
end
local partNames = { 'head', 'left', 'right' }

-- Seconds, as finely as this Lua has them (os.clock if VU gives it, else the engine's milliseconds).
local clock = (os ~= nil and os.clock ~= nil) and os.clock or function()
	return SharedUtils:GetTimeMS() / 1000
end

local function poseIn(deltaTime, pass)
	if S.checking and pass ~= 9 then
		pcall(probePass, pass)
	end
	if config.mark ~= false and config.mark ~= 'off' then
		-- (research, issue #66: 'set mark <bone>' writes a marker translation into that bone of VR_Stand in every pass, for the VR mod's
		-- 'posescan 12.3456 -7.6543 3.1416' to find where the game keeps the pose)
		pcall(function()
			local st = PlayerManager:GetPlayerByName('VR_Stand')
			if st ~= nil and st.soldier ~= nil and st.soldier.ragdollComponent ~= nil then
				st.soldier.ragdollComponent:SetLocalTransform(tonumber(config.mark), QuatTransform(Quat(0, 0, 0, 1), Vec4(12.3456, -7.6543, 3.1416, 1)))
			end
		end)
	end
	if not config.apply or not passWanted(pass) then
		return
	end
	local first = posedFrame ~= engineFrame
	posedFrame = engineFrame
	local started = clock()
	local ok, problem = pcall(function()
		-- (every posing pass reads the skeleton afresh: in pass 2 of a simulation frame the animation has put its own arm back since pass 5,
		-- and the lean turns the read bones in place, so a pass reusing pass 5's would lean twice; issue #66)
		S.newFrame()
		S.tag = tonumber(config.tag) or 1.0001
		local me = PlayerManager:GetLocalPlayer()
		local now = SharedUtils:GetTimeMS()
		local k = first and math.min(1, frameTime * 15) or 0 -- (a later pass in the same frame: the same pose again, no further step)
		-- (what was shown, for the report: put together only every 30th frame)
		local words = first and applied.frames % 30 == 0 and {} or nil
		local eye = ClientUtils:GetCameraTransform().trans
		-- Detail by distance: everything within config.full metres, beyond it the head's turn alone (hands a few pixels wide there).
		headOnly.head = config.head
		seated.head = config.head
		local function partsAt(d)
			return (config.full > 0 and d > config.full) and headOnly or config
		end
		for name, entry in pairs(others) do
			if now - entry.at > config.stale then
				others[name] = nil
			else
				local player = PlayerManager:GetPlayerByName(name)
				local soldier = player ~= nil and player.soldier or nil
				-- Only a living soldier within 80 m (farther, a pose can't be seen and costs every frame); a ragdoll keeps the game's own
				-- pose; in a seat the head alone ('set seats off': the seat's own pose, as before issue #24).
				local d = soldier ~= nil and soldier.worldTransform.trans:Distance(eye) or math.huge
				local inSeat = player ~= nil and player.inVehicle
				local usable = soldier ~= nil and soldier.isAlive and (not inSeat or config.seats) and d < 80
				-- (getting in or out: left alone till the animation of the new place has replaced our bones, or the head turns about the one kept from
				-- the old: a 57 degree look showed as 97 at the gun, 2026-12-25. The VR mod puts ours back for 250 ms (remotepose.cpp); issue #24)
				if soldier ~= nil and entry.inSeat ~= inSeat then
					entry.seatAt = entry.inSeat ~= nil and now or nil
					entry.inSeat = inSeat
				end
				if entry.seatAt ~= nil and soldier ~= nil then
					if now - entry.seatAt > 400 and S.headIsAnimated(soldier) then
						entry.seatAt = nil
					else
						usable = false
					end
				end
				if usable and (me == nil or player.id ~= me.id or name == 'VR_Stand') then
					local s, t = entry.shown, entry.target
					local stepK, ahead = k, 0
					if config.interp ~= 'off' and config.interp ~= false and entry.snaps ~= nil and first then
						t, ahead = poseAt(entry, preciseMS() - interpDelay(entry, frameTime * 1000))
						stepK = 1
					end
					if s == t or s == entry.target then
						s = { head = Q.v(t.head.x, t.head.y, t.head.z), left = Q.v(t.left.x, t.left.y, t.left.z), right = Q.v(t.right.x, t.right.y, t.right.z),
							yaw = t.yaw, pitch = t.pitch, roll = t.roll }
						entry.shown = s
					end
					-- smoothed in place toward the newest pose (nothing made per frame)
					s.yaw, s.pitch, s.roll = lerpAngle(s.yaw, t.yaw, stepK), lerpAngle(s.pitch, t.pitch, stepK), lerpAngle(s.roll, t.roll, stepK)
					for _, part in ipairs(partNames) do
						local a, b = s[part], t[part]
						a.x, a.y, a.z = lerp(a.x, b.x, stepK), lerp(a.y, b.y, stepK), lerp(a.z, b.z, stepK)
					end
					-- the fingers (issue #21): each pull eased toward the newest, as the hands are; the flags (the left on the gun) as sent
					s.flags = t.flags
					-- the gun's aim: eased as the rest
					if t.aim == nil then
						s.aim = nil
					else
						s.aim = s.aim and lerp(s.aim, t.aim, stepK) or t.aim
					end
					if t.fingers == nil then
						s.fingers = nil
					else
						s.fingers = s.fingers or { t.fingers[1], t.fingers[2], t.fingers[3], t.fingers[4] }
						for i = 1, 4 do
							s.fingers[i] = lerp(s.fingers[i], t.fingers[i], stepK)
						end
					end
					-- the wrists' turns (issue #18): each pair blended toward the newest in one hemisphere and made unit again
					if t.turns == nil then
						s.turns = nil
					else
						s.turns = s.turns or { t.turns[1], t.turns[2], t.turns[3], t.turns[4], t.turns[5], t.turns[6], t.turns[7], t.turns[8] }
						for base = 0, 4, 4 do
							local dot = 0
							for i = 1, 4 do
								dot = dot + s.turns[base + i] * t.turns[base + i]
							end
							local sign, len = dot < 0 and -1 or 1, 0
							for i = 1, 4 do
								s.turns[base + i] = lerp(s.turns[base + i], sign * t.turns[base + i], stepK)
								len = len + s.turns[base + i] * s.turns[base + i]
							end
							len = math.sqrt(len)
							for i = 1, 4 do
								s.turns[base + i] = len > 1e-6 and s.turns[base + i] / len or (i == 4 and 1 or 0)
							end
						end
					end
					if first and config.motion == true then
						noteMotion(name, s, ahead, entry)
					end
					local posedNow = true
					local what
					if inSeat then
						local c = seatPose
						c.yaw = math.max(-kSeatYaw, math.min(kSeatYaw, s.yaw))
						c.pitch = math.max(-kSeatPitch, math.min(kSeatPitch, s.pitch))
						c.roll = math.max(-kSeatRoll, math.min(kSeatRoll, s.roll))
						what = 'seat:' .. S.apply(soldier, c, seated)
					else
						local p = partsAt(d)
						entry.wait = entry.wait or {}
						local f = s.flags or 0
						local item = math.floor(f / 256) % 2 == 1 or math.floor(f / 512) % 2 == 1
						if first then
							entry.may = S.mayPose(soldier, entry.wait, gunWord(soldier), item, now)
						end
						if not entry.may and p ~= headOnly and config.settle ~= false then
							handsWait.head, handsWait.lean, handsWait.torso, handsWait.calm = config.head, config.lean, config.torso, config.calm
							p = handsWait
						end
						what = (p == handsWait and 'hands wait+' or '') .. S.apply(soldier, s, p)
						if name == 'VR_Stand' then
							noteOrder('W')
						end
					end
					if posedNow and first and config.motion == true then
						S.noteDrawn(soldier)
						S.noteArms(soldier)
						-- (the soldier's synced yaw and place, frame to frame: the body frame the pose is put in)
						local mm = motion[name]
						if mm ~= nil then
							local fw, at = soldier.worldTransform.forward, soldier.worldTransform.trans
							local yw = math.atan(-fw.x, fw.z)
							if mm.yw ~= nil then
								local dy = math.abs(lerpAngle(mm.yw, yw, 1) - mm.yw)
								mm.yawSum, mm.yawMax = (mm.yawSum or 0) + dy, math.max(mm.yawMax or 0, dy)
								local dp = math.sqrt((at.x - mm.ax) ^ 2 + (at.z - mm.az) ^ 2)
								mm.posSum, mm.posMax, mm.frames2 = (mm.posSum or 0) + dp, math.max(mm.posMax or 0, dp), (mm.frames2 or 0) + 1
							end
							mm.yw, mm.ax, mm.az = yw, at.x, at.z
						end
					end
					if words ~= nil then
						table.insert(words, name .. ':' .. what)
					end
				end
			end
		end
		-- Stress test ('set stress on'): this client's own (fake) pose on every other soldier too, as if all were VR players.
		if config.stress == true then
			local p = ownPose(now)
			local posed = 0
			if p ~= nil then
				for _, player in pairs(PlayerManager:GetPlayers()) do
					local soldier = player.soldier
					if soldier ~= nil and soldier.isAlive and not player.inVehicle and (me == nil or player.id ~= me.id) and others[player.name] == nil then
						local d = soldier.worldTransform.trans:Distance(eye)
						if d < 80 then
							S.apply(soldier, p, partsAt(d))
							posed = posed + 1
						end
					end
				end
			end
			if words ~= nil then
				table.insert(words, 'stress:' .. posed)
			end
		end
		-- The customize screen's soldier mirrors this player (issue #2): only while there is no soldier of our own (the deploy screen).
		if config.preview and (me == nil or me.soldier == nil) then
			local p = ownPose(now)
			local soldier = p ~= nil and findPreview() or nil
			if soldier ~= nil then
				local what = S.apply(soldier, mirrored(p), previewParts)
				if words ~= nil then
					table.insert(words, 'preview:' .. what)
				end
			end
		end
		if first then
			applied.frames = applied.frames + 1
		end
		if words ~= nil then
			applied.last = #words > 0 and table.concat(words, ',') or '-'
		end
	end)
	if not ok and applied.error == nil then
		applied.error = tostring(problem)
	end
	applied.cost = (applied.cost or 0) + (clock() - started)
	applied.costFrames = (applied.costFrames or 0) + 1
end
S.poseIn = poseIn
Events:Subscribe('UpdateManager:Update', poseIn)

-- The round's state from the server, passed on to the VR mod on its pose port (issue #7: its end on the flat screen).
local round = { state = 'start', told = 0, answered = 0 }

local function tellRound(state)
	round.state = state
	round.told = round.told + 1
	local url = string.gsub(config.url, '/pose$', '/round/' .. state)
	Net:GetHTTPAsync(url, function(response)
		if response ~= nil and response.status == 200 then
			round.answered = round.answered + 1
		end
	end)
end

NetEvents:Subscribe('bfvr:sync:round', function(state)
	if state == 'over' or state == 'start' then
		tellRound(state)
	end
end)

Events:Subscribe('Level:Loaded', function()
	tellRound('start')
end)

-- Hits taken (the VR mod's hit pulse in both hands, BF4-VR's design): this player's own soldier's health watched each frame; a drop of a
-- point or more is a hit, its size told to the VR mod (GET /hit/<damage>). Regeneration, a new soldier and a death's fall to 0 aren't hits.
local hits = { last = nil, soldierId = nil, told = 0, lastDamage = 0 }

Events:Subscribe('Engine:Update', function(deltaTime)
	local me = PlayerManager:GetLocalPlayer()
	local soldier = me ~= nil and me.soldier or nil
	if soldier == nil or not soldier.isAlive then
		hits.last, hits.soldierId = nil, nil
		return
	end
	local health = soldier.health
	if hits.soldierId ~= soldier.instanceId then
		hits.last, hits.soldierId = health, soldier.instanceId
		return
	end
	local damage = (hits.last or health) - health
	hits.last = health
	if damage >= 1 and health > 0 then
		hits.told, hits.lastDamage = hits.told + 1, math.floor(damage + 0.5)
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/hit/' .. hits.lastDamage)), function(response) end)
	end
end)

-- The server's answer to a magazine by hand (issue #10). 'tap': it couldn't set the rounds (its reload by hand off, or the gun's
-- magazine unknown): the VR mod taps the game's own reload. 'set': the rounds it set (the report's; the gun's counts reach this client
-- by themselves, and a client can't write them: "cannot write to a readonly property", 2026-12-01).
local function ownWeapon()
	local me = PlayerManager:GetLocalPlayer()
	if me == nil or me.soldier == nil or me.soldier.weaponsComponent == nil then
		return nil
	end
	return me.soldier.weaponsComponent.currentWeapon
end

NetEvents:Subscribe('bfvr:sync:ammo:tap', function(why)
	magazines.taps = magazines.taps + 1
	magazines.last = 'tap (' .. tostring(why) .. ')'
	Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/ammo/tap')), function(response) end)
end)

NetEvents:Subscribe('bfvr:sync:ammo:set', function(kind, primary, secondary)
	magazines.set = magazines.set + 1
	magazines.last = string.format('%s %d/%d', kind, primary, secondary)
end)

-- The gun in hand's counts for the VR mod (it can't read the server's soldier on a server): rounds loaded as this client has them each
-- frame (its own count, the trigger's), the spare ones and the magazine's size as the server says (its pouch: bfvr:sync:spare), told
-- on 127.0.0.1 when any changes (GET /ammo/state/<loaded>/<spare>/<capacity>/<grenades>/<1 with a Straight Pull Bolt, #76>, or /ammo/state/none with no gun). The belly gives
-- a magazine only while there are rounds for one; an emptied gun's bolt stays back. The grenades (the magazine glance's card, 2026-12-05):
-- the hand grenade's slot found by its name (every kit's M67 is slot 6, docs/research/mp-loadouts.md, the slot lines on #30 and #44),
-- its rounds loaded and spare together; -1 with no grenade slot.
local counts = { spare = -1, capacity = -1, straight = false, said = nil, told = 0 }

local function ownGrenades()
	local me = PlayerManager:GetLocalPlayer()
	if me == nil or me.soldier == nil or me.soldier.weaponsComponent == nil then
		return -1
	end
	local component = me.soldier.weaponsComponent
	for slot = 1, 10 do
		local weapon = component.weapons[slot]
		if weapon ~= nil and weapon.name ~= nil and (string.find(weapon.name, 'M67', 1, true) or string.find(string.lower(weapon.name), 'grenade', 1, true)) then
			return math.max(0, weapon.primaryAmmo) + math.max(0, weapon.secondaryAmmo)
		end
	end
	return -1
end

NetEvents:Subscribe('bfvr:sync:spare', function(spare, capacity, straight)
	counts.spare, counts.capacity, counts.straight = spare, capacity, straight == true
end)

NetEvents:Subscribe('bfvr:sync:life', function(revived, first, second)
	Lives.Told(revived, first, second)
end)

Events:Subscribe('Engine:Update', function(deltaTime)
	local okLives, errorLives = pcall(Lives.Update, deltaTime)
	if not okLives and Lives.last ~= 'failed' then
		Lives.last = 'failed'
		print('lives: ' .. tostring(errorLives))
	end
	Launcher.Tell(config.url)
	-- (only on a change: a client without the VR mod sends 'none' once, and the server tells spare rounds to VR players alone)
	local ok, weapon = pcall(ownWeapon)
	local text
	if ok and weapon ~= nil and counts.capacity > 0 and not Lives.Waiting() then
		local spare = counts.spare >= 0 and counts.spare or weapon.secondaryAmmo
		local okGrenades, grenades = pcall(ownGrenades)
		text = string.format('%d/%d/%d/%d/%d', weapon.primaryAmmo, spare, counts.capacity, okGrenades and grenades or -1, counts.straight and 1 or 0)
	else
		text = 'none'
	end
	if text ~= counts.said then
		counts.said, counts.told = text, counts.told + 1
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/ammo/state/' .. text)), function(response) end)
	end
end)

-- The round's objectives for the VR mod's scout's look (objectives.lua): every 2 s, told on a change.
Events:Subscribe('Engine:Update', function(deltaTime)
	pcall(HudElements.Update, deltaTime, config.url) -- (which of the HUD's parts the player has by a gesture instead)
	local okMarks, errorMarks = pcall(WorldMarks.Update, deltaTime, config.url) -- (people, hits, points, the prompt)
	if not okMarks then
		WorldMarks.error = tostring(errorMarks)
	end
	pcall(Objectives.Update, deltaTime, config.url)
	pcall(Objectives.Mates, deltaTime, config.url) -- (the wrist minimap's teammates: every 0.5 s, on a change)
end)
Events:Subscribe('Level:Destroy', function()
	Objectives.Forget()
	WorldMarks.Forget()
end)

-- The server mod's version for the VR mod (docs/MULTIPLAYER.md: the same build on every side): told every 30 s, the DLL logs a change.
local MOD_VERSION = '0.2.47' -- in step with mod.json and the server part's (gunslotstest s10)
local versionDue = 0

-- The server's recoil multiplier (bfvr.sync recoil, the host's launcher): told to the VR mod with the version, and at once when it changes.
local gunMods = nil -- (gunmods.lua's for the gun in hand, #78; told again every 30 s: the VR mod drops one not heard for 75)
local function tellGunMods()
	if gunMods ~= nil then
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', gunMods)), function(response) end)
	end
end
local serverRecoil = nil
local serverFeel = nil -- { how much of the drawn kick moves the shots, how much of the suppression's blur is drawn } (0.2.43)
local function tellRecoil()
	if serverFeel ~= nil then
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', string.format('/feel/%.2f/%.2f', serverFeel[1], serverFeel[2]))), function(response) end)
	end
	if serverRecoil ~= nil then
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/recoil/' .. string.format('%.2f', serverRecoil))), function(response) end)
	end
end
-- (#130) the server's word on the game's own reload of an empty gun: this client's guns follow it, so its prediction agrees with the server
-- (#130) a player without the VR mod (no bridge answering) keeps the game's reload of a dry gun: pressed for them
Events:Subscribe('Client:UpdateInput', function(deltaTime)
	local now = SharedUtils:GetTimeMS()
	local me = PlayerManager:GetLocalPlayer()
	if bridge.answeredAt > 0 and now - bridge.answeredAt < 5000 then
		return -- (the VR mod answered lately, a pose or its 503 "no pose": a VR player, whose reloads are their own)
	end
	AutoReload.Pulse(me, now)
end)

NetEvents:Subscribe('bfvr:sync:autoreload', function(off)
	if off ~= AutoReload.off then
		local n = AutoReload.Set(off == true)
		print('autoreload: ' .. (off and 'off' or 'on') .. ', ' .. n .. ' guns written')
	end
end)
-- The server's suppression rule (bfvr.sync suppression, #126): what suppression adds to this client's guns, scaled, on a VR player's client only
-- (its bridge answering with a pose in the last 5 s). Looked at twice a second; what it wrote told back to the server (bfvr.sync suppression's answer).
local suppressionCheckAt = 0
local suppressionTold = nil
local gunFeelTold = nil
local function suppressionStep(force)
	local now = SharedUtils:GetTimeMS()
	if not force and now < suppressionCheckAt then
		return
	end
	suppressionCheckAt = now + 500
	local isVr = bridge.at > 0 and now - bridge.at < 5000
	Suppression.Step(isVr)
	-- (the game's own recoil and hip spread, #167: the same rule, the same players)
	GunFeel.Step(isVr)
	Glare.Step(config.url, now)
	local feel = GunFeel.Report()
	if force or feel ~= gunFeelTold then
		gunFeelTold = feel
		NetEvents:Send('bfvr:sync:gunfeelReport', feel)
	end
	local report = Suppression.Report()
	if force or report ~= suppressionTold then
		suppressionTold = report
		NetEvents:Send('bfvr:sync:suppressionReport', report)
	end
end
NetEvents:Subscribe('bfvr:sync:suppression', function(value)
	local v = tonumber(value)
	if v ~= nil and v >= 0 and v <= 1 then
		Suppression.wanted = v
		suppressionStep(true)
	end
end)
NetEvents:Subscribe('bfvr:sync:feel', function(aim, blur)
	aim, blur = tonumber(aim), tonumber(blur)
	if aim ~= nil and blur ~= nil and aim >= 0 and aim <= 1 and blur >= 0 and blur <= 1 then
		serverFeel = { aim, blur }
		tellRecoil()
	end
end)
NetEvents:Subscribe('bfvr:sync:gunfeel', function(kick, spread)
	kick, spread = tonumber(kick), tonumber(spread)
	if kick ~= nil and spread ~= nil and kick >= 0 and kick <= 1 and spread >= 0 and spread <= 1 then
		GunFeel.wanted.kick, GunFeel.wanted.spread = kick, spread
		suppressionStep(true)
	end
end)
Events:Subscribe('Engine:Update', function(deltaTime)
	suppressionStep(false)
end)
-- (the live sway of this player's own gun, as the server does it to its copy)
Events:Subscribe('UpdateManager:Update', function(deltaTime, pass)
	local me = PlayerManager:GetLocalPlayer()
	if me ~= nil and me.soldier ~= nil and me.attachedControllable == nil and bridge.at > 0 and SharedUtils:GetTimeMS() - bridge.at < 5000 then
		-- (its recoil and hip spread are taken out of the client's own data, gunfeel.lua: only suppression's scatter here)
		GunSway.StepOne(me, 1, 1, Suppression.wanted)
	end
end)
NetEvents:Subscribe('bfvr:sync:swaytest', function(disp, level, mark)
	GunSway.test.disp, GunSway.test.level = tonumber(disp), tonumber(level)
	local me = PlayerManager:GetLocalPlayer()
	if me ~= nil and me.soldier ~= nil then
		GunSway.Mark(me, tonumber(mark))
	end
end)
NetEvents:Subscribe('bfvr:sync:swayask', function()
	local me = PlayerManager:GetLocalPlayer()
	local marks = me ~= nil and me.soldier ~= nil and GunSway.Mark(me, GunSway.mark) or 'no soldier'
	NetEvents:Send('bfvr:sync:gunfeelReport', marks .. '; client\'s ' .. GunSway.Report())
end)

-- What the attachments on the gun in hand do to its recoil (the server's gunmods.lua, #78): told to the VR mod as it changes.
NetEvents:Subscribe('bfvr:sync:gunmods', function(mag, side)
	mag, side = tonumber(mag), tonumber(side)
	if mag ~= nil and side ~= nil then
		gunMods = string.format('/gunmods/%.3f/%.3f', mag, side)
		tellGunMods()
	end
end)

NetEvents:Subscribe('bfvr:sync:recoil', function(value)
	local v = tonumber(value)
	if v ~= nil and v >= 0 and v <= 3 then
		serverRecoil = v
		tellRecoil()
	end
end)

-- The server's points switch (bfvr.sync points, issue #68): the game's points and kill messages in the VR player's eyes or not; told as
-- the recoil is.
local serverPoints = nil
local function tellPoints()
	if serverPoints ~= nil then
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/hud/points/' .. (serverPoints and '1' or '0'))), function(response) end)
	end
end
NetEvents:Subscribe('bfvr:sync:points', function(value)
	if type(value) == 'boolean' then
		serverPoints = value
		tellPoints()
	end
end)

Events:Subscribe('Engine:Update', function(deltaTime)
	CopyButton.Update(deltaTime, config.url)
	versionDue = versionDue - deltaTime
	if versionDue <= 0 then
		versionDue = 30
		tellGunMods()
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/mod/version/' .. MOD_VERSION)), function(response) end)
		tellRecoil()
		tellPoints()
	end
end)

-- The soldier's slots for the VR mod (issue #30): which slot is in the hands and each of the ten slots' blueprint name, an empty one for an
-- empty slot, told on 127.0.0.1 when any changes (GET /gun/slots/<current>/<name 0>|...|<name 9>, or /gun/slots/none with no soldier).
-- The VR mod can't read them on a server (the campaign's way goes through its own server soldier); this client's soldier has them. Names
-- are blueprint names ("Weapons/M16A4/M16A4"): no '|', no space (src/gunslots.h refuses a line with either).
local slots = { said = nil, told = 0, serials = nil }

local function ownSlots()
	local me = PlayerManager:GetLocalPlayer()
	if me == nil or me.soldier == nil or not me.soldier.isAlive or me.soldier.weaponsComponent == nil then
		return 'none'
	end
	local component = me.soldier.weaponsComponent
	local names = {}
	for slot = 1, 10 do
		local weapon = component.weapons[slot]
		local name = weapon ~= nil and weapon.name or ''
		names[slot] = (string.gsub(name, '[|%s]', '_'))
	end
	return string.format('%d/%s', component.currentWeaponSlot, table.concat(names, '|'))
end

-- Which weapon each slot holds, by VU's own number of it (0 none): a gun given anew is another weapon with the same name, its chamber its own (#72).
-- Told before the names (GET /gun/serials/<n>.<n>. ..., ten of them; src/gunslots.h), a line of its own so an older VR mod isn't put off by it.
local function ownSerials()
	local me = PlayerManager:GetLocalPlayer()
	local component = me ~= nil and me.soldier ~= nil and me.soldier.isAlive and me.soldier.weaponsComponent or nil
	local serials = {}
	for slot = 1, 10 do
		local weapon = component and component.weapons[slot] or nil
		serials[slot] = string.format('%d', Lives.Serial(weapon))
	end
	return table.concat(serials, '.')
end

Events:Subscribe('Engine:Update', function(deltaTime)
	if Lives.Waiting() then
		return -- (a life just begun: its guns' numbers once it's known whose they are)
	end
	local known, serials = pcall(ownSerials)
	if not known then
		if slots.serials ~= 'failed' then
			print('gun serials: ' .. tostring(serials))
		end
		serials = 'failed'
	end
	local ok, text = pcall(ownSlots)
	if not ok then
		text = 'none'
	end
	-- (both when either changes: a line lost while the VR mod wasn't listening yet is made up for at the next switch of guns)
	if text ~= slots.said or serials ~= slots.serials then
		slots.said, slots.serials, slots.told = text, serials, slots.told + 1
		if known then
			Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/gun/serials/' .. serials)), function(response) end)
		end
		Net:GetHTTPAsync((string.gsub(config.url, '/pose$', '/gun/slots/' .. text)), function(response) end)
	end
end)


-- 'set scan on': the report lists every soldier-like entity this client has, and whose soldier each is (issue #2: the customize
-- screen's preview soldier is one that no player owns).
local scanWanted = false
local scanTypes = { 'ClientSoldierEntity', 'ClientCharacterEntity' }

local function scanSoldiers()
	local owners = {}
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if player.soldier ~= nil then
			owners[player.soldier.instanceId] = player.name
		end
	end
	local parts = {}
	for _, typeName in ipairs(scanTypes) do
		local ok, iterator = pcall(function() return EntityManager:GetIterator(typeName) end)
		local count = 0
		if ok and iterator ~= nil then
			local entity = iterator:Next()
			while entity ~= nil and count < 24 do
				count = count + 1
				local where, ragdoll = '?', '?'
				pcall(function()
					local t = SpatialEntity(entity).transform.trans
					where = string.format('%.1f,%.1f,%.1f', t.x, t.y, t.z)
				end)
				pcall(function()
					ragdoll = SoldierEntity(entity).ragdollComponent ~= nil and 'ragdoll' or 'no-ragdoll'
				end)
				table.insert(parts, string.format('%s#%d owner=%s at=%s %s', typeName, entity.instanceId, owners[entity.instanceId] or 'NONE', where, ragdoll))
				entity = iterator:Next()
			end
		end
		table.insert(parts, string.format('%s: %d%s', typeName, count, ok and '' or ' (no iterator)'))
	end
	return table.concat(parts, '; ')
end

NetEvents:Subscribe('bfvr:sync:config', function(key, value)
	if key == 'fake' then
		config.fake = (value ~= 'off') and value or nil
	elseif key == 'fast' then
		S.fast = (value == 'on')
	elseif key == 'full' then
		config.full = tonumber(value) or config.full
	elseif key == 'check' then
		S.checking = (value == 'on')
		S.check = {}
	elseif key == 'fingeraxis' then
		-- (issue #21: which of a finger bone's own axes closes it, 'x+' .. 'z-', found on the bench by eye)
		local axis, sign = string.match(value or '', '^([xyz])([+-])$')
		if axis ~= nil then
			local s = sign == '-' and -1 or 1
			S.fingerAxis = { axis == 'x' and s or 0, axis == 'y' and s or 0, axis == 'z' and s or 0 }
		end
	elseif key == 'scan' then
		scanWanted = (value == 'on')
	elseif key == 'lights' then
		GunLights.ask(value)
	elseif key == 'magazine' then
		-- (a test with nobody in a headset: as if the VR mod had counted a magazine out or in by hand)
		if value == 'out' or value == 'in' or value == 'reload' or value == 'shell' or value == 'glin' or value == 'glout' then
			NetEvents:Send('bfvr:sync:ammo', value)
			magazines.sent = magazines.sent + 1
		end
	elseif config[key] ~= nil or key == 'url' then
		if value == 'on' or value == 'off' then
			config[key] = (value == 'on')
		else
			config[key] = value
		end
	end
	applied.error = nil
end)

-- A report every 2 s for RCON (bfvr.sync report): what this client sends, receives and shows.
local reportSince = 0
Events:Subscribe('Engine:Update', function(deltaTime)
	reportSince = reportSince + deltaTime
	if reportSince < 2 then
		return
	end
	reportSince = 0
	local lines = {}
	table.insert(lines, string.format('bridge ok=%d failed=%d fake=%s sent=%d received=%d apply=%s frames=%d shown=%s error=%s round=%s told=%d answered=%d',
		bridge.ok, bridge.failed, tostring(config.fake), relay.sent, relay.received, tostring(config.apply), applied.frames, applied.last,
		applied.error or 'none', round.state, round.told, round.answered))
	do
		local ok, weapon = pcall(ownWeapon)
		local gun = (ok and weapon ~= nil) and string.format('%s %d/%d', weapon.name, weapon.primaryAmmo, weapon.secondaryAmmo) or '-'
		table.insert(lines, string.format('magazines: seen out=%s in=%s sent=%d set=%d taps=%d last=%s; own gun here %s; hits told=%d last=%d; counts %s (told %d); slots %s (told %d); lives: %s',
			tostring(magazines.outs), tostring(magazines.ins), magazines.sent, magazines.set, magazines.taps, magazines.last, gun, hits.told,
			hits.lastDamage, tostring(counts.said), counts.told, tostring(slots.said), slots.told, Lives.last))
	end
	if frames.time > 0 and (applied.costFrames or 0) > 0 then
		local n, p = applied.costFrames, S.prof
		table.insert(lines, string.format('perf: %.0f fps, posing %.3f ms a frame (reads %.1f taking %.3f ms, writes %.1f taking %.3f ms; clock %s)',
			frames.count / frames.time, 1000 * applied.cost / n, p.reads / n, 1000 * p.tRead / n, p.writes / n, 1000 * p.tWrite / n, S.clockKind))
	end
	-- (The simulation's steps as this client takes them: a client stepping at another rate than the server is pulled back over and over, #154.)
	local ok, rate = pcall(function() return SharedUtils:GetTickrate() end)
	table.insert(lines, string.format('steps: the rate given %s; %d taken in %.2f s, each %.4f s', ok and tostring(rate) or 'unread', frames.steps or 0,
		frames.time, (frames.stepTime or 0) / math.max(frames.steps or 0, 1)))
	frames.steps, frames.stepTime = 0, 0
	frames.count, frames.time, applied.cost, applied.costFrames = 0, 0, 0, 0
	S.prof.reads, S.prof.writes, S.prof.tRead, S.prof.tWrite = 0, 0, 0, 0
	if S.checking then
		table.insert(lines, string.format('check: the hands off their targets (median/90th percentile) right=%s left=%s', S.checkSummary('right'),
			S.checkSummary('left')))
		table.insert(lines, 'frame order (pass+o ours/x animation, W our write, E Engine:Update, F PostFrameUpdate): ' .. orderSummary())
		table.insert(lines, 'getters at the frame end, right hand (pops/moved/frames): ' .. S.getterSummary())
		table.insert(lines, 'jitter: ' .. S.jitterSummary() .. '; passes ' .. tostring(config.passes) .. ', hand ours/seen by pass ' .. probeSummary())
	end
	if config.motion == true then
		local mode = (config.interp == 'off' or config.interp == false) and 'off: eased toward the newest pose, the late figure what interp would use' or tostring(config.interp)
		table.insert(lines, string.format('motion (interp %s, calm %s, aim %s): %s; %s', mode, tostring(config.calm), tostring(config.aim), motionSummary(),
			S.shakeSummary()) .. '; arms (elbows ' .. tostring(config.elbows) .. '): ' .. S.armSummary())
	end
	table.insert(lines, 'held: ' .. S.heldSummary())
	table.insert(lines, 'lights: ' .. GunLights.summary())
	table.insert(lines, Glare.Report(true))
	table.insert(lines, Launcher.Report())
	if config.bones == true then
		table.insert(lines, 'bones under the gun: ' .. S.below(S.ids.weapon))
		table.insert(lines, 'bones under the left hand: ' .. S.below(S.ids.lefthand) .. ' | under the right hand: ' .. S.below(S.ids.righthand))
		local st = PlayerManager:GetPlayerByName('VR_Stand')
		if st ~= nil and st.soldier ~= nil then
			for _, f in ipairs({ { 'right index', { 142, 143, 144, 145, 146 } }, { 'right middle', { 127, 128, 129, 130, 131 } },
				{ 'left index', { 30, 31, 32, 33, 34 } }, { 'left middle', { 15, 16, 17, 18, 19 } }, { 'left thumb', { 14, 35, 36, 37, 38 } }, { 'right thumb', { 126, 147, 148, 149, 150 } } }) do
				local ok, text = pcall(S.fingerProbe, st.soldier, f[2])
				table.insert(lines, 'finger axes, VR_Stand ' .. f[1] .. ': ' .. (ok and text or ('error ' .. tostring(text))))
			end
			local F = S.fingers
			table.insert(lines, string.format('finger bends now, VR_Stand: right index %s, left index %s middle %s thumb %s', S.bendsNow(st.soldier, F.right.index),
				S.bendsNow(st.soldier, F.left.index), S.bendsNow(st.soldier, F.left.middle), S.bendsNow(st.soldier, F.left.thumb)))
		end
	end
	local me = PlayerManager:GetLocalPlayer()
	local function about(player)
		local soldier = player.soldier
		local w = soldier.worldTransform
		local ok, text = pcall(S.describe, soldier)
		table.insert(lines, string.format('%s feet=%.2f,%.2f,%.2f fwd=%.2f,%.2f,%.2f left=%.2f,%.2f,%.2f yaw=%.3f | %s', player.name, w.trans.x,
			w.trans.y, w.trans.z, w.forward.x, w.forward.y, w.forward.z, w.left.x, w.left.y, w.left.z, soldier.authoritativeYaw or -1,
			ok and text or ('error ' .. tostring(text))))
	end
	if me ~= nil and me.soldier ~= nil then
		about(me)
		local c = ClientUtils:GetCameraTransform()
		table.insert(lines, string.format('camera %.2f,%.2f,%.2f fwd=%.2f,%.2f,%.2f', c.trans.x, c.trans.y, c.trans.z, c.forward.x, c.forward.y, c.forward.z))
	end
	local stand = PlayerManager:GetPlayerByName('VR_Stand')
	if stand ~= nil and stand.soldier ~= nil and stand.inVehicle then
		-- (issue #24: what a seated soldier's skeleton gives: each read of its head bone, nil or a value)
		local rd = stand.soldier.ragdollComponent
		local probe = { 'seated VR_Stand: ragdoll ' .. tostring(rd ~= nil) }
		if rd ~= nil then
			for _, name in ipairs({ 'GetLocalTransform', 'GetInterpolatedWorldTransform', 'GetActiveWorldTransform', 'GetLastWorldTransform' }) do
				local ok, v = pcall(function() return rd[name](rd, S.ids.head) end)
				table.insert(probe, name .. '=' .. (ok and (v == nil and 'nil' or 'value') or ('error ' .. tostring(v))))
			end
		end
		local ok, entity = pcall(function() return stand.controlledControllable end)
		table.insert(probe, 'controlled=' .. (ok and tostring(entity ~= nil) or 'error'))
		table.insert(lines, table.concat(probe, ' '))
	end
	-- (issue #24: every seated soldier drawn: its synced yaw, its transform's axes and its head's own axes, to see which frame the seat holds)
	if bridge.seat and bridge.pose ~= nil then
		table.insert(lines, string.format('own seat pose: yaw %.1f pitch %.1f degrees', math.deg(bridge.pose.yaw), math.deg(bridge.pose.pitch)))
	end
	for _, player in pairs(PlayerManager:GetPlayers()) do
		local soldier = player.soldier
		if soldier ~= nil and player.inVehicle then
			local ok, text = pcall(S.describeSeat, soldier)
			if text ~= nil then
				table.insert(lines, 'seated ' .. player.name .. ': ' .. tostring(text))
			end
		end
	end
	if stand ~= nil and stand.soldier ~= nil then
		about(stand)
	end
	if scanWanted then
		local ok, text = pcall(scanSoldiers)
		table.insert(lines, 'scan: ' .. (ok and text or ('error ' .. tostring(text))))
	end
	NetEvents:Send('bfvr:sync:report', table.concat(lines, ' || '))
end)

Events:Subscribe('UpdateManager:Update', function(deltaTime, pass)
	if pass == UpdatePass.UpdatePass_PreSim then
		frames.steps, frames.stepTime = (frames.steps or 0) + 1, (frames.stepTime or 0) + deltaTime
	end
end)

print('bfvr-sync: client part loaded')

-- (Last of all: every other Level:Destroy handler has let go of its own by then, #139.)
require('__shared/leveldata').Listen()
