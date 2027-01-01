-- bfvr-sync, server side: the only path between clients for VR poses (docs/VR-TOGETHER.md). Each pose is checked and held to
-- what a body allows (SAFETY.md rule 4: no advantage) and handed to every other player. Test helpers over RCON:
--   bfvr.sync report                     each client's last report
--   bfvr.sync stand <on [m] [aside m] [enemy]|off>  VR_Stand, a still soldier made by the server in front of the first human
--   bfvr.sync mirror <name|off|kit>      that player's poses also shown on VR_Stand (to everyone, the sender too), with their weapons and the one
--                                        in hand and their loadout's attachments (kit: what the copy last did; probe <player>: what VU shows of
--                                        a player's unlocks)
--   bfvr.sync mirror me [facing|beside] [m]   the first human copied whole: VR_Stand made, their poses and weapons on it, and its body walking,
--                                        turning, crouching, jumping and shooting as theirs (mirrorbody.lua); mirror body: how that goes;
--                                        mirror fire on|off; mirror off: all of it gone; mirror button on|off: the headsets' own button for it
--   bfvr.sync relay [all|distance]   the pose relay by distance (src/relayrules.h) or every pose to everyone; its counts
--   bfvr.sync fake <sweep|reach|up|side|look|down|leanleft|leanright|off>   every client makes up its own pose (tests with nobody in a headset)
--   bfvr.sync set <key> <value>          a client setting for everyone: apply, send, head, left, right, lean, check on/off
--   bfvr.sync stats                      poses seen, passed on, refused, clamped
--   bfvr.sync status                     humans, bots, VR players, the mod's version, the heartbeat on or off: one line for the
--                                        launcher's Host page (src/launcher/hosting.h); no names, no token
--   bfvr.sync directory <url> <guid> <token> <open|invite> [name] | off   the VR directory's heartbeat (docs/MULTIPLAYER.md)
--   bfvr.sync ammo [on|off|pouch on|off|<name> [out|in|reload]]  the reload by hand done by the server (issue #10): its state, the
--                                        VR players' pouch, a player's gun, a test
--   bfvr.sync revive <name>              a test, after 'give' to that player: their next life gets that gun back as a revive would, nothing
--                                        loaded and no spare rounds

local STAND = 'VR_Stand'
local MagazineRounds = require('__shared/magazinerounds')
local GunMods = require('__shared/gunmods')
local AutoReload = require('__shared/autoreload') -- (#130; before the join and spawn handlers that tell its state)
local reports = {}
local stats = { seen = 0, passed = 0, refused = 0, clamped = 0, relayed = 0, thinned = 0, kinds = {} }
for _, kind in ipairs({ 'head', 'left', 'right', 'yaw', 'pitch', 'roll' }) do
	stats.kinds[kind] = { n = 0, most = 0 }
end
local mirror = nil
local vrAt = {} -- [player.id] = when their last pose came (ms): a VR player (the pouch, issue #10)

-- The relay's rules (src/relayrules.h, the same numbers: tools/relayruletest.cpp checks them): no bots (onlineId 0, as fun-bots tells them),
-- every pose within RELAY_CLOSE m, one every RELAY_NEAR_EVERY s to RELAY_NEAR m, one every RELAY_MID_EVERY s out to RELAY_FAR m, one every RELAY_FAR_EVERY s past it; a receiver with no
-- soldier gets every pose. 'bfvr.sync relay all' sends every pose to everyone again (bots still none).
local RELAY_CLOSE = 12
local RELAY_NEAR = 30
local RELAY_FAR = 100
local RELAY_NEAR_EVERY = 0.033
local RELAY_MID_EVERY = 0.1
local RELAY_FAR_EVERY = 0.33
local RELAY_SLACK = 0.01
local relayAll = false
local relaySent = {} -- [sender id][receiver id] = when (s)
local mirrorSent = {} -- [receiver id] = when the stand-in's last pose went to them (s)
local function relayEvery(distance)
	if relayAll or distance < 0 or distance <= RELAY_CLOSE then
		return 0
	end
	if distance <= RELAY_NEAR then
		return RELAY_NEAR_EVERY
	end
	return distance <= RELAY_FAR and RELAY_MID_EVERY or RELAY_FAR_EVERY
end
local function relayDistance(from, to)
	if to.soldier == nil then
		return -1
	end
	local a, b = from.soldier.worldTransform.trans, to.soldier.worldTransform.trans
	return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2 + (a.z - b.z) ^ 2)
end

-- The flat direction a soldier's yaw looks along: yaw = atan2(dz, dx) - pi/2 (fun-bots; docs/VU-LUA.md 2026-12-01).
local function yawForward(yaw)
	return Vec3(-math.sin(yaw), 0, math.cos(yaw))
end

local function finite(x)
	return type(x) == 'number' and x == x and x > -1e6 and x < 1e6
end

local function clampLength(x, y, z, limit)
	local length = math.sqrt(x * x + y * y + z * z)
	if length <= limit then
		return x, y, z, false
	end
	local k = limit / length
	return x * k, y * k, z * k, true
end

local function clampValue(v, low, high)
	if v < low then
		return low, true
	end
	if v > high then
		return high, true
	end
	return v, false
end

NetEvents:Subscribe('bfvr:sync:report', function(player, text)
	if player ~= nil and type(text) == 'string' then -- (a stranger's client can send anything)
		reports[player.name] = { text = string.sub(text, 1, 8000), at = SharedUtils:GetTimeMS() }
	end
end)

Events:Subscribe('Player:Left', function(player)
	reports[player.name] = nil
	relaySent[player.id] = nil
	mirrorSent[player.id] = nil
	for _, sent in pairs(relaySent) do
		sent[player.id] = nil
	end
end)

-- The wrists' turns (issue #18), two quaternions after the flags: passed on made unit, or none if any number isn't one (a turn can't
-- give an advantage: it only turns a hand that is drawn where it is anyway).
local function unitTurns(t)
	if t[8] == nil then
		return nil
	end
	for i = 1, 8 do
		if not finite(t[i]) then
			return nil
		end
	end
	local out = {}
	for base = 0, 4, 4 do
		local len = math.sqrt(t[base + 1] ^ 2 + t[base + 2] ^ 2 + t[base + 3] ^ 2 + t[base + 4] ^ 2)
		if len < 1e-3 then
			return nil
		end
		for i = 1, 4 do
			out[base + i] = t[base + i] / len
		end
	end
	return out
end

-- The fingers (issue #21): left grip, left trigger, right grip, right trigger, each held to 0..1; nil unless all four are numbers.
local function pulls(f)
	for i = 1, 4 do
		if not finite(f[i]) then
			return nil
		end
		f[i] = math.max(0, math.min(1, f[i]))
	end
	return f
end
local identityTurns = { 0, 0, 0, 1, 0, 0, 0, 1 }

NetEvents:Subscribe('bfvr:sync:pose', function(player, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags, a1, a2, a3, a4, b1, b2, b3, b4,
	f1, f2, f3, f4, aim)
	local turns = unitTurns({ a1, a2, a3, a4, b1, b2, b3, b4 })
	local fingers = pulls({ f1, f2, f3, f4 })
	if fingers ~= nil and turns == nil then
		turns = identityTurns -- (the fingers ride after the turns: none turned, as the animation has the wrists)
	end
	-- The aim's pitch (flag 32, last): held to +-90 degrees; it only turns a gun drawn where the player's own aim points it anyway.
	if finite(aim) then
		aim = math.max(-1.5708, math.min(1.5708, aim))
		turns, fingers = turns or identityTurns, fingers or { 0, 0, 0, 0 }
	else
		aim = nil
	end
	stats.seen = stats.seen + 1
	for _, v in ipairs({ hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz }) do
		if not finite(v) then
			stats.refused = stats.refused + 1
			return
		end
	end
	if player.soldier == nil then
		return
	end
	-- a head within 0.6 m of the soldier's eye, hands within arm's reach (1.1 m: an arm hanging at the side, eye to grip, is ~0.9 m and was
	-- clamped at 0.9, a likely part of the first headset test's 30% clamped), angles a neck can turn
	-- (each kind counted with the largest value seen, the limits' tuning: 30% of the first headset test's poses were clamped)
	local seen = { head = math.sqrt(hx * hx + hy * hy + hz * hz), left = math.sqrt(lx * lx + ly * ly + lz * lz),
		right = math.sqrt(rx * rx + ry * ry + rz * rz), yaw = math.abs(yaw), pitch = math.abs(pitch), roll = math.abs(roll) }
	local c1, c2, c3, c4, c5, c6
	hx, hy, hz, c1 = clampLength(hx, hy, hz, 0.6)
	lx, ly, lz, c2 = clampLength(lx, ly, lz, 1.1)
	rx, ry, rz, c3 = clampLength(rx, ry, rz, 1.1)
	yaw, c4 = clampValue(yaw, -1.6, 1.6)
	pitch, c5 = clampValue(pitch, -1.4, 1.4)
	roll, c6 = clampValue(roll, -0.8, 0.8)
	if c1 or c2 or c3 or c4 or c5 or c6 then
		stats.clamped = stats.clamped + 1
	end
	for kind, hit in pairs({ head = c1, left = c2, right = c3, yaw = c4, pitch = c5, roll = c6 }) do
		local k = stats.kinds[kind]
		if hit then
			k.n = k.n + 1
		end
		if seen[kind] > k.most then
			k.most = seen[kind]
		end
	end
	vrAt[player.id] = SharedUtils:GetTimeMS()
	flags = finite(flags) and flags or 0
	local mirrored = mirror ~= nil and player.name == mirror
	if aim == nil and math.floor(flags / 32) % 2 == 1 then
		flags = flags - 32
	end
	local function send(to, name)
		if aim ~= nil then
			NetEvents:SendUnreliableOrderedTo('bfvr:sync:from', to, name, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags, turns[1], turns[2],
				turns[3], turns[4], turns[5], turns[6], turns[7], turns[8], fingers[1], fingers[2], fingers[3], fingers[4], aim)
		elseif fingers ~= nil then
			NetEvents:SendUnreliableOrderedTo('bfvr:sync:from', to, name, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags, turns[1], turns[2],
				turns[3], turns[4], turns[5], turns[6], turns[7], turns[8], fingers[1], fingers[2], fingers[3], fingers[4])
		elseif turns ~= nil then
			NetEvents:SendUnreliableOrderedTo('bfvr:sync:from', to, name, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags, turns[1], turns[2],
				turns[3], turns[4], turns[5], turns[6], turns[7], turns[8])
		else
			NetEvents:SendUnreliableOrderedTo('bfvr:sync:from', to, name, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags)
		end
	end
	local now = SharedUtils:GetTimeMS() / 1000
	local sent = relaySent[player.id]
	if sent == nil then
		sent = {}
		relaySent[player.id] = sent
	end
	for _, other in pairs(PlayerManager:GetPlayers()) do
		if other.onlineId ~= 0 then
			if other.id ~= player.id then
				local last = sent[other.id]
				if last == nil or now - last + RELAY_SLACK >= relayEvery(relayDistance(player, other)) then
					send(other, player.name)
					sent[other.id] = now
					stats.relayed = stats.relayed + 1
				else
					stats.thinned = stats.thinned + 1
				end
			end
			-- (thinned by the stand-in's own distance, as a real player's would be: at 40 m it is seen as somebody at 40 m)
			if mirrored then
				local body = PlayerManager:GetPlayerByName(STAND)
				local far = (body ~= nil and body.soldier ~= nil) and relayDistance(body, other) or -1
				mirrorSent[other.id] = mirrorSent[other.id] or -1
				if now - mirrorSent[other.id] + RELAY_SLACK >= relayEvery(far) then
					send(other, STAND)
					mirrorSent[other.id] = now
				end
			end
		end
	end
	stats.passed = stats.passed + 1
end)

-- ---- The round's state for the VR players' views (issue #7): its end on the flat screen even with the soldier alive ----

local round = { over = false, overs = 0, starts = 0 }

local function sayRound(over)
	round.over = over
	if over then
		round.overs = round.overs + 1
	else
		round.starts = round.starts + 1
	end
	NetEvents:Broadcast('bfvr:sync:round', over and 'over' or 'start')
end

Events:Subscribe('Server:RoundOver', function(roundTime, winningTeam)
	sayRound(true)
end)

Events:Subscribe('Server:RoundReset', function()
	sayRound(false)
end)

Events:Subscribe('Level:Loaded', function()
	if round.over then
		sayRound(false)
	end
end)

-- The server's recoil multiplier (the owner, 2026-12-14: the host sets it from the launcher; VU has no server var for recoil): every VR
-- player's mod scales its own kick by it (the client Lua tells its bridge, /recoil/<x>; src/recoilrun.cpp). 'bfvr.sync recoil <0..3>'.
local recoil = 1.0
local function recoilText()
	return string.format('%.2f', recoil)
end

-- The bots' health (the owner 2026-12-21, #125: the host sets it from the launcher; vars.soldierHealth is everyone's): in percent of a soldier's,
-- 20-300. A bot (fun-bots': onlineId 0) takes the damage divided by it, so 200 takes twice the hits. 'bfvr.sync bothealth <20..300>'.
local botHealth = 100
-- (The hits on bots since it was last set, for 'bfvr.sync bothits': what the game asked for against the health lost by the next tick. A hit that kills, or a
-- second one on the same bot within the tick, isn't counted. Bots shoot each other, so a bench can read it with nobody aiming.)
local botHits = { n = 0, asked = 0, lost = 0, waiting = {} }
Hooks:Install('Soldier:Damage', 2, function(hook, soldier, info, giverInfo)
	if soldier == nil or soldier.player == nil or soldier.player.onlineId ~= 0 or info.damage <= 0 then
		return
	end
	local name = soldier.player.name
	botHits.waiting[name] = botHits.waiting[name] == nil and { asked = info.damage, before = soldier.health } or false
	if botHealth == 100 then
		return
	end
	info.damage = info.damage * 100 / botHealth
	hook:Pass(soldier, info, giverInfo)
end)
Events:Subscribe('Engine:Update', function()
	if next(botHits.waiting) == nil then
		return
	end
	for name, hit in pairs(botHits.waiting) do
		local p = PlayerManager:GetPlayerByName(name)
		if hit and p ~= nil and p.soldier ~= nil and p.soldier.isAlive and p.soldier.health > 0 and p.soldier.health < hit.before then
			botHits.n, botHits.asked, botHits.lost = botHits.n + 1, botHits.asked + hit.asked, botHits.lost + hit.before - p.soldier.health
		end
	end
	botHits.waiting = {}
end)

-- Bench aids for the game's kill and points messages (issue #68): the last kills, newest first, and the soldier 'bfvr.sync bring' moved in
-- front of the bench's human. (Counting any hit on it as the human's, a Soldier:Damage hook, gave no kill of theirs on 2026-12-15 and
-- was taken out: docs/research/hud-layout.md.)
local bench = { kills = {}, brought = nil, bringer = nil, hold = 0, at = nil }
-- (and held there 6 s, put back each tick: a peaceful bot walked off within the second the bench's next click took, 2026-12-15)
Events:Subscribe('Engine:Update', function(deltaTime)
	if bench.hold <= 0 or bench.brought == nil or bench.at == nil then
		return
	end
	bench.hold = bench.hold - deltaTime
	if bench.hold <= 0 then
		bench.brought = nil
		return
	end
	local p = PlayerManager:GetPlayerByName(bench.brought)
	if p ~= nil and p.soldier ~= nil and p.soldier.isAlive then
		p.soldier:SetTransform(bench.at)
	end
end)
-- Dropped kits (#23): each one the server has, how long it has lain there, and the kits the game says were taken ('bfvr.sync kits').
local kits = { seen = {}, gone = {}, taken = {}, clock = 0, next = 0, error = nil }
Events:Subscribe('Player:KitPickup', function(player)
	table.insert(kits.taken, 1, string.format('%s at %.1f', player and player.name or '?', kits.clock))
	kits.taken[7] = nil
end)
local function kitsNow()
	local now = {}
	local iterator = EntityManager:GetIterator('ServerPickupEntity')
	local entity = iterator ~= nil and iterator:Next() or nil
	local count = 0
	while entity ~= nil and count < 256 do
		count = count + 1
		if entity.data ~= nil and entity.data:Is('KitPickupEntityData') then
			now[entity.instanceId] = entity
		end
		entity = iterator:Next()
	end
	return now
end
Events:Subscribe('Engine:Update', function(deltaTime)
	kits.clock = kits.clock + deltaTime
	if kits.clock < kits.next then
		return
	end
	kits.next = kits.clock + 0.25
	local ok, now = pcall(kitsNow)
	if not ok then
		kits.error = tostring(now)
		return
	end
	for id, entity in pairs(now) do
		local k = kits.seen[id]
		if k == nil then
			k = { since = kits.clock }
			kits.seen[id] = k
		end
		k.at = SpatialEntity(entity).transform.trans:Clone()
	end
	for id, k in pairs(kits.seen) do
		if now[id] == nil then
			table.insert(kits.gone, 1, string.format('%.1f s', kits.clock - k.since))
			kits.gone[9], kits.seen[id] = nil, nil
		end
	end
end)
Events:Subscribe('Player:Killed', function(player, inflictor, position, weapon, isRoadKill, isHeadShot)
	local line = string.format('%s killed %s (%s%s)', inflictor and inflictor.name or 'nobody', player and player.name or '?',
		tostring(weapon), isHeadShot and ', a headshot' or '')
	table.insert(bench.kills, 1, line)
	if #bench.kills > 6 then
		table.remove(bench.kills)
	end
	if player ~= nil and player.name == bench.brought then
		bench.brought = nil
	end
end)
-- The game's points and kill messages in a VR player's eyes (the owner, 2026-12-15, issue #68: "or at least the option server wide to turn
-- it on"): the host decides; on unless 'bfvr.sync points off'. The client Lua tells its bridge (/hud/points/1 or 0); the VR mod leaves that
-- part of the game's HUD out of the eyes while it's off.
local points = true
-- Suppression's effect on a VR player's gun (#126): x0 none, x1 the most: a degree of scatter fully suppressed, every gun alike
-- (__shared/gunsway.lua); 0.2 the default since 0.2.43 (the owner, 2026-12-27: "only very minor mechnically"). Each VR client scales its own guns' suppression
-- modifiers (ext/Client/suppression.lua); bots and plain players keep the game's. What each client wrote, as it told it last.
local suppression = 0.2
local suppressionReports = {}
local suppressedTold = {} -- how often the game said each human was suppressed (its own event; for 'bfvr.sync swaytest')
Events:Subscribe('Player:SuppressedEnemy', function(player, enemy)
	if enemy ~= nil and enemy.onlineId ~= 0 then
		suppressedTold[enemy.name] = (suppressedTold[enemy.name] or 0) + 1
	end
end)
-- The game's own recoil and hip spread on a VR player's gun (#167; ext/Client/gunfeel.lua): what is left of each, 0 none, 1 the game's.
local gunFeel = { kick = 0.0, spread = 0.0 }
-- (the owner, 2026-12-27: suppression and recoil each set for the server, what it does and what is seen) aim: how much of the kick drawn on a VR player's gun
-- moves their shots (1: they go where the kicked barrel points; 0: where the hands hold it); blur: how much of the suppression's blur is drawn.
local feel = { aim = 1.0, blur = 0.0 }
local gunFeelReports = {}
local GunSway = require('__shared/gunsway') -- (the server's own copy of a VR player's rounds)
NetEvents:Subscribe('bfvr:sync:gunfeelReport', function(player, text)
	if player ~= nil and type(text) == 'string' then
		gunFeelReports[player.name] = string.sub(text, 1, 700)
	end
end)
NetEvents:Subscribe('bfvr:sync:suppressionReport', function(player, text)
	if player ~= nil and type(text) == 'string' then
		suppressionReports[player.name] = string.sub(text, 1, 300)
	end
end)
Events:Subscribe('Player:Left', function(player)
	gunFeelReports[player.name] = nil
	for key in pairs(GunSway.last) do
		if string.find(key, '^' .. player.id .. '%a') then
			GunSway.last[key] = nil
		end
	end
	suppressionReports[player.name] = nil  -- (only who's here: the review of 579ad73)
end)

-- A player who joins while the round is over hears it too; every player hears the recoil and the points switch.
Events:Subscribe('Player:Authenticated', function(player)
	if round.over then
		NetEvents:SendTo('bfvr:sync:round', player, 'over')
	end
	NetEvents:SendTo('bfvr:sync:recoil', player, recoil)
	NetEvents:SendTo('bfvr:sync:points', player, points)
	NetEvents:SendTo('bfvr:sync:autoreload', player, AutoReload.off)
	NetEvents:SendTo('bfvr:sync:suppression', player, suppression)
	NetEvents:SendTo('bfvr:sync:gunfeel', player, gunFeel.kick, gunFeel.spread)
	NetEvents:SendTo('bfvr:sync:feel', player, feel.aim, feel.blur)
end)
-- (and again on each spawn: a client whose bridge came up late, or whose Lua was reloaded, has it within a life)
Events:Subscribe('Player:Respawn', function(player)
	NetEvents:SendTo('bfvr:sync:recoil', player, recoil)
	NetEvents:SendTo('bfvr:sync:points', player, points)
	NetEvents:SendTo('bfvr:sync:autoreload', player, AutoReload.off)
	NetEvents:SendTo('bfvr:sync:suppression', player, suppression)
	NetEvents:SendTo('bfvr:sync:gunfeel', player, gunFeel.kick, gunFeel.spread)
	NetEvents:SendTo('bfvr:sync:feel', player, feel.aim, feel.blur)
end)

-- ---- The reload by hand (issue #10): the server sets the gun's rounds as the VR player's hands do it ----
-- out: the magazine's rounds back to the spare ones, the chambered one stays (an open bolt's gun keeps none, openBolts). in: a fresh
-- magazine, filled as the game's own reload fills it (capacity with a round chambered, one less from empty: measured on the M16A4, 31
-- and 30; an open bolt's whole box either way), no more. reload (X held): the
-- same after the gun's own reload time. An 'in' sooner than ammo.minSwap after that gun's 'out' waits till then.
-- The pouch (ammo.pouch): a VR player's spare rounds are kept here, not in the gun, while they send poses. With none in the gun the game
-- never starts its own reload when the magazine runs dry (it did at once, 2026-12-01), so an empty gun stays empty till the hand
-- reloads it. Anything put in the gun's spare count (an ammo box, a kit) goes into the pouch, up to what the gun came with. A player who
-- stops sending poses (headset off, a flat player) gets the pouch back in the gun's count.
-- Anything it can't do (off, no gun, its magazine unknown) answers 'tap': the VR mod presses the game's own reload.

local ammo = { on = true, pouch = true, mags = true, minSwap = 0.8, applied = 0, taps = 0, ignored = 0, last = '-', outAt = {}, pending = {},
	vrAt = vrAt, pouches = {}, pouchSince = 0, told = {}, forceVr = {}, loadedWas = {}, undone = 0, cancelled = 0, downAt = {}, kits = {}, carried = 0 }

local function firingData(weapon)
	return WeaponFiringData(weapon.weaponFiring.data).primaryFire
end

-- The guns with an open bolt (issue #37): nothing chambered, so a box holds its whole count and an empty gun fills to it (100, not 99);
-- a box taken out leaves no round behind. The same guns as the VR mod's pickrules::kOpenBolts (m249, pkp), by blueprint name; held
-- together by tools/openbolttest.cpp. The M240B stays closed (a round short of its box from empty), the owner's call in the campaign
-- (src/pickrules.h).
local openBolts = { 'Weapons/M249/M249', 'Weapons/Pecheneg/Pecheneg' }

local function openBolt(weapon)
	for _, name in ipairs(openBolts) do
		if weapon.name == name then
			return true
		end
	end
	return false
end

-- The revolvers (the .44 Magnum and the MP412 Rex, src/cylinder.h, 2026-12-20/23): no chamber apart from the cylinder's six, so as an open bolt's gun: the ejector
-- throws every round out (none kept), a speedloader fills all six. By blueprint name, lower case, a part of it (recoilguns.h's).
local revolvers = { 'taurus44', 'mp412rex' }

local function noChamber(weapon)
	if openBolt(weapon) then
		return true
	end
	local name = string.lower(weapon.name or '')
	for _, part in ipairs(revolvers) do
		if string.find(name, part, 1, true) ~= nil then
			return true
		end
	end
	return false
end

-- The most rounds seen in each of a living player's two guns (by player, then the gun's instance; stepPouches, 4 times a second, rebuilt
-- each step as the pouches are, so a gun no longer carried, a dead soldier or a player gone leaves nothing behind): a gun comes full, so this
-- is its box even when an attachment makes it bigger than its data says (the Extended Mag: 200 in the M249 where the data says 100, the
-- bench of 2026-12-02).
ammo.mostSeen = {}
ammo.lastGive = {} -- [player id]: the words of the last 'bfvr.sync give' (bench)
ammo.reviveNext = {} -- [player id]: the next life is a revive (bench: 'bfvr.sync revive')

local function capacityOf(weapon, player)
	local ok, capacity = pcall(function()
		return firingData(weapon).ammo.magazineCapacity
	end)
	if ok and type(capacity) == 'number' and capacity > 0 then
		local mine = player ~= nil and ammo.mostSeen[player.id] or nil
		local seen = mine ~= nil and mine[weapon.instanceId] or nil
		return (seen ~= nil and seen > capacity) and seen or capacity
	end
	return nil, ok and ('capacity ' .. tostring(capacity)) or tostring(capacity)
end

-- The game's reload time for this gun (with rounds left, or from empty), in seconds; 2.5 if its data doesn't say.
local function reloadTimeOf(weapon, partly)
	local ok, t = pcall(function()
		local logic = firingData(weapon).fireLogic
		return partly and logic.reloadTimeBulletsLeft or logic.reloadTime
	end)
	if ok and type(t) == 'number' and t > 0.2 and t < 10 then
		return t
	end
	return 2.5
end

local function gunOf(player)
	local soldier = player.soldier
	if soldier == nil or not soldier.isAlive or soldier.weaponsComponent == nil then
		return nil
	end
	return soldier.weaponsComponent.currentWeapon
end

-- Whether the gun in hand has its Straight Pull Bolt (#76: the M40A5's, the M98B's and the SV-98's; their bolt goes straight back, unturned):
-- by what the loadout fits to its slot, or what "bfvr.sync give" fitted (an RCON gun isn't in the loadout). It draws nothing, so the VR mod is told.
ammo.given = {} -- [player.id] = { gun = the weapon's name, straight = true or false }
local function straightPull(player, weapon)
	local given = ammo.given[player.id]
	if given ~= nil and given.gun == weapon.name then
		return given.straight
	end
	local found = false
	local ok, why = pcall(function()
		local slot = player.soldier.weaponsComponent.currentWeaponSlot + 1
		-- (a gun picked up isn't the loadout's: its parts can't be read, so it's worked as one without)
		local own = player.weapons[slot]
		if own == nil or SoldierWeaponUnlockAsset(own).weapon == nil or SoldierWeaponUnlockAsset(own).weapon.name ~= weapon.name then
			return
		end
		local unlocks = player.weaponUnlocks[slot]
		for i = 1, unlocks ~= nil and #unlocks or 0 do
			if unlocks[i] ~= nil and string.find(UnlockAsset(unlocks[i]).name or '', 'StraightPull', 1, true) then
				found = true
			end
		end
	end)
	if not ok and ammo.straightError == nil then
		ammo.straightError = tostring(why) -- (said once, and in 'bfvr.sync loadout')
		print('straight pull: the loadout not read: ' .. ammo.straightError)
	end
	return found
end

local function isVr(player)
	if ammo.forceVr[player.id] then
		return true -- (a bench test: 'ammo <name> vr on')
	end
	local at = ammo.vrAt[player.id]
	return at ~= nil and SharedUtils:GetTimeMS() - at < 5000
end
Events:Subscribe('UpdateManager:Update', function(deltaTime, updatePass)
	if updatePass == UpdatePass.UpdatePass_PreSim or updatePass == UpdatePass.UpdatePass_PostSim then
		GunSway.Step(gunFeel.kick, gunFeel.spread, suppression, isVr)
	end
end)

-- A VR player's own hits, kills and points, told to them alone (issue #100: their mod draws the hit on the enemy and the points beside the gun; the
-- client Lua's worldmarks.lua). The server's own word: where the bullet struck, who died, what it scored.
local function markFor(player)
	return player ~= nil and player.onlineId ~= 0 and isVr(player)
end
Hooks:Install('Soldier:Damage', 1, function(hook, soldier, info, giverInfo)
	local giver = giverInfo ~= nil and giverInfo.giver or nil
	if giver == nil or info.damage <= 0 or soldier.player == nil or giver.teamId == soldier.player.teamId or not markFor(giver) then
		return
	end
	local at = info.position
	NetEvents:SendTo('bfvr:sync:mark', giver, 'hit', at.x, at.y, at.z)
end)
local vehicleToldAt = {}
Events:Subscribe('Vehicle:Damage', function(vehicle, damage, giverInfo)
	local giver = giverInfo ~= nil and giverInfo.giver or nil
	if giver == nil or damage <= 0 or not markFor(giver) then
		return
	end
	-- (No place is told for a vehicle's hit: its middle. At most 8 a second.)
	local now, team = SharedUtils:GetTimeMS(), ControllableEntity(vehicle).teamId
	if team == giver.teamId or now - (vehicleToldAt[giver.id] or -1000) < 125 then
		return
	end
	vehicleToldAt[giver.id] = now
	local at = SpatialEntity(vehicle).transform.trans
	NetEvents:SendTo('bfvr:sync:mark', giver, 'hit', at.x, at.y + 1.2, at.z)
end)
Events:Subscribe('Player:Killed', function(player, inflictor, position, weapon, isRoadKill, isHeadShot)
	if player ~= nil and inflictor ~= nil and inflictor.id ~= player.id and inflictor.teamId ~= player.teamId and markFor(inflictor) then
		NetEvents:SendTo('bfvr:sync:mark', inflictor, 'kill', position.x, position.y, position.z, isHeadShot == true)
	end
end)
-- What a Player:Score's scoring is, as far as Lua can say (#104; bfvr.sync points says the last).
local scored = {} -- (the last six, newest first)
local function scoringText(scoring)
	if scoring == nil then
		return 'nil'
	end
	local parts = { tostring(scoring) }
	local function try(label, f)
		local ok, v = pcall(f)
		table.insert(parts, label .. '=' .. (ok and tostring(v) or 'x'))
	end
	try('type', function() return scoring.typeInfo.name end)
	try('measuring', function() return ScoringTypeData(scoring).measuring end)
	try('sid', function() return ScoringTypeData(scoring).descriptionSid end)
	return table.concat(parts, ' ')
end
-- Its StatEvent (a revive, a capture ...): the reason the VR mod writes under the points (#104). -1 when it can't be read.
local function scoringStat(scoring)
	local ok, v = pcall(function() return ScoringTypeData(scoring).measuring end)
	return ok and tonumber(v) or -1
end
Events:Subscribe('Player:Score', function(player, scoring, score)
	table.insert(scored, 1, string.format('%s %+d: %s', player ~= nil and player.name or '?', score, scoringText(scoring)))
	scored[7] = nil
	if score ~= 0 and markFor(player) then
		NetEvents:SendTo('bfvr:sync:mark', player, 'points', score, scoringStat(scoring))
	end
end)

-- The pouch is kept through a gap in the poses (a hitch, a load, the headset briefly off) for as long as this soldier has one: handing the
-- rounds back after 5 s let the game reload an empty gun by itself (#94). Only 60 s without a pose (the headset put away, a flat player)
-- gives them back.
local function pouchKept(player, old)
	if isVr(player) then
		return true
	end
	local at = ammo.vrAt[player.id]
	return old ~= nil and at ~= nil and SharedUtils:GetTimeMS() - at < 60000
end

-- A pouched gun's loaded rounds as last seen or set by this mod: more in it without our doing is the game's own reload (#94).
local function noteLoaded(weapon)
	ammo.loadedWas[weapon.instanceId] = weapon.primaryAmmo
end

-- The pouch of this gun ({ rounds, cap }), or nil when its spare rounds are the gun's own.
local function pouchOf(player, weapon)
	local mine = ammo.pouches[player.id]
	return mine ~= nil and mine[weapon.instanceId] or nil
end

local function spareOf(player, weapon)
	local p = pouchOf(player, weapon)
	return p ~= nil and p.rounds or weapon.secondaryAmmo
end

local function setSpare(player, weapon, n)
	local p = pouchOf(player, weapon)
	if p ~= nil then
		p.rounds = n
	else
		weapon.secondaryAmmo = n
	end
end

local function tap(player, why)
	ammo.taps = ammo.taps + 1
	ammo.last = string.format('%s: tap (%s)', player.name, why)
	NetEvents:SendTo('bfvr:sync:ammo:tap', player, why)
end

-- The tube shotguns (issue #38): loaded a shell at a time, by blueprint name (lower case, a part of it). The 870 MCS, M1014 and DAO-12
-- are recoilguns.h's names; the SPAS-12's is a guess (not yet seen on the bench). The Saiga and USAS take magazines.
local tubeGuns = { 'remington870', 'm1014/m1014', 'dao-12', 'spas12' }

local function tubeGun(weapon)
	local name = string.lower(weapon.name or '')
	for _, part in ipairs(tubeGuns) do
		if string.find(name, part, 1, true) ~= nil then
			return true
		end
	end
	return false
end

-- The pouch of a gun fed by magazines (or belts), each keeping its own rounds (#72; __shared/magazinerounds.lua); nil for one loaded with loose
-- rounds (a tube, a revolver), a one-round launcher, or a gun whose spare rounds are its own.
local function magazinesOf(player, weapon, capacity)
	if not ammo.mags or capacity <= 1 or tubeGun(weapon) then
		return nil
	end
	local name = string.lower(weapon.name or '')
	for _, part in ipairs(revolvers) do
		if string.find(name, part, 1, true) ~= nil then
			return nil
		end
	end
	return pouchOf(player, weapon)
end

local function magazine(player, kind)
	if not ammo.on then
		return tap(player, 'off on this server')
	end
	local weapon = gunOf(player)
	if weapon == nil then
		ammo.ignored = ammo.ignored + 1
		ammo.last = player.name .. ': no gun in hand'
		return
	end
	local capacity, why = capacityOf(weapon, player)
	if capacity == nil then
		return tap(player, weapon.name .. ': ' .. why)
	end
	local loaded, spare = weapon.primaryAmmo, spareOf(player, weapon)
	local open = noChamber(weapon)
	local own, size = magazinesOf(player, weapon, capacity), open and capacity or capacity - 1
	local mags = own ~= nil and MagazineRounds.Fit(own.mags, spare, size) or nil
	if kind == 'out' then
		local kept = (loaded > 0 and not open and capacity > 1) and 1 or 0 -- (a launcher's one round comes out with its 'out', #39)
		weapon.primaryAmmo = kept
		noteLoaded(weapon)
		setSpare(player, weapon, spare + loaded - kept)
		if mags ~= nil then
			MagazineRounds.Back(mags, loaded - kept)
			own.mags = mags
		end
		ammo.outAt[player.id] = SharedUtils:GetTimeMS()
	else
		-- (a one-round weapon, a launcher or the M320 (#39), has no chamber apart from its load: from empty it takes its one round; the
		-- chamber's rule of one less gave it 0, and its 'in' was dropped without a word)
		local full = (loaded > 0 or open or capacity <= 1) and capacity or capacity - 1
		local take = math.min(full - loaded, spare)
		if mags ~= nil then
			-- (the fullest magazine, whatever it holds; with no 'out' before it, a held reload, the one in the gun goes back first)
			local kept = (loaded > 0 and not open) and 1 or 0
			MagazineRounds.Back(mags, loaded - kept)
			take = kept + MagazineRounds.Take(mags) - loaded
		end
		if take <= 0 then
			ammo.ignored = ammo.ignored + 1
			ammo.last = string.format('%s: %s, %s already %d/%d', player.name, kind, weapon.name, loaded, spare)
			return
		end
		weapon.primaryAmmo = loaded + take
		noteLoaded(weapon)
		setSpare(player, weapon, spare - take)
		if mags ~= nil then
			own.mags = mags
		end
	end
	ammo.applied = ammo.applied + 1
	ammo.last = string.format('%s: %s, %s %d/%d -> %d/%d (holds %d%s)', player.name, kind, weapon.name, loaded, spare, weapon.primaryAmmo,
		spareOf(player, weapon), capacity, pouchOf(player, weapon) and ', pouch' or '')
	NetEvents:SendTo('bfvr:sync:ammo:set', player, kind, weapon.primaryAmmo, spareOf(player, weapon))
end

-- One shell pushed into a tube shotgun's loading port: one more in the gun, one less spare, never past the tube (the gun's capacity).
local function shell(player)
	if not ammo.on then
		return tap(player, 'off on this server')
	end
	local weapon = gunOf(player)
	if weapon == nil then
		ammo.ignored = ammo.ignored + 1
		ammo.last = player.name .. ': shell, no gun in hand'
		return
	end
	if not tubeGun(weapon) then
		ammo.ignored = ammo.ignored + 1
		ammo.last = player.name .. ': shell, ' .. weapon.name .. ' is not a tube shotgun'
		return
	end
	local capacity, why = capacityOf(weapon, player)
	if capacity == nil then
		return tap(player, weapon.name .. ': ' .. why)
	end
	local loaded, spare = weapon.primaryAmmo, spareOf(player, weapon)
	if loaded >= capacity or spare < 1 then
		ammo.ignored = ammo.ignored + 1
		ammo.last = string.format('%s: shell, %s %s (%d/%d, holds %d)', player.name, weapon.name, loaded >= capacity and 'full' or 'no shells left',
			loaded, spare, capacity)
		return
	end
	weapon.primaryAmmo = loaded + 1
	noteLoaded(weapon)
	setSpare(player, weapon, spare - 1)
	ammo.applied = ammo.applied + 1
	ammo.last = string.format('%s: shell, %s %d/%d -> %d/%d (holds %d%s)', player.name, weapon.name, loaded, spare, weapon.primaryAmmo,
		spareOf(player, weapon), capacity, pouchOf(player, weapon) and ', pouch' or '')
	NetEvents:SendTo('bfvr:sync:ammo:set', player, 'shell', weapon.primaryAmmo, spareOf(player, weapon))
end

-- The grenade launcher under the rifle (M320, GP-30; issue #39): a round in ('glin') or out ('glout') by hand, whichever gun is in the hands (an 'in'
-- would fill the rifle's magazine while the rifle is current). It is the weapon in slot 2 by the name of slot 0's rifle (#78): the names looked for before,
-- 'm320' and 'gp30', are the launcher's on its own, which is a gun in the hands.
local function underbarrelOf(player)
	local soldier = player.soldier
	if soldier == nil or not soldier.isAlive or soldier.weaponsComponent == nil then
		return nil
	end
	local rifle, launcher = soldier.weaponsComponent.weapons[1], soldier.weaponsComponent.weapons[3]
	if rifle == nil or launcher == nil or (rifle.name or '') == '' or launcher.name ~= rifle.name then
		return nil
	end
	return launcher
end

local function underbarrel(player, kind)
	if not ammo.on then
		ammo.ignored = ammo.ignored + 1
		ammo.last = player.name .. ': ' .. kind .. ', off on this server'
		return
	end
	local weapon = underbarrelOf(player)
	if weapon == nil then
		ammo.ignored = ammo.ignored + 1
		ammo.last = player.name .. ': ' .. kind .. ', no grenade launcher carried'
		return
	end
	local loaded, spare = weapon.primaryAmmo, spareOf(player, weapon)
	-- (the M26 holds a magazine: out leaves what's in its chamber, 0 or 1 as the hand's count has it; in brings five, or what's left)
	local step = kind == 'glin' and 1 or -1
	if kind == 'glmagin' then
		step = math.max(0, math.min(5, 6 - loaded, spare)) -- (5 and one in the chamber; its data's magazineCapacity says 1)
	elseif kind == 'glmagout0' or kind == 'glmagout1' then
		step = math.min(0, (kind == 'glmagout1' and 1 or 0) - loaded)
	end
	if step == 0 or kind == 'glin' and (loaded >= 1 or spare < 1) or kind == 'glout' and loaded < 1 then
		ammo.ignored = ammo.ignored + 1
		ammo.last = string.format('%s: %s, %s already %d/%d', player.name, kind, weapon.name, loaded, spare)
		return
	end
	weapon.primaryAmmo = loaded + step
	noteLoaded(weapon)
	setSpare(player, weapon, spare - step)
	ammo.applied = ammo.applied + 1
	ammo.last = string.format('%s: %s, %s %d/%d -> %d/%d', player.name, kind, weapon.name, loaded, spare, weapon.primaryAmmo, spareOf(player, weapon))
end

-- A magazine by hand ('out', 'in') or X held ('reload') from a VR player: at once, or when its wait is over.
local function wanted(player, kind)
	local now, due = SharedUtils:GetTimeMS(), 0
	if kind == 'in' and ammo.outAt[player.id] ~= nil then
		due = ammo.outAt[player.id] + ammo.minSwap * 1000
	elseif kind == 'reload' then
		-- (X held: the game's own reload when the gun's spare rounds are its own; from the pouch after the game's reload time)
		local weapon = gunOf(player)
		if weapon == nil or pouchOf(player, weapon) == nil then
			return
		end
		due = now + reloadTimeOf(weapon, weapon.primaryAmmo > 0) * 1000
		kind = 'in'
	end
	if due > now then
		-- (with the gun it's for: a switch before it falls due cancels it, #42; it filled whichever gun was current then)
		local weapon = gunOf(player)
		table.insert(ammo.pending, { id = player.id, kind = kind, due = due, gun = weapon ~= nil and weapon.name or nil })
		return
	end
	magazine(player, kind)
end

NetEvents:Subscribe('bfvr:sync:ammo', function(player, kind)
	if kind == 'out' or kind == 'in' or kind == 'reload' then
		wanted(player, kind)
	elseif kind == 'shell' then
		shell(player)
	elseif kind == 'glin' or kind == 'glout' or kind == 'glmagin' or kind == 'glmagout0' or kind == 'glmagout1' then
		underbarrel(player, kind)
	end
end)

-- A VR player's attachments' part in their gun's recoil (gunmods.lua), looked at 4 times a second and told when it changes.
ammo.modsTold = {} -- [player.id] = 'size side'
local function modifiersOf(weapon)
	local list = {}
	for _, m in ipairs(GunSwayData(WeaponFiringData(weapon.weaponFiring.data).weaponSway).modifiers) do
		if m.unlockAsset ~= nil then
			list[#list + 1] = { name = string.match(UnlockAsset(m.unlockAsset).name or '?', '([^/]+)$') or '?', supported = m.onlyInSupportedShooting,
				light = m.onlyOnWeaponLightEnabled, mag = m.standNoZoomModifier.recoilMagnitudeMod, side = m.standNoZoomModifier.recoilAngleMod }
		end
	end
	return list
end
local function fittedOn(player, weapon)
	local set = {}
	local given = ammo.given[player.id]
	if given ~= nil and given.gun == weapon.name then
		for _, name in ipairs(given.parts or {}) do
			set[string.match(name, '([^/]+)$') or '?'] = true
		end
		return set
	end
	local slot = player.soldier.weaponsComponent.currentWeaponSlot + 1
	local own = player.weapons[slot]
	if own == nil or SoldierWeaponUnlockAsset(own).weapon == nil or SoldierWeaponUnlockAsset(own).weapon.name ~= weapon.name then
		return set -- (a gun picked up: its parts can't be read; one of the loadout's own kind counts as the loadout's)
	end
	local unlocks = player.weaponUnlocks[slot]
	for i = 1, unlocks ~= nil and #unlocks or 0 do
		if unlocks[i] ~= nil then
			set[string.match(UnlockAsset(unlocks[i]).name or '?', '([^/]+)$') or '?'] = true
		end
	end
	return set
end
local modsDue = 0
local function stepGunMods(deltaTime)
	modsDue = modsDue - deltaTime
	if modsDue > 0 then
		return
	end
	modsDue = 0.25
	for _, player in pairs(PlayerManager:GetPlayers()) do
		local weapon = isVr(player) and gunOf(player) or nil
		if weapon ~= nil then
			local ok, mag, side, names = pcall(function()
				return GunMods.Factors(modifiersOf(weapon), fittedOn(player, weapon))
			end)
			if not ok then -- (a launcher or a knife has no sway data)
				mag, side, names = 1, 1, {}
			end
			local text = string.format('%.3f %.3f', mag, side)
			if ammo.modsTold[player.id] ~= text then
				ammo.modsTold[player.id] = text
				ammo.modsLast = player.name .. ': ' .. weapon.name .. ' recoil x' .. text .. ' (' .. table.concat(names, ', ') .. ')'
				NetEvents:SendTo('bfvr:sync:gunmods', player, mag, side)
			end
		end
	end
end

-- The pouches, 4 times a second: a VR player's magazine guns (the first two slots, magazines of 2 rounds or more) keep their spare rounds
-- here; anyone else's go back into their guns.
local EmptySwitch = require('__shared/emptyswitch')

local function stepPouches()
	local keep, seenKeep = {}, {}
	for _, player in pairs(PlayerManager:GetPlayers()) do
		local soldier = player.soldier
		local old = ammo.pouches[player.id]
		local oldSeen = ammo.mostSeen[player.id]
		if soldier ~= nil and soldier.isAlive and soldier.weaponsComponent ~= nil then
			local mine, seenMine = {}, {}
			local vr = ammo.on and ammo.pouch and pouchKept(player, old)
			EmptySwitch.Sweep(soldier.weaponsComponent.weapons) -- (#106: a mod loaded mid-round: the carried guns' switch on empty off)
			local wasDown = ammo.downAt[player.id] ~= nil
			local revived, back = false, { 0, 0 } -- (told to the client: lives.lua)
			if wasDown and ammo.reviveNext[player.id] then
				ammo.reviveNext[player.id] = nil
				pcall(ammo.giveGun, player, ammo.lastGive[player.id])
				local handed = gunOf(player)
				if handed ~= nil then
					handed.primaryAmmo, handed.secondaryAmmo = 0, 0
				end
			end
			local kit = ammo.kits[player.id] or {}
			ammo.kits[player.id] = kit
			for slot = 1, 2 do
				local weapon = soldier.weaponsComponent.weapons[slot]
				if weapon ~= nil then
					local p = old ~= nil and old[weapon.instanceId] or nil
					-- A revive: the game hands the soldier new guns with no spare rounds (the rifle 30/94 went down, came back 0/0 three seconds
					-- later, the headset 2026-12-21; the AKS-74u with 187 in the pouch came back 7/0 and the M1911 9/0, the Metro test 2026-12-22),
					-- so the pouch kept by the old guns matched nothing. Up from down, a gun in the slot it had, by the same name and with no spare
					-- rounds (a respawn's kit always comes with its spares): the old one's pouch goes into it, its magazine the fuller of the two.
					-- (Till 0.2.26 only a gun with nothing loaded either: the 7 the game gave kept the pouch out, and every magazine at the belly
					-- after that revive was "no rounds left".)
					local was = kit[slot]
					if p == nil and wasDown and vr and was ~= nil and was.name == weapon.name and weapon.secondaryAmmo == 0 then
						p = was.p
						weapon.primaryAmmo = math.max(weapon.primaryAmmo, was.loaded)
						noteLoaded(weapon)
						ammo.carried = ammo.carried + 1
						revived, back[slot] = true, weapon.primaryAmmo
						ammo.last = string.format('%s: revived, %s carried over: %d loaded, %d in the pouch', player.name, weapon.name, was.loaded,
							p.rounds)
					end
					local seen = oldSeen ~= nil and oldSeen[weapon.instanceId] or nil
					seenMine[weapon.instanceId] = (seen ~= nil and seen > weapon.primaryAmmo) and seen or weapon.primaryAmmo
					seenKeep[player.id] = seenMine
					ammo.mostSeen[player.id] = seenMine
					local capacity = capacityOf(weapon, player)
					if vr and capacity ~= nil and capacity >= 2 then
						if p == nil then
							p = { rounds = 0, cap = weapon.secondaryAmmo }
						end
						if weapon.secondaryAmmo > 0 then
							p.rounds = math.min(p.rounds + weapon.secondaryAmmo, math.max(p.cap, p.rounds))
							weapon.secondaryAmmo = 0
						end
						-- The game's own reload landed anyway (rounds came in between two steps, or a reload begun before the pouch): the
						-- rounds it put in go back to the pouch, the gun as it was. Only the hand reloads a VR player's gun (#94).
						local was = ammo.loadedWas[weapon.instanceId]
						if was ~= nil and weapon.primaryAmmo > was then
							local gain = weapon.primaryAmmo - was
							p.rounds = p.rounds + gain
							weapon.primaryAmmo = was
							ammo.undone = ammo.undone + 1
							ammo.last = string.format('%s: the game reloaded %s by itself (+%d): undone, back in the pouch', player.name,
								weapon.name, gain)
						end
						noteLoaded(weapon)
						mine[weapon.instanceId] = p
						kit[slot] = { name = weapon.name, p = p, loaded = weapon.primaryAmmo }
					elseif p ~= nil then
						weapon.secondaryAmmo = weapon.secondaryAmmo + p.rounds
						ammo.loadedWas[weapon.instanceId] = nil
					end
				end
			end
			if next(mine) ~= nil then
				keep[player.id] = mine
			end
			if wasDown then
				NetEvents:SendTo('bfvr:sync:life', player, revived, back[1], back[2])
			end
			ammo.downAt[player.id] = nil
		elseif old ~= nil then
			-- Down (no living soldier): the pouch is kept for a revive, as the game keeps a revived soldier's guns and rounds. Dropped here it
			-- came back empty: the rifle 0 spare after a revive and nothing for the hand to take (the headset, 2026-12-21). A respawn's guns are
			-- new instances, so whatever is kept doesn't match them and goes at the next living step; kept at most a minute.
			local now = SharedUtils:GetTimeMS() / 1000
			local since = ammo.downAt[player.id] or now
			ammo.downAt[player.id] = since
			if now - since < 60 then
				keep[player.id] = old
				seenKeep[player.id] = oldSeen
			end
		end
	end
	for id, _ in pairs(ammo.downAt) do
		if keep[id] == nil then
			ammo.downAt[id] = nil
		end
	end
	for id, _ in pairs(ammo.kits) do
		if keep[id] == nil and ammo.downAt[id] == nil then
			ammo.kits[id] = nil -- (gone or down too long: a respawn's kit is its own)
		end
	end
	ammo.pouches = keep
	ammo.mostSeen = seenKeep
	local loadedKeep = {} -- (only the pouched guns' loaded rounds are kept: a gun gone leaves nothing)
	for _, mine in pairs(keep) do
		for id, _ in pairs(mine) do
			loadedKeep[id] = ammo.loadedWas[id]
		end
	end
	ammo.loadedWas = loadedKeep
	-- Each VR player told their gun in hand's spare rounds (the pouch, or the gun's own count) and its magazine's size when either
	-- changes: the VR mod's belly gives a magazine only while there are rounds for one (it can't read the server's counts itself).
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if isVr(player) then
			local weapon = gunOf(player)
			local spare, capacity, straight = -1, -1, false
			if weapon ~= nil then
				spare = spareOf(player, weapon)
				capacity = capacityOf(weapon, player) or -1
				straight = straightPull(player, weapon)
			end
			local told = ammo.told[player.id]
			if told == nil or told.spare ~= spare or told.capacity ~= capacity or told.straight ~= straight then
				ammo.told[player.id] = { spare = spare, capacity = capacity, straight = straight }
				NetEvents:SendTo('bfvr:sync:spare', player, spare, capacity, straight)
			end
		end
	end
end

-- The pouches every frame, before the simulation (#94): 4 times a second left an ammo box's or a kit's rounds in the gun's own spare count
-- for up to 250 ms, and the game reloads an empty gun the moment it has spare rounds.
Events:Subscribe('UpdateManager:Update', function(deltaTime, updatePass)
	if updatePass == UpdatePass.UpdatePass_PreSim then
		stepPouches()
		stepGunMods(deltaTime)
		-- (#130) bots keep the game's reload of a dry gun: pressed for them while it's off (a flat player's own client Lua does theirs)
		local now = SharedUtils:GetTimeMS()
		for _, player in pairs(PlayerManager:GetPlayers()) do
			if player.onlineId == 0 then
				AutoReload.Pulse(player, now)
			end
		end
	end
end)

Events:Subscribe('Engine:Update', function(deltaTime)
	if #ammo.pending == 0 then
		return
	end
	local now, waiting = SharedUtils:GetTimeMS(), {}
	for _, p in ipairs(ammo.pending) do
		if p.due <= now then
			local player = PlayerManager:GetPlayerById(p.id)
			if player ~= nil then
				local weapon = gunOf(player)
				local current = weapon ~= nil and weapon.name or nil
				if p.gun ~= nil and current ~= p.gun then
					ammo.cancelled = ammo.cancelled + 1
					ammo.last = string.format('%s: %s for %s cancelled (%s in the hands now)', player.name, p.kind, p.gun, current or 'nothing')
				else
					magazine(player, p.kind)
				end
			end
		else
			table.insert(waiting, p)
		end
	end
	ammo.pending = waiting
end)

Events:Subscribe('Player:Left', function(player)
	ammo.outAt[player.id] = nil
	ammo.vrAt[player.id] = nil
	ammo.forceVr[player.id] = nil
	ammo.pouches[player.id] = nil
	ammo.told[player.id] = nil
	ammo.given[player.id] = nil
	ammo.modsTold[player.id] = nil
end)
Events:Subscribe('Player:Respawn', function(player)
	ammo.modsTold[player.id] = nil -- (told again: a client that loaded anew has none)
	ammo.given[player.id] = nil -- (the new life has the loadout's guns, not what 'give' fitted)
end)

-- ---- VR_Stand (test body; docs/VU-LUA.md "Answered 2026-12-01") ----

local mirrorKit = { due = 0, key = nil, copies = 0, skipped = 0, last = 'none', missing = {} } -- (its weapons, stepMirrorKit below)

local stand = { input = nil, yaw = nil, spawns = 0, error = nil }

local function firstHuman()
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if player.soldier ~= nil and player.input ~= nil and string.sub(player.name, 1, 4) ~= 'BOT_' and player.name ~= STAND then
			return player
		end
	end
	return nil
end

local function asset(path, cast)
	local container = ResourceManager:SearchForDataContainer(path)
	if container == nil then
		error('not loaded: ' .. path)
	end
	return cast(container)
end

local function spawnStand(distance, who)
	local human = who or firstHuman()
	if human == nil then
		return 'no living human'
	end
	local player = PlayerManager:GetPlayerByName(STAND)
	if player == nil then
		-- (stand.enemy: on the other team, so a shot hurts it: the hit-box test, issue #9)
		local team = human.teamId
		if stand.enemy then
			team = human.teamId == TeamId.Team1 and TeamId.Team2 or TeamId.Team1
		end
		player = PlayerManager:CreatePlayer(STAND, team, stand.enemy and SquadId.SquadNone or human.squadId)
		if player == nil then
			return 'CreatePlayer refused'
		end
		stand.input = EntryInput()
		stand.input.deltaTime = 1.0 / SharedUtils:GetTickrate()
		stand.input.flags = EntryInputFlags.AuthoritativeAiming
		player.input = stand.input
	end
	local us = player.teamId == TeamId.Team1 -- (its own team's kit and look)
	local yaw = human.input.authoritativeAimingYaw
	local fwd = yawForward(yaw)
	local feet = human.soldier.worldTransform.trans
	-- (aside: metres to the human's left, so their own first-person gun on the right doesn't cover it)
	local aside = stand.aside or 0
	local at = Vec3(feet.x + fwd.x * distance + fwd.z * aside, feet.y, feet.z + fwd.z * distance - fwd.x * aside)
	local tc, ts = math.cos(math.rad(stand.turn or 0)), math.sin(math.rad(stand.turn or 0))
	local back = Vec3(-fwd.x * tc - fwd.z * ts, 0, fwd.x * ts - fwd.z * tc)
	local transform = LinearTransform(Vec3(back.z, 0, -back.x), Vec3(0, 1, 0), back, at)
	stand.yaw = yaw + math.pi - math.rad(stand.turn or 0) -- (turn: degrees from facing the human, the transform's and the aim's alike, 90 side on to judge a held thing's pitch)
	if player.soldier ~= nil then
		player.soldier:SetTransform(transform)
		return string.format('moved %.1f m in front of %s', distance, human.name)
	end
	local look = asset(us and 'Persistence/Unlocks/Soldiers/Visual/MP/Us/MP_US_Assault_Appearance01'
		or 'Persistence/Unlocks/Soldiers/Visual/MP/RU/MP_RU_Assault_Appearance01', UnlockAsset)
	player:SelectUnlockAssets(asset(us and 'Gameplay/Kits/USAssault' or 'Gameplay/Kits/RUAssault', VeniceSoldierCustomizationAsset), { look })
	player.selectedKit = asset('Characters/Soldiers/MpSoldier', SoldierBlueprint)
	local soldier = player:CreateSoldier(player.selectedKit, transform)
	if soldier == nil then
		return 'CreateSoldier failed'
	end
	-- (as fun-bots sets it for its bots: without it the stand-in took no damage, 12 rounds to the head, issue #9)
	soldier.maxHealth = 100
	player:SpawnSoldierAt(soldier, transform, CharacterPoseType.CharacterPoseType_Stand)
	local gun = UnlockWeaponAndSlot()
	gun.slot = WeaponSlot.WeaponSlot_0
	gun.weapon = asset(us and 'Weapons/M16A4/U_M16A4' or 'Weapons/AK74M/U_AK74M', SoldierWeaponUnlockAsset)
	local kit = CustomizeSoldierData()
	kit.activeSlot = WeaponSlot.WeaponSlot_0
	kit.removeAllExistingWeapons = true
	kit.weapons:add(gun)
	if player.soldier ~= nil then
		player.soldier:ApplyCustomization(kit)
	end
	stand.spawns = stand.spawns + 1
	return string.format('spawned %.1f m in front of %s', distance, human.name)
end

local function removeStand()
	local player = PlayerManager:GetPlayerByName(STAND)
	if player ~= nil then
		if player.soldier ~= nil then
			player.soldier:Kill()
		end
		PlayerManager:DeletePlayer(player)
	end
	stand.input = nil
end

-- The stand-in's body doing what the mirrored player's does ('mirror me'; mirrorbody.lua has the walk). Whether the server sees a human's buttons
-- (jump, sprint, fire, aim) is counted: 'mirror body' says how many steps each was down.
local MirrorBody = require('mirrorbody')
local COPY_BUTTONS = { 'EIAJump', 'EIASprint', 'EIAFire', 'EIAZoom' }
local copy = { body = nil, who = nil, how = nil, metres = nil, fire = true, button = true, toldTo = nil, told = 0, pose = nil, down = {}, again = 0, lives = 0, steps = 0, yawOff = 0, error = nil }

local function placeCopy()
	local beside = copy.how == 'beside'
	stand.aside, stand.enemy, stand.turn = beside and 1.2 or 0, false, beside and 180 or 0
	return spawnStand(copy.metres, PlayerManager:GetPlayerByName(copy.who))
end

local function startCopy(human, how, metres)
	stand.move, stand.pitch, stand.driveFor = 'still', 0, nil
	copy.who, copy.how, copy.metres = human.name, how, math.max(1, math.min(100, metres or (how == 'beside' and 2 or 4)))
	copy.rose, copy.wasY = 0, nil
	copy.pose, copy.down, copy.again, copy.lives, copy.steps, copy.yawOff, copy.error, copy.wasDead = nil, {}, 0, 0, 0, 0, nil, false
	if human.soldier == nil or not human.soldier.isAlive then
		copy.wasDead, copy.body = true, MirrorBody.New(how == 'beside' and 0 or math.pi)
		return 'waits for the spawn of ' .. human.name
	end
	local said = placeCopy()
	local player = PlayerManager:GetPlayerByName(STAND)
	copy.body = (player ~= nil and player.soldier ~= nil) and MirrorBody.New(how == 'beside' and 0 or math.pi) or nil
	return said
end

local function stillCopy()
	if stand.input == nil then
		return -- (not spawned yet)
	end
	stand.input:SetLevel(EntryInputActionEnum.EIAThrottle, 0)
	stand.input:SetLevel(EntryInputActionEnum.EIAStrafe, 0)
	for _, name in ipairs(COPY_BUTTONS) do
		stand.input:SetLevel(EntryInputActionEnum[name], 0)
	end
end

local function stopCopy(remove)
	if copy.body == nil then
		return
	end
	copy.body = nil
	pcall(stillCopy)
	if remove then
		removeStand()
	end
end

-- Its shots are copied only while its player is the one human here: with others on, a second gun at their side would be an advantage (SAFETY.md rule 4).
local function aloneHere()
	local n = 0
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if player.onlineId ~= 0 and player.name ~= STAND then
			n = n + 1
		end
	end
	return n <= 1
end

-- The engine steps no player without a connection: until their soldier is stepped by hand each tick, their EntryInput does nothing at all (no walk, turn, jump
-- or shot; fun-bots does the same for its bots). Bench, 2026-12-27: 0.00 m without it, 11 m in 3 s with it (docs/TOGETHER.md, "The stand-in's body").
Events:Subscribe('UpdateManager:Update', function(deltaTime, pass)
	if pass ~= UpdatePass.UpdatePass_PostFrame or stand.input == nil then
		return
	end
	local player = PlayerManager:GetPlayerByName(STAND)
	if player ~= nil and player.soldier ~= nil then
		player.soldier:SingleStepEntry(player.controlledEntryId)
	end
end)

local function stepCopy(deltaTime)
	local from, to = PlayerManager:GetPlayerByName(copy.who), PlayerManager:GetPlayerByName(STAND)
	if from == nil then
		stopCopy(true) -- (they left)
		mirror = nil
		return
	end
	if from.soldier == nil or not from.soldier.isAlive or from.input == nil then
		copy.wasDead = true
		stillCopy()
		return
	end
	if from.attachedControllable ~= nil then
		stillCopy() -- (they ride: the copy waits; out again far off, the path starts anew)
		return
	end
	-- (a new life of theirs, or the copy shot dead: in front of them again 1.5 s later)
	if copy.wasDead or to == nil or to.soldier == nil or not to.soldier.isAlive then
		stillCopy()
		copy.again = copy.again + deltaTime
		if copy.again > 1.5 then
			copy.again, copy.wasDead, copy.pose = 0, false, nil
			placeCopy()
			copy.body = MirrorBody.New(copy.body.turn)
			mirrorKit.key = nil -- (a new soldier has the spawn's own rifle: the kit copied again)
			copy.lives = copy.lives + 1
		end
		return
	end
	copy.again = 0
	local a, b, input = from.soldier.worldTransform.trans, to.soldier.worldTransform.trans, stand.input
	local yaw, throttle, strafe = MirrorBody.Step(copy.body, deltaTime, { x = a.x, z = a.z, yaw = from.input.authoritativeAimingYaw }, { x = b.x, z = b.z })
	stand.yaw = yaw
	input.authoritativeAimingYaw, input.authoritativeAimingPitch = yaw, from.input.authoritativeAimingPitch
	input:SetLevel(EntryInputActionEnum.EIAThrottle, throttle)
	input:SetLevel(EntryInputActionEnum.EIAStrafe, strafe)
	-- (apart from the walk: a button or a pose the server won't tell mustn't stop the rest)
	local ok, err = pcall(function()
		for _, name in ipairs(COPY_BUTTONS) do
			local level = from.input:GetLevel(EntryInputActionEnum[name])
			if level > 0 then
				copy.down[name] = (copy.down[name] or 0) + 1
			end
			input:SetLevel(EntryInputActionEnum[name], (name == 'EIAFire' and level > 0 and not (copy.fire and aloneHere())) and 0 or level)
		end
		if from.soldier.pose ~= copy.pose then
			copy.pose = from.soldier.pose
			to.soldier:SetPose(copy.pose, true, true)
		end
	end)
	if not ok then
		copy.error = 'buttons or pose: ' .. tostring(err)
	end
	copy.rose, copy.wasY = math.max(copy.rose or 0, b.y - (copy.wasY or b.y)), b.y
	-- (whether the drawn body really turns with its aim, for 'mirror body')
	local ahead = to.soldier.worldTransform.forward
	copy.yawOff = math.deg(MirrorBody.Off(yaw, math.atan(-ahead.x, ahead.z)))
	copy.steps = copy.steps + 1
end

-- The mirror of one player whole: their poses and weapons on the stand-in, and its body theirs. Answers what happened; copy.body is nil if it didn't.
local function mirrorWhole(player, how, metres)
	local ok, result = pcall(startCopy, player, how, metres)
	if not ok or copy.body == nil then
		copy.body, mirror = nil, nil
		return ok and result or ('error ' .. tostring(result))
	end
	mirror = player.name
	mirrorKit.key, mirrorKit.missing, mirrorKit.fromLoadout, mirrorKit.skipped, mirrorKit.copies, mirrorKit.bare = nil, {}, 0, 0, 0, false
	return result
end

-- The headset's button (src/copybutton.h's states): 0 off, 1 face to face, 2 side by side, 3 waiting for their spawn, 4 somebody else's, 5 the host has it off.
local function copyState(player)
	if copy.body == nil or copy.who ~= player.name then
		return 0
	end
	local to = PlayerManager:GetPlayerByName(STAND)
	if copy.wasDead or to == nil or to.soldier == nil then
		return 3
	end
	return copy.how == 'beside' and 2 or 1
end
local function tellCopy(player, state)
	copy.toldTo, copy.told = player.name, state
	NetEvents:SendTo('bfvr:sync:copystate', player, state)
end
NetEvents:Subscribe('bfvr:sync:copyask', function(player)
	NetEvents:SendTo('bfvr:sync:copystate', player, copyState(player))
end)
NetEvents:Subscribe('bfvr:sync:copy', function(player, how, metres, fire)
	if not copy.button then
		NetEvents:SendTo('bfvr:sync:copystate', player, 5)
		return
	end
	if copy.body ~= nil and copy.who ~= player.name and PlayerManager:GetPlayerByName(copy.who) ~= nil then
		NetEvents:SendTo('bfvr:sync:copystate', player, 4)
		return
	end
	if how == 1 or how == 2 then
		copy.fire = fire ~= false
		mirrorWhole(player, how == 2 and 'beside' or 'facing', finite(metres) and metres or nil)
	elseif copy.body ~= nil then
		stopCopy(true)
		mirror = nil
	end
	tellCopy(player, copyState(player))
end)
-- (told again whenever it changes: spawned, stopped over RCON, its player down)
local function stepTellCopy()
	local name = copy.toldTo or (copy.body ~= nil and copy.who or nil)
	local player = name ~= nil and PlayerManager:GetPlayerByName(name) or nil
	if player == nil then
		copy.toldTo, copy.told = nil, 0
		return
	end
	local state = copyState(player)
	if state ~= copy.told then
		tellCopy(player, state)
	end
	if copy.body ~= nil and copy.who ~= name then
		copy.toldTo, copy.told = copy.who, -1 -- (RCON gave it to another: theirs is told from now on)
	end
end

local function copyReport()
	if copy.body == nil then
		return 'the copy\'s body: off (mirror me)' .. (copy.error and ('; ' .. copy.error) or '')
	end
	local buttons = {}
	for _, name in ipairs(COPY_BUTTONS) do
		buttons[#buttons + 1] = string.format('%s %d', string.lower(string.sub(name, 4)), copy.down[name] or 0)
	end
	-- (its own gun's rounds: whether it really shoots; its height: whether it really jumps)
	local to = PlayerManager:GetPlayerByName(STAND)
	local body = to ~= nil and to.soldier or nil
	local you = PlayerManager:GetPlayerByName(copy.who)
	local health = you ~= nil and you.soldier ~= nil and you.soldier.health or 0 -- (it faces you and shoots when you do)
	local gun = body ~= nil and body.weaponsComponent ~= nil and body.weaponsComponent.currentWeapon or nil
	return string.format('the copy\'s body: %s, %s; %d steps, %.2f m off your path, %.0f degrees off its aim, path begun again %d times, spawned again %d times; ' ..
		'steps each button was down: %s; its gun has %s rounds, pose %s, highest step up %.2f m; your health %.0f; fire %s%s', copy.who, copy.how, copy.steps, copy.body.off, copy.yawOff, copy.body.restarts, copy.lives,
		table.concat(buttons, ', '), gun ~= nil and tostring(gun.primaryAmmo) or '?', body ~= nil and tostring(body.pose) or '?', copy.rose or 0, health, copy.fire and 'copied' or 'held', copy.error and ('; ' .. copy.error) or '')
end

-- The VR directory (docs/MULTIPLAYER.md, server/vr-directory.ps1): while set, a heartbeat every 30 s says the server is up: its GUID,
-- name, map, mode, players, VR players, the mod's version, open or by invite. No password, no address. Set over RCON by
-- server/vu-server.ps1 directory from a file in the instance's Admin folder; the host's token is never answered back.
local MOD_VERSION = '0.2.49' -- in step with mod.json (0.2.49: swaytest says the mark the game's data holds, #126; 0.2.48: bfvr.sync guid, #69; 0.2.47: bfvr.sync kits, #23; 0.2.46: the others' elbows hang as arms do; 0.2.45: 'mirror me' and the headset's button for it, the stand-in's body copying a player's; 0.2.44: a VR player's free right hand, the magazine in the hand, the gun in the hand after a spawn or a switch and the pose rate up close, #21; 0.2.43: suppression and recoil each set for the server, what they do and what is seen; 0.2.42: a VR player's shots go where the gun points, #167; 0.2.41: a vehicle got into by the hand, #165; 0.2.40: no game data held past a level's end, #139; 0.2.39: a seated VR player's head, #24; 0.2.38: the M26's magazine by hand, #78; 0.2.37: the attachments' part in the recoil told to the VR mod, #78, bfvr.sync bothits, #125; 0.2.36: the launcher under a rifle told whatever is in the hands, bfvr.sync kit, #78; 0.2.35: the radio beacon let go of by hand stands beside a wall, #97; 0.2.34: a revive's guns told as the ones that went down, #72; 0.2.33: the client tells which weapon each slot holds, #72; 0.2.32: each magazine keeps its own rounds, #72; 0.2.2: bfvr.sync status for the launcher's Host page; 0.2.3: the client tells the round's objectives; 0.2.4: the fingers, #21; 0.2.5: a shell at a time, #38; 0.2.6: launchers and the M320's rounds, #39; 0.2.7: others' poses shown by snapshot interpolation; 0.2.8: the aim's pitch, flag 32, and the calm; 0.2.9: posing in several passes fixed, the pose stores probed, #66; 0.2.10: the poses tagged for the VR mod to keep through the animation, #66; 0.2.11: the gun on the sling (flag 64), the torso calmed, the server's recoil multiplier; 0.2.14: the points switch and bring, #68; 0.2.15: the mirror's kit, the weapon in the left hand, flag 128; 0.2.16: the mirror's attachments; 0.2.17: the left hand seated on the gun; 0.2.18: the held thing turned as the controller is, flags 256 and 512; 0.2.19: the objectives told again every 10 s, the flags' state right, the game's own objective icons off the HUD for a VR player who has them at the brow; 0.2.20: a VR player's own hits, kills and points told to them, #100; 0.2.21: the knife shown as the game's hand holds it, #119; 0.2.22: the game's screens told, #102; 0.2.23: a pending reload cancelled by a gun switch, #42; 0.2.24: the points' reason told, #104; 0.2.25: bfvr.sync bothealth, #125; 0.2.26: Rush's stations live only, teammates down told for a medic's revive marks; 0.2.27: a revive keeps the pouch when the game gives rounds back; 0.2.28: the game's own reload of an empty gun off for VR players, #130; 0.2.29: bfvr.sync suppression, a VR player's gun, #126; 0.2.30: the prompt told with the wrist panels off, a dropped kit taken by the hand, #23; 0.2.31: a Straight Pull Bolt told, #76)
local directory = { url = nil, guid = nil, token = nil, join = 'invite', name = '', due = 0, sent = 0, ok = 0, last = 'off' }

local function urlWord(text)
	local clean = string.gsub(tostring(text or ''), '[^%w%-_%.%(%) ]', '')
	clean = string.gsub(string.sub(clean, 1, 40), ' ', '%%20')
	return clean
end

local function vrCount()
	local now, n = SharedUtils:GetTimeMS(), 0
	for _, at in pairs(vrAt) do
		if now - at < 5000 then
			n = n + 1
		end
	end
	return n
end

-- Humans and bots apart: fun-bots' bots are players with no connection, onlineId 0. The launcher's list says "1 player, 11 bots", not 12.
local function headcount()
	local humans, bots = 0, 0
	for _, p in pairs(PlayerManager:GetPlayers()) do
		if p.onlineId == 0 then
			bots = bots + 1
		else
			humans = humans + 1
		end
	end
	return humans, bots
end

local function heartbeat()
	local okLevel, level = pcall(function() return SharedUtils:GetLevelName() end)
	local okMode, mode = pcall(function() return SharedUtils:GetCurrentGameMode() end)
	local map = okLevel and level and string.match(level, '([^/]+)$') or ''
	local humans, bots = headcount()
	local okMax, most = pcall(function() return RCON:SendCommand('vars.maxPlayers')[2] end)
	local url = string.format('%s/heartbeat?guid=%s&token=%s&name=%s&map=%s&mode=%s&players=%d&bots=%d&max=%s&vr=%d&version=%s&join=%s',
		directory.url, directory.guid, directory.token, urlWord(directory.name), urlWord(map), urlWord(okMode and mode or ''), humans, bots,
		okMax and urlWord(most) or '0', vrCount(), MOD_VERSION, directory.join)
	directory.sent = directory.sent + 1
	local ok = pcall(function()
		Net:GetHTTPAsync(url, function(response)
			local body = response ~= nil and response.body or nil
			directory.last = body ~= nil and string.sub(tostring(body), 1, 60) or 'no answer'
			if body == 'ok' then
				directory.ok = directory.ok + 1
			end
		end)
	end)
	if not ok then
		directory.last = 'Net:GetHTTPAsync failed on the server'
	end
end

-- ---- The mirror's kit: VR_Stand carries the mirrored player's weapons and holds the one in their hands (so the others' view of a VR
-- player's gun, pistol, knife or grenade can be checked on the stand-in; before, it always held its own M16A4) ----


-- A weapon's unlock from its name: 'Weapons/M16A4/M16A4' -> 'Weapons/M16A4/U_M16A4' (the give command's paths, server-grenade.md).
local function unlockOf(name)
	local dir, base = string.match(name or '', '^(.*)/([^/]+)$')
	if dir == nil then
		return nil
	end
	local container = ResourceManager:SearchForDataContainer(dir .. '/U_' .. base)
	return container ~= nil and SoldierWeaponUnlockAsset(container) or nil
end

-- A slot's attachments as the player's loadout fits them (VU's player.weaponUnlocks, one list per slot: the M16A4's EOTech, foregrip, heavy
-- barrel and camo on the bench, 2026-12-16; a gun given by RCON isn't in it). Kept in every copy, so a switch to the knife, a grenade or a
-- gadget and back doesn't strip them.
local function fittedOf(player, slot)
	local list, names = {}, {}
	pcall(function()
		local unlocks = player.weaponUnlocks[slot + 1]
		if unlocks == nil then
			return
		end
		for i = 1, #unlocks do
			local u = unlocks[i]
			if u ~= nil then
				local a = UnlockAsset(u)
				list[#list + 1] = a
				names[#names + 1] = string.match(a.name or '?', '([^/]+)$') or '?'
			end
		end
	end)
	return list, names
end

local function stepMirrorKit(deltaTime)
	mirrorKit.due = mirrorKit.due - deltaTime
	if mirror == nil or mirrorKit.due > 0 then
		return
	end
	mirrorKit.due = 0.2
	local from, stand = PlayerManager:GetPlayerByName(mirror), PlayerManager:GetPlayerByName(STAND)
	if from == nil or stand == nil or from.soldier == nil or stand.soldier == nil or not from.soldier.isAlive or not stand.soldier.isAlive or
		from.soldier.weaponsComponent == nil then
		mirrorKit.key = nil
		return
	end
	local wc = from.soldier.weaponsComponent
	local names = {}
	for slot = 0, 9 do
		local w = wc.weapons[slot + 1]
		if w ~= nil then
			local _, fitted = fittedOf(from, slot)
			names[#names + 1] = slot .. '=' .. (w.name or '?') .. (#fitted > 0 and ('+' .. table.concat(fitted, '+')) or '')
		end
	end
	local active = wc.currentWeaponSlot
	local key = table.concat(names, ' ') .. ' @' .. tostring(active)
	if key == mirrorKit.key then
		return
	end
	mirrorKit.key = key
	local ok, err = pcall(function()
		local kit = CustomizeSoldierData()
		kit.removeAllExistingWeapons = true
		kit.activeSlot = active
		local n, fittedN, heldFitted = 0, 0, {}
		for slot = 0, 9 do
			local w = wc.weapons[slot + 1]
			-- (the player's own loadout first: the knife's and gadgets' unlocks aren't named after the weapon, bench 2026-12-16)
			local unlock = nil
			if w ~= nil then
				local okOwn, own = pcall(function() return from.weapons[slot + 1] end)
				unlock = (okOwn and own ~= nil) and SoldierWeaponUnlockAsset(own) or unlockOf(w.name)
				if okOwn and own ~= nil then
					mirrorKit.fromLoadout = (mirrorKit.fromLoadout or 0) + 1
				end
			end
			if unlock ~= nil then
				local gun = UnlockWeaponAndSlot()
				gun.slot = WeaponSlot['WeaponSlot_' .. slot]
				gun.weapon = unlock
				local fitted, fittedNames = fittedOf(from, slot)
				if mirrorKit.bare then
					fitted, fittedNames = {}, {}
				end
				for _, a in ipairs(fitted) do
					gun.unlockAssets:add(a)
				end
				fittedN = fittedN + #fitted
				if slot == active then
					heldFitted = fittedNames
				end
				kit.weapons:add(gun)
				n = n + 1
			elseif w ~= nil then
				mirrorKit.skipped = mirrorKit.skipped + 1
				mirrorKit.missing[slot .. '=' .. tostring(w.name)] = true
			end
		end
		stand.soldier:ApplyCustomization(kit)
		local held = stand.soldier.weaponsComponent.currentWeapon
		mirrorKit.last = string.format('%d weapons with %d attachments, %s in slot %s, %s holds %s%s', n, fittedN, mirror, tostring(active), STAND,
			held and held.name or 'nothing', #heldFitted > 0 and (' with ' .. table.concat(heldFitted, ', ')) or '')
	end)
	mirrorKit.copies = mirrorKit.copies + 1
	if not ok then
		mirrorKit.last = 'failed: ' .. tostring(err) .. (mirrorKit.bare and '' or '; again without the attachments')
		if not mirrorKit.bare then
			-- (an unlock VU refuses on its gun: the weapons copied bare rather than the stand-in left on the last one; the verifier, 2026-12-16)
			mirrorKit.bare, mirrorKit.key = true, nil
		end
	end
end

Events:Subscribe('Engine:Update', function(deltaTime)
	stepMirrorKit(deltaTime)
	if directory.url == nil then
		return
	end
	directory.due = directory.due - deltaTime
	if directory.due <= 0 then
		directory.due = 30
		heartbeat()
	end
end)

-- That gun into the slot and in the hands ('bfvr.sync give': its words).
function ammo.giveGun(player, args)
	local slot = tonumber(args[4]) or 0
	local gun = UnlockWeaponAndSlot()
	gun.slot = WeaponSlot['WeaponSlot_' .. slot]
	gun.weapon = asset(args[3], SoldierWeaponUnlockAsset)
	local fitted = {}
	for i = 5, #args do
		gun.unlockAssets:add(asset(args[i], UnlockAsset))
		table.insert(fitted, args[i])
	end
	local kit = CustomizeSoldierData()
	kit.activeSlot = gun.slot
	kit.removeAllExistingWeapons = false
	kit.weapons:add(gun)
	player.soldier:ApplyCustomization(kit)
	local w = gunOf(player)
	if w ~= nil then
		ammo.given[player.id] = { gun = w.name, straight = string.find(table.concat(fitted, ' '), 'StraightPull', 1, true) ~= nil, parts = fitted }
	end
	return w and string.format('%s now holds %s %d/%d%s', player.name, w.name, w.primaryAmmo, w.secondaryAmmo,
		#fitted > 0 and (' with ' .. table.concat(fitted, ', ')) or '') or 'given, nothing in hand'
end

-- (a bench test, #160: where the human's rounds land. 'bfvr.sync shots on' installs nothing until asked; 'shots' reads them, 'shots off' stops keeping
-- them. Each by the round's own flight and by its hole from the human's soldier: degrees right and up of the vehicle he sits in, or of the world on foot.)
local shots = { on = false, hooked = false, list = {}, errors = 0, last = '', client = {}, hits = 0, lost = 0 } -- hits: what the human's rounds did to anyone (Soldier:Damage); client: the player's own rounds, as its client flies them
NetEvents:Subscribe('bfvr:sync:shot', function(player, text)
	if shots.on and type(text) == 'string' and #shots.client < 40 then
		table.insert(shots.client, string.sub(text, 1, 60))
	end
end)
local function shotLine(entity, hit, giver)
	local human = firstHuman()
	if human == nil or human.soldier == nil or giver == nil or giver.giver == nil or giver.giver.name ~= human.name then
		return nil
	end
	local seat = human.attachedControllable
	local frame = seat ~= nil and SpatialEntity(seat).transform or nil
	local function angles(v)
		local len = math.sqrt(v.x * v.x + v.y * v.y + v.z * v.z)
		if len < 0.001 then
			return '?'
		end
		local ahead, left, up = v.z, v.x, v.y
		if frame ~= nil then
			ahead = v.x * frame.forward.x + v.y * frame.forward.y + v.z * frame.forward.z
			left = v.x * frame.left.x + v.y * frame.left.y + v.z * frame.left.z
			up = v.x * frame.up.x + v.y * frame.up.y + v.z * frame.up.z
		end
		return string.format('%.2f right %.2f up', -math.deg(math.atan(left, ahead)), math.deg(math.asin(math.max(-1, math.min(1, up / len)))))
	end
	local from = human.soldier.worldTransform.trans
	local hole = Vec3(hit.position.x - from.x, hit.position.y - from.y - 1.2, hit.position.z - from.z)
	return string.format('flew %s; hole %s, %.1f m', angles(SpatialEntity(entity).transform.forward), angles(hole), hole.magnitude)
end
local function hookShots()
	if shots.hooked then
		return
	end
	shots.hooked = true
	Hooks:Install('Soldier:Damage', 100, function(hook, soldier, info, giverInfo)
		local human = shots.on and firstHuman() or nil
		if human ~= nil and giverInfo ~= nil and giverInfo.giver ~= nil and giverInfo.giver.name == human.name and info ~= nil and info.damage > 0 then
			shots.hits, shots.lost = shots.hits + 1, shots.lost + info.damage
		end
	end)
	Hooks:Install('BulletEntity:Collision', 100, function(hook, entity, hit, giverInfo)
		if not shots.on then
			return
		end
		local ok, line = pcall(shotLine, entity, hit, giverInfo)
		if not ok then
			shots.errors, shots.last = shots.errors + 1, tostring(line)
		elseif line ~= nil then
			table.insert(shots.list, line)
			if #shots.list > 12 then
				table.remove(shots.list, 1)
			end
		end
	end)
end

RCON:RegisterCommand('bfvr.sync', RemoteCommandFlag.RequiresLogin, function(command, args, loggedIn)
	local what = args and args[1] or 'stats'
	if what == 'report' then
		local out = { 'OK' }
		local now = SharedUtils:GetTimeMS()
		for name, r in pairs(reports) do
			table.insert(out, string.format('%s (%d ms ago): %s', name, now - r.at, r.text))
		end
		return out
	elseif what == 'guid' then
		-- (the server's ID, its key's: vu-server.ps1 guid saves it for the invite link, so no host copies it from the window by hand)
		local guid = RCON:GetServerGuid()
		if guid == nil then
			return { 'NotReady' }
		end
		local digits = string.lower(tostring(guid)):gsub('[^%x]', '')
		return { 'OK', digits }
	elseif what == 'status' then
		-- (the launcher's Host page reads this one line, src/launcher/hosting.h ParseSyncStatus: keep its keys)
		local humans, bots = headcount()
		return { 'OK', string.format('humans=%d bots=%d vr=%d version=%s directory=%s recoil=%s bothealth=%d suppression=%.2f gamekick=%.2f spread=%.2f recoilaim=%.2f suppressblur=%.2f', humans, bots, vrCount(),
			MOD_VERSION, directory.url ~= nil and 'on' or 'off', recoilText(), botHealth, suppression, gunFeel.kick, gunFeel.spread, feel.aim, feel.blur) }
	elseif what == 'gundata' then
		-- (research, tools/recoil: bfvr.sync gundata <player>: the gun in that player's hands, its firing and sway data as the game has it loaded, in
		-- guns.tsv's and stances.tsv's words, '?' for a field not read. For the guns the census of the install's files missed: the expansions' ACW-R and
		-- L85A2, 2026-12-20)
		local player = args[2] and PlayerManager:GetPlayerByName(args[2]) or nil
		local weapon = player and gunOf(player) or nil
		if weapon == nil then
			return { 'InvalidArguments', 'bfvr.sync gundata <living player with a gun in hand>' }
		end
		local function at(object, path)
			local ok, value = pcall(function()
				local v = object
				for part in string.gmatch(path, '[^%.]+') do
					v = v[part]
				end
				return v
			end)
			if not ok or value == nil then
				return '?'
			end
			if type(value) == 'number' then
				return string.format('%.6g', value)
			end
			return tostring(value)
		end
		local okFiring, firing = pcall(function() return WeaponFiringData(weapon.weaponFiring.data) end)
		if not okFiring or firing == nil then
			return { 'OK', weapon.name .. ': no firing data' }
		end
		local pf = firing.primaryFire
		local okSway, sway = pcall(function() return GunSwayData(firing.weaponSway) end)
		local out = { 'OK', string.format('%s rof=%s rof_burst=%s fire_logic=%s bullets_per_shell=%s speed=%s mag=%s', weapon.name,
			at(pf, 'fireLogic.rateOfFire'), at(pf, 'fireLogic.rateOfFireForBurst'), at(pf, 'fireLogic.fireLogicType'),
			at(pf, 'shot.numberOfBulletsPerShell'), at(pf, 'shot.initialSpeed.z'), at(pf, 'ammo.magazineCapacity')) }
		-- (#131, how fast the game brings a gun out, and #130, what starts its reload by itself: the names as Frostbite's data has them, '?' where this
		-- build has no such field; read on the bench before any rule uses them)
		table.insert(out, string.format('bolt_time=%s deploy=%s alt_deploy=%s reactivate=%s reload=%s reload_left=%s reload_threshold=%s auto_replenish=%s',
			at(pf, 'fireLogic.boltAction.boltActionTime'), at(firing, 'deployTime'), at(firing, 'altDeployTime'), at(firing, 'reactivateCooldownTime'), at(pf, 'fireLogic.reloadTime'),
			at(pf, 'fireLogic.reloadTimeBulletsLeft'), at(pf, 'fireLogic.reloadThreshold'), at(pf, 'ammo.autoReplenishMagazine')))
		table.insert(out, 'always_auto_reload=' .. at(pf, 'fireLogic.alwaysAutoReload') .. ' reload_type=' .. at(pf, 'fireLogic.reloadType'))
		if okSway and sway ~= nil then
			table.insert(out, string.format('first_shot_mult=%s shooting_dec_scale=%s cam_spring=%s cam_damping=%s cam_minthr=%s dev_zoom=%s gdev_zoom=%s dev_nozoom=%s gdev_nozoom=%s',
				at(sway, 'firstShotRecoilMultiplier'), at(sway, 'shootingRecoilDecreaseScale'), at(sway, 'cameraRecoil.springConstant'),
				at(sway, 'cameraRecoil.springDamping'), at(sway, 'cameraRecoil.springMinThresholdAngle'), at(sway, 'deviationScaleFactorZoom'),
				at(sway, 'gameplayDeviationScaleFactorZoom'), at(sway, 'deviationScaleFactorNoZoom'), at(sway, 'gameplayDeviationScaleFactorNoZoom')))
			-- (#126: what suppression does to this gun, unzoomed and zoomed: GunSwayData's suppressionModifier*, a GunSwayStanceZoomModifierData each)
			for _, which in ipairs({ 'Unzoomed', 'Zoomed' }) do
				local m = 'suppressionModifier' .. which
				table.insert(out, string.format('supp_%s disp=%s/%s/%s/%s rec_mag=%s rec_angle=%s lag=%s/%s', string.lower(which),
					at(sway, m .. '.dispersionMod.minAngleModifier'), at(sway, m .. '.dispersionMod.maxAngleModifier'),
					at(sway, m .. '.dispersionMod.increasePerShotModifier'), at(sway, m .. '.dispersionMod.decreasePerSecondModifier'),
					at(sway, m .. '.recoilMagnitudeMod'), at(sway, m .. '.recoilAngleMod'), at(sway, m .. '.lagYawMod'), at(sway, m .. '.lagPitchMod')))
			end
			-- (#78: what each attachment does to its recoil and spread while it's fitted, standing at the hip and at the sight: a GunSwayModifierData each)
			local okMods, whyNot = pcall(function()
				for _, m in ipairs(sway.modifiers) do
					local line = 'mod ' .. ((string.gsub(UnlockAsset(m.unlockAsset).name, '^.*/', ''))) .. (m.onlyInSupportedShooting and ' (supported)' or '') ..
						(m.onlyOnWeaponLightEnabled and ' (light on)' or '')
					for _, which in ipairs({ 'standNoZoomModifier', 'standZoomModifier' }) do
						line = line .. string.format(' %s=%s,%s,%s/%s/%s/%s', which == 'standZoomModifier' and 'zoom' or 'hip', at(m, which .. '.recoilMagnitudeMod'),
							at(m, which .. '.recoilAngleMod'), at(m, which .. '.dispersionMod.minAngleModifier'), at(m, which .. '.dispersionMod.maxAngleModifier'),
							at(m, which .. '.dispersionMod.increasePerShotModifier'), at(m, which .. '.dispersionMod.decreasePerSecondModifier'))
					end
					table.insert(out, line)
				end
			end)
			if not okMods then
				table.insert(out, 'mod ? ' .. tostring(whyNot))
			end
			for _, stance in ipairs({ 'stand', 'crouch', 'prone' }) do
				for _, zoom in ipairs({ 'noZoom', 'zoom' }) do
					local base = stance .. '.' .. zoom
					table.insert(out, string.format('%s %s rec_max=%s rec_inc=%s horiz_min=%s horiz_max=%s horiz_max_amp=%s rec_dec=%s base=%s/%s/%s/%s move=%s/%s/%s/%s',
						stance, zoom, at(sway, base .. '.recoil.recoilAmplitudeMax'), at(sway, base .. '.recoil.recoilAmplitudeIncPerShot'),
						at(sway, base .. '.recoil.horizontalRecoilAmplitudeIncPerShotMin'), at(sway, base .. '.recoil.horizontalRecoilAmplitudeIncPerShotMax'),
						at(sway, base .. '.recoil.horizontalRecoilAmplitudeMax'), at(sway, base .. '.recoil.recoilAmplitudeDecreaseFactor'),
						at(sway, base .. '.baseValue.minAngle'), at(sway, base .. '.baseValue.maxAngle'), at(sway, base .. '.baseValue.increasePerShot'),
						at(sway, base .. '.baseValue.decreasePerSecond'), at(sway, base .. '.moving.minAngle'), at(sway, base .. '.moving.maxAngle'),
						at(sway, base .. '.moving.increasePerShot'), at(sway, base .. '.moving.decreasePerSecond')))
					if zoom == 'noZoom' then
						-- (two of the middle four of the stand's thirty in skin.cpp's spread table, min/max/inc/dec each; the two vaults have no field by
						-- these names here, and the census's rows have them equal to the base value)
						local more = {}
						for _, what in ipairs({ 'jumping', 'sprinting' }) do
							table.insert(more, string.format('%s=%s/%s/%s/%s', what, at(sway, base .. '.' .. what .. '.minAngle'), at(sway, base .. '.' .. what .. '.maxAngle'),
								at(sway, base .. '.' .. what .. '.increasePerShot'), at(sway, base .. '.' .. what .. '.decreasePerSecond')))
						end
						table.insert(out, stance .. ' ' .. table.concat(more, ' '))
					end
				end
			end
		else
			table.insert(out, 'no sway data')
		end
		return out
	elseif what == 'recoil' then
		-- (the launcher's Host page sets it from [host] recoil; no number: what it is)
		if args[2] ~= nil then
			local v = tonumber(args[2])
			if v == nil or v ~= v or v < 0 or v > 3 then
				return { 'InvalidArguments', 'bfvr.sync recoil <0..3> (1 as the mod has it, 0 none)' }
			end
			recoil = v
			NetEvents:Broadcast('bfvr:sync:recoil', recoil)
		end
		return { 'OK', 'recoil x' .. recoilText() }
	elseif what == 'suppression' then
		-- (#126: the launcher's Host page sets it from [host] suppression; no number: what it is, and what each client last said it wrote)
		if args[2] ~= nil then
			local v = tonumber(args[2])
			if v == nil or v ~= v or v < 0 or v > 1 then
				return { 'InvalidArguments', 'bfvr.sync suppression <0..1> (1 a degree of scatter fully suppressed, 0 none: a VR player\'s gun only)' }
			end
			suppression = v
			NetEvents:Broadcast('bfvr:sync:suppression', suppression)
		end
		local out = { 'OK', string.format('suppression x%s', string.format('%.2f', suppression)) }
		for name, text in pairs(suppressionReports) do
			table.insert(out, name .. ': ' .. text)
		end
		return out
	elseif what == 'recoilaim' or what == 'suppressblur' then
		-- (the launcher's Host page sets them from [host] recoil_aim and suppression_blur; no number: what they are)
		if args[2] ~= nil then
			local v = tonumber(args[2])
			if v == nil or v ~= v or v < 0 or v > 1 then
				return { 'InvalidArguments', 'bfvr.sync ' .. what .. ' <0..1>' }
			end
			feel[what == 'recoilaim' and 'aim' or 'blur'] = v
			NetEvents:Broadcast('bfvr:sync:feel', feel.aim, feel.blur)
		end
		return { 'OK', string.format('recoilaim x%.2f, suppressblur x%.2f', feel.aim, feel.blur) }
	elseif what == 'gamekick' or what == 'spread' then
		-- (#167: the launcher's Host page sets them from [host] game_recoil and spread; no number: what they are, and what each client last wrote)
		if args[2] ~= nil then
			local v = tonumber(args[2])
			if v == nil or v ~= v or v < 0 or v > 1 then
				return { 'InvalidArguments', 'bfvr.sync ' .. what .. ' <0..1> (1 as the game has it, 0 none: a VR player\'s gun only)' }
			end
			gunFeel[what == 'spread' and 'spread' or 'kick'] = v
			NetEvents:Broadcast('bfvr:sync:gunfeel', gunFeel.kick, gunFeel.spread)
		end
		local out = { 'OK', string.format('gamekick x%.2f, spread x%.2f; %s', gunFeel.kick, gunFeel.spread, GunSway.Report()) }
		for name, text in pairs(gunFeelReports) do
			table.insert(out, name .. ': ' .. text)
		end
		return out
	elseif what == 'bothealth' then
		-- (the launcher's Host page sets it from [host] bot_health; no number: what it is)
		if args[2] ~= nil then
			local v = tonumber(args[2])
			if v == nil or v ~= v or v < 20 or v > 300 then
				return { 'InvalidArguments', 'bfvr.sync bothealth <20..300> (percent of a soldier\'s health; 100 as everyone)' }
			end
			botHealth = math.floor(v + 0.5)
			botHits.n, botHits.asked, botHits.lost, botHits.waiting = 0, 0, 0, {}
		end
		return { 'OK', string.format('bot health %d%%', botHealth) }
	elseif what == 'points' then
		-- (bfvr.sync points [on|off]: the game's points and kill messages in the VR players' eyes; no word: what it is)
		if args[2] ~= nil then
			if args[2] ~= 'on' and args[2] ~= 'off' then
				return { 'InvalidArguments', 'bfvr.sync points on|off' }
			end
			points = args[2] == 'on'
			NetEvents:Broadcast('bfvr:sync:points', points)
		end
		return { 'OK', 'points ' .. (points and 'on' or 'off') .. '; last scored: ' .. (#scored > 0 and table.concat(scored, '; ') or '-') }
	elseif what == 'stats' then
		local k = stats.kinds
		return { 'OK', string.format('seen=%d passed=%d refused=%d clamped=%d mirror=%s round=%s (overs %d, starts %d); clamped by kind ' ..
			'(the largest seen): head %d (%.2f m, limit 0.6), left %d (%.2f m, 1.1), right %d (%.2f m, 1.1), yaw %d (%.2f rad, 1.6), ' ..
			'pitch %d (%.2f, 1.4), roll %d (%.2f, 0.8)', stats.seen, stats.passed, stats.refused, stats.clamped, mirror or 'off',
			round.over and 'over' or 'on', round.overs, round.starts, k.head.n, k.head.most, k.left.n, k.left.most, k.right.n, k.right.most,
			k.yaw.n, k.yaw.most, k.pitch.n, k.pitch.most, k.roll.n, k.roll.most) }
	elseif what == 'stand' then
		if args[2] == 'status' then
			local player = PlayerManager:GetPlayerByName(STAND)
			if player == nil or player.soldier == nil then
				return { 'OK', 'stand: ' .. (player and 'no soldier' or 'none') }
			end
			local p = player.soldier.worldTransform.trans
			return { 'OK', string.format('stand: team=%d health=%.1f at %.2f,%.2f,%.2f controlling a vehicle %s', player.teamId, player.soldier.health, p.x,
				p.y, p.z, tostring(player.controlledControllable ~= nil)) }
		end
		if args[2] == 'seat' or args[2] == 'unseat' or args[2] == 'beside' then
			-- (issue #24, a bench test: VR_Stand into seat N, 0 the driver, of the vehicle nearest the human; 'near' also puts the human
			-- 4 m beside it, facing it, so the bench client sees the seat)
			local player = PlayerManager:GetPlayerByName(STAND)
			-- (args[4] 'me': the human instead, to see what a seated VR player sends; 'unseat me' out again)
			local mine = args[4] == 'me' or args[3] == 'me'
			-- (bfvr.sync stand beside me [kind]: the human put 4 m beside that vehicle, not in it. Seated from 90 to 340 m off, the client
			-- often never heard of the seat though the server had it, 2026-12-26: go beside it, wait 2 s, then ask for the seat)
			if mine then
				player = firstHuman()
			end
			if player == nil or player.soldier == nil then
				return { 'OK', 'stand: no soldier (stand on first)' }
			end
			if args[2] == 'unseat' then
				player:ExitVehicle(true, false)
				return { 'OK', 'stand out of its seat' }
			end
			local human = firstHuman()
			local from = (human or player).soldier.worldTransform.trans
			local best, bestD, count = nil, math.huge, 0
			-- (args[5]: only a vehicle whose kind has this in its name, 'humvee'; a tank's crew is never drawn)
			local kindAsked = args[2] == 'beside' and args[4] or args[5]
			local wanted, kinds = kindAsked and string.lower(kindAsked) or nil, {}
			local function kindOf(entity)
				local ok, kind = pcall(function()
					return VehicleEntityData(entity.data).controllableType
				end)
				return ok and type(kind) == 'string' and kind or '?'
			end
			local it = EntityManager:GetIterator('ServerVehicleEntity')
			local e = it:Next()
			while e ~= nil do
				count = count + 1
				local d = SpatialEntity(e).transform.trans:Distance(from)
				local kind = kindOf(e)
				kinds[kind] = (kinds[kind] or 0) + 1
				-- (never beside one with a player in it but the stand-in: a bot's helicopter in the air was the nearest, and the human beside it fell to their death, 2026-12-26)
				local function taken()
					local ok, held = pcall(function()
						local c = ControllableEntity(e)
						for i = 0, c.entryCount - 1 do
							local who = c:GetPlayerInEntry(i)
							if who ~= nil and who.name ~= STAND then
								return true
							end
						end
						return false
					end)
					return ok and held
				end
				if d < bestD and (wanted == nil or string.find(string.lower(kind), wanted, 1, true) ~= nil) and not (args[2] == 'beside' and taken()) then
					best, bestD = e, d
				end
				e = it:Next()
			end
			if best == nil then
				local names = {}
				for kind, n in pairs(kinds) do
					table.insert(names, kind .. ' x' .. n)
				end
				return { 'OK', #names == 0 and 'stand: no vehicle on this level (a map and mode with vehicles: Conquest)' or
					'stand: no such vehicle; there are ' .. table.concat(names, ', ') }
			end
			local seat = tonumber(args[3]) or 0
			local vt = SpatialEntity(best).transform
			if (args[4] == 'near' or args[2] == 'beside') and human ~= nil then
				local side = vt.left
				local at = Vec3(vt.trans.x + side.x * 4, vt.trans.y + 0.5, vt.trans.z + side.z * 4)
				local back = Vec3(side.x, 0, side.z) -- (facing the vehicle: forward is -side, so 'back' is +side)
				human.soldier:SetTransform(LinearTransform(Vec3(back.z, 0, -back.x), Vec3(0, 1, 0), back, at))
			end
			if args[2] == 'beside' then
				return { 'OK', string.format('stand: beside %s, %.0f m from where you were', kindOf(best), bestD) }
			end
			player:EnterVehicle(ControllableEntity(best), seat)
			return { 'OK', string.format('stand: %d vehicles, the nearest %.0f m off (%s), seat %d asked: controlling a vehicle %s', count, bestD,
				kindOf(best), seat, tostring(player.controlledControllable ~= nil)) }
		end
		if args[2] == 'drive' then
			-- (bfvr.sync stand drive <throttle> <steer> [seconds, 5]: the stand-in at a wheel drives, so the bench sees a ride's picture)
			stand.throttle, stand.steer = tonumber(args[3]) or 0, tonumber(args[4]) or 0
			stand.driveFor = math.min(tonumber(args[5]) or 5, 30)
			local driver, held = PlayerManager:GetPlayerByName(STAND), 'nothing'
			if driver ~= nil and driver.controlledControllable ~= nil then
				held = string.format('%s, entry %s', driver.controlledControllable.typeInfo.name, tostring(driver.controlledEntryId))
			end
			return { 'OK', string.format('stand drives: throttle %.2f, steer %.2f, for %.0f s; it controls %s; its input %s, throttle now %s', stand.throttle,
				stand.steer, stand.driveFor, held, tostring(driver ~= nil and driver.input ~= nil),
				tostring(driver ~= nil and driver.input ~= nil and driver.input:GetLevel(EntryInputActionEnum.EIAThrottle))) }
		end
		if args[2] == 'move' then
			-- (bfvr.sync stand move still|sway|crouch|walk [aim pitch, degrees]: the stand-in's own animation made busy, to see how much of
			-- it reaches the VR pose put on it: sway steps left and right every 1.5 s, crouch goes down and up every 2 s, walk does both;
			-- the aim pitch is its game aim's, so the animation holds the gun up or down)
			stand.move = args[3] or 'still'
			stand.pitch = math.rad(tonumber(args[4]) or 0)
			stand.clock = 0
			return { 'OK', 'stand moves: ' .. stand.move .. string.format(', aim %.0f degrees', math.deg(stand.pitch)) }
		end
		if args[2] == 'off' then
			stopCopy(false)
			removeStand()
			return { 'OK', 'stand removed' }
		end
		stand.aside = tonumber(args[4]) or 0
		stand.enemy = args[5] == 'enemy' or args[6] == 'enemy'
		stand.turn = tonumber(args[5]) or 0
		local ok, result = pcall(spawnStand, tonumber(args[3]) or 2.5)
		return { 'OK', 'stand ' .. (ok and result or ('error ' .. tostring(result))) }
	elseif what == 'bring' then
		-- (bfvr.sync bring [distance, 4]: a bench test of the game's kill and points messages, #68. The nearest living soldier of another team
		-- than the first human's (a fun-bot: the server-made stand-in takes no damage, #9) moved that far in front of them, facing them, so the
		-- bench's centre shot hits it. One in a vehicle can't be moved: not it. Peaceful bots walk off again: shoot at once.)
		local human = firstHuman()
		if human == nil then
			return { 'OK', 'bring: no living human' }
		end
		local feet = human.soldier.worldTransform.trans
		local best, bestD = nil, math.huge
		for _, p in pairs(PlayerManager:GetPlayers()) do
			if p.teamId ~= human.teamId and p.soldier ~= nil and p.soldier.isAlive and p.name ~= STAND and p.attachedControllable == nil then
				local d = p.soldier.worldTransform.trans:Distance(feet)
				if d < bestD then
					best, bestD = p, d
				end
			end
		end
		if best == nil then
			return { 'OK', 'bring: no living soldier on foot on another team' }
		end
		local distance = tonumber(args[2]) or 4
		local fwd = yawForward(human.input.authoritativeAimingYaw)
		local at = Vec3(feet.x + fwd.x * distance, feet.y, feet.z + fwd.z * distance)
		local back = Vec3(-fwd.x, 0, -fwd.z)
		bench.at = LinearTransform(Vec3(back.z, 0, -back.x), Vec3(0, 1, 0), back, at)
		best.soldier:SetTransform(bench.at)
		bench.brought, bench.bringer, bench.hold = best.name, human.name, 6
		return { 'OK', string.format('bring: %s (team %d, %.0f m off) moved %.1f m in front of %s, health %.0f', best.name, best.teamId, bestD,
			distance, human.name, best.soldier.health) }
	elseif what == 'gunmods' then
		return { 'OK', 'gunmods: ' .. (ammo.modsLast or '-') }
	elseif what == 'bothits' then
		return { 'OK', string.format('bothits: at bot health %d%%: %d hits, asked %.1f, lost %.1f: %.3f of it', botHealth, botHits.n, botHits.asked, botHits.lost,
			botHits.asked > 0 and botHits.lost / botHits.asked or 0) }
	elseif what == 'kits' then
		-- (bfvr.sync kits: the dropped kits lying now, how far from the first human's feet and for how long; how long the last ones lay; who took one)
		local human = firstHuman()
		local feet = human ~= nil and human.soldier.worldTransform.trans or nil
		local words = {}
		for _, k in pairs(kits.seen) do
			table.insert(words, string.format('%s m off for %.1f s at %.2f %.2f %.2f', feet and string.format('%.1f', k.at:Distance(feet)) or '?', kits.clock - k.since,
				k.at.x, k.at.y, k.at.z))
		end
		return { 'OK', string.format('kits: at %.1f: %d lying (%s); gone after %s; taken: %s; error %s', kits.clock, #words, table.concat(words, ', '),
			#kits.gone > 0 and table.concat(kits.gone, ', ') or '-', #kits.taken > 0 and table.concat(kits.taken, ', ') or 'none', tostring(kits.error)) }
	elseif what == 'kills' then
		-- (bfvr.sync kills: the last few kills on the server, killer, victim and weapon, newest first: a bench check of #68)
		if #bench.kills == 0 then
			return { 'OK', 'kills: none since the mod loaded' }
		end
		return { 'OK', 'kills: ' .. table.concat(bench.kills, '; ') }
	elseif what == 'round' then
		-- (a test of the clients' and the VR mod's part, as Server:RoundOver / RoundReset would say it: rcon mapList.endRound
		-- did not end the round on the bench, 2026-12-01)
		if args[2] ~= 'over' and args[2] ~= 'start' then
			return { 'InvalidArguments', 'bfvr.sync round over|start' }
		end
		sayRound(args[2] == 'over')
		return { 'OK', 'round ' .. args[2] .. ' said to every client' }
	elseif what == 'ammo' then
		-- on|off: the reload by hand done by the server (off: every magazine by hand taps the game's own reload). <name>: that player's
		-- gun as the server has it; <name> out|in|reload: a magazine by hand (X held) for them, as their VR mod would send it (a bench test).
		-- pouch on|off: VR players' spare rounds kept by the server (off: in their guns, and the game reloads an empty gun by itself).
		if args[2] == 'on' or args[2] == 'off' then
			ammo.on = args[2] == 'on'
			return { 'OK', 'ammo ' .. args[2] }
		end
		if args[2] == 'pouch' and (args[3] == 'on' or args[3] == 'off') then
			ammo.pouch = args[3] == 'on'
			return { 'OK', 'ammo pouch ' .. args[3] }
		end
		-- mags on|off: each magazine keeps its own rounds (off: the pouch is one heap, every magazine out of it as full as it can be).
		if args[2] == 'mags' and (args[3] == 'on' or args[3] == 'off') then
			ammo.mags = args[3] == 'on'
			return { 'OK', 'ammo mags ' .. args[3] }
		end
		if args[2] == nil then
			return { 'OK', string.format('ammo %s pouch %s applied=%d taps=%d ignored=%d undone=%d carried=%d pending=%d cancelled=%d last=%s',
				ammo.on and 'on' or 'off', ammo.pouch and 'on' or 'off', ammo.applied, ammo.taps, ammo.ignored, ammo.undone, ammo.carried,
				#ammo.pending, ammo.cancelled, ammo.last) }
		end
		local player = PlayerManager:GetPlayerByName(args[2])
		if player == nil then
			return { 'InvalidArguments', 'no player ' .. args[2] }
		end
		if args[3] == 'out' or args[3] == 'in' then
			ammo.outAt[player.id] = nil -- (a test: no wait)
			magazine(player, args[3])
		elseif args[3] == 'reload' then
			wanted(player, 'reload')
		elseif args[3] == 'shell' then
			shell(player)
		elseif args[3] == 'glin' or args[3] == 'glout' or args[3] == 'glmagin' or args[3] == 'glmagout0' or args[3] == 'glmagout1' then
			underbarrel(player, args[3])
			return { 'OK', ammo.last }
		elseif args[3] == 'vr' and (args[4] == 'on' or args[4] == 'off') then
			-- (a bench test, #94: the pouch for a player who sends no poses)
			ammo.forceVr[player.id] = args[4] == 'on' or nil
		elseif args[3] == 'fill' then
			-- (a bench test, #97: the gadget or gun in hand given N rounds, one by default: a placed beacon isn't refilled by a new give)
			local weapon = gunOf(player)
			if weapon ~= nil then
				weapon.primaryAmmo = tonumber(args[4] or '') or 1
				weapon.secondaryAmmo = math.max(weapon.secondaryAmmo, tonumber(args[4] or '') or 1)
				noteLoaded(weapon)
			end
		elseif args[3] == 'empty' or args[3] == 'box' then
			-- (bench tests, #94: the gun in hand emptied; an ammo box's refill, N rounds into the gun's own spare count)
			local weapon = gunOf(player)
			if weapon ~= nil then
				if args[3] == 'empty' then
					weapon.primaryAmmo = 0
					noteLoaded(weapon)
				else
					weapon.secondaryAmmo = weapon.secondaryAmmo + (tonumber(args[4] or '') or 30)
				end
			end
		end
		local weapon = gunOf(player)
		if weapon == nil then
			return { 'OK', player.name .. ': no gun in hand; last=' .. ammo.last }
		end
		local capacity, why = capacityOf(weapon, player)
		local p = pouchOf(player, weapon)
		return { 'OK', string.format('%s: %s %d/%d holds %s pouch=%s vr=%s reload=%.1f/%.1f s; last=%s', player.name, weapon.name,
			weapon.primaryAmmo, weapon.secondaryAmmo, capacity and tostring(capacity) or ('? ' .. tostring(why)),
			p and string.format('%d (cap %d)%s', p.rounds, p.cap, p.mags and ' mags=' .. MagazineRounds.Text(p.mags) or '') or '-', tostring(isVr(player)), reloadTimeOf(weapon, true),
			reloadTimeOf(weapon, false), ammo.last) }
	elseif what == 'emptyswitch' then
		return { 'OK', EmptySwitch.Report() }
	elseif what == 'autoreload' then
		-- (#130) on|off: the game's own reload of an empty gun (AlwaysAutoReload), for every gun on the server and every client; no word: the state
		if args[2] == 'on' or args[2] == 'off' then
			local n = AutoReload.Set(args[2] == 'off')
			NetEvents:Broadcast('bfvr:sync:autoreload', AutoReload.off)
			return { 'OK', string.format('autoreload %s (%d fire logics written here; the clients told)', args[2], n) }
		end
		return { 'OK', AutoReload.Report() .. '; ' .. require('__shared/leveldata').Report() }
	elseif what == 'unlocks' then
		-- (bfvr.sync unlocks <path> ...: which of these data containers are loaded, '+' found or '-' not: an attachment's unlock path for 'give'
		-- found by trying the likely names, issue #45; fun-bots' weapon list has the common ones)
		local out = {}
		for i = 2, #args do
			table.insert(out, (ResourceManager:SearchForDataContainer(args[i]) ~= nil and '+' or '-') .. args[i])
		end
		return { 'OK', table.concat(out, ' ') }
	elseif what == 'loadout' then
		-- (a bench test, #76: bfvr.sync loadout <player> <unlock path> <slot> [attachment unlock ...]: that gun fitted into the player's own loadout, as the
		-- menu does it; in the hands from the next spawn on. 'give' never touches the loadout. Without a gun: what the loadout's slot 0 holds.)
		local player = PlayerManager:GetPlayerByName(args[2] or '')
		if player == nil then
			return { 'InvalidArguments', 'bfvr.sync loadout <player> [<unlock path> <slot> [attachment ...]]' }
		end
		local ok, result = pcall(function()
			if args[3] ~= nil then
				local fitted = {}
				for i = 5, #args do
					table.insert(fitted, asset(args[i], UnlockAsset))
				end
				player:SelectWeapon(WeaponSlot['WeaponSlot_' .. (tonumber(args[4]) or 0)], asset(args[3], SoldierWeaponUnlockAsset), fitted)
			end
			local gun = gunOf(player)
			return string.format('%s: straight pull %s, read %s', gun and gun.name or 'nothing in hand', tostring(gun ~= nil and straightPull(player, gun)), ammo.straightError or 'fine')
		end)
		return { 'OK', ok and result or ('error ' .. tostring(result)) }
	elseif what == 'give' then
		-- (a bench test, issue #38: bfvr.sync give <player> <unlock path, e.g. Weapons/M1014/U_M1014> [slot 0..9] [attachment unlock ...]: that
		-- gun into the slot and in the hands, as the stand-in gets its rifle; with attachments fitted (issue #45: Weapons/M16A4/U_M16A4_RX01))
		local player = PlayerManager:GetPlayerByName(args[2] or '')
		if player == nil or player.soldier == nil or args[3] == nil then
			return { 'InvalidArguments', 'bfvr.sync give <living player> <unlock path> [slot]' }
		end
		ammo.lastGive[player.id] = args
		local ok, result = pcall(ammo.giveGun, player, args)
		return { 'OK', ok and result or ('error ' .. tostring(result)) }
	elseif what == 'kit' then
		-- (a bench test, #78: bfvr.sync kit <player> <slot>=<unlock path>[+<part>...] ...: those weapons and no others, the first in the hands, as a kit of the menu's has
		-- them. 'give' leaves the kit's other gadgets, and the M320 there shares key 3 with the medic bag it stands in for.)
		local player = PlayerManager:GetPlayerByName(args[2] or '')
		if player == nil or player.soldier == nil or args[3] == nil then
			return { 'InvalidArguments', 'bfvr.sync kit <living player> <slot>=<unlock path> ...' }
		end
		local ok, result = pcall(function()
			local kit = CustomizeSoldierData()
			kit.removeAllExistingWeapons = true
			for i = 3, #args do
				local slot, path, parts = string.match(args[i], '^(%d)=([^+]+)(.*)$')
				local gun = UnlockWeaponAndSlot()
				gun.slot = WeaponSlot['WeaponSlot_' .. slot]
				gun.weapon = asset(path, SoldierWeaponUnlockAsset)
				for part in string.gmatch(parts, '[^+]+') do
					gun.unlockAssets:add(asset(part, UnlockAssetBase))
				end
				if i == 3 then
					kit.activeSlot = gun.slot
				end
				kit.weapons:add(gun)
			end
			player.soldier:ApplyCustomization(kit)
			return string.format('%s has %d weapons', player.name, #args - 2)
		end)
		return { 'OK', ok and result or ('error ' .. tostring(result)) }
	elseif what == 'revive' then
		-- (a bench test, #72: that player's next life begins as the game's revive does it: the gun last given a new object of the same name, nothing
		-- loaded, no spare rounds. The game's own revive takes a medic beside the body.)
		local player = PlayerManager:GetPlayerByName(args[2] or '')
		if player == nil or ammo.lastGive[player.id] == nil then
			return { 'InvalidArguments', 'bfvr.sync revive <player given a gun>' }
		end
		ammo.reviveNext[player.id] = true
		return { 'OK', player.name .. ': the next life is a revive' }
	elseif what == 'hurt' then
		-- (a bench test of the hit pulse: that player's soldier loses that many points of health, never below 1)
		local player = args[2] and PlayerManager:GetPlayerByName(args[2]) or nil
		local points = tonumber(args[3] or '') or 20
		if player == nil or player.soldier == nil then
			return { 'InvalidArguments', 'bfvr.sync hurt <living player> [points]' }
		end
		local before = player.soldier.health
		player.soldier.health = math.max(1, before - points)
		return { 'OK', string.format('%s: health %.1f -> %.1f', player.name, before, player.soldier.health) }
	elseif what == 'shots' then
		if args[2] == 'on' then
			hookShots()
			shots.on, shots.list, shots.errors, shots.last, shots.client = true, {}, 0, '', {}
			shots.hits, shots.lost = 0, 0
			NetEvents:Broadcast('bfvr:sync:shots', true)
			return { 'OK', 'shots kept from now on' }
		elseif args[2] == 'off' then
			shots.on = false
			NetEvents:Broadcast('bfvr:sync:shots', false)
			return { 'OK', 'shots not kept' }
		end
		return { 'OK', string.format('%d hits for %.0f damage; %d shots kept, %d not read %s| %s', shots.hits, shots.lost, #shots.list, shots.errors, shots.last, table.concat(shots.list, ' | ')), 'client: ' .. table.concat(shots.client, ' ') }
	elseif what == 'swaytest' then
		if args[2] == nil then -- (no words: both sides' live numbers, the clients' as they answered the last ask)
			NetEvents:Broadcast('bfvr:sync:swayask')
			local said = {}
			for name, text in pairs(gunFeelReports) do
				said[#said + 1] = name .. ' (suppressed ' .. (suppressedTold[name] or 0) .. ' times): ' .. text
			end
			return { 'OK', GunSway.Report() .. ' || ' .. table.concat(said, ' | ') }
		end
		-- (a bench test: 'bfvr.sync swaytest <degrees|x> <level|x> [server|client]': that much scatter forced on the VR players' guns, or that much suppression (0..1); 'x' as it is; a bare - never leaves the bench's rcon)
		-- (a third word, server or client: on that side's copy of the rounds alone: whose copy does the harm?)
		local disp, level, side = tonumber(args[2] or ''), tonumber(args[3] or ''), args[4]
		GunSway.test.disp, GunSway.test.level = side ~= 'client' and disp or nil, side ~= 'client' and level or nil
		-- (a fourth, the third 'both': the mark past which the game calls a soldier suppressed, lowered; everyone's on this server till it's set back with x)
		local mark, marks = tonumber(args[5] or ''), 'no human alive'
		NetEvents:Broadcast('bfvr:sync:swaytest', side ~= 'server' and disp or nil, side ~= 'server' and level or nil, mark)
		for _, player in pairs(PlayerManager:GetPlayers()) do
			if player.onlineId ~= 0 and player.soldier ~= nil then
				marks = GunSway.Mark(player, mark)
			end
		end
		return { 'OK', marks .. '; ' .. GunSway.Report() }
	elseif what == 'mirror' then
		if args[2] == 'probe' then
			-- (research, the mirror's attachments: what VU shows of a player's fitted unlocks; bfvr.sync mirror probe <player>)
			local who = PlayerManager:GetPlayerByName(args[3] or '')
			if who == nil then
				return { 'InvalidArguments', 'bfvr.sync mirror probe <player>' }
			end
			local out = { 'OK' }
			local function describe(label, get)
				local ok, v = pcall(get)
				if not ok then
					table.insert(out, label .. ': error ' .. tostring(v))
					return
				end
				local text = type(v)
				if type(v) == 'table' or type(v) == 'userdata' then
					local okN, n = pcall(function() return #v end)
					text = text .. (okN and (' #' .. tostring(n)) or '')
					local parts = {}
					for i = 1, (okN and math.min(n or 0, 12) or 0) do
						local okI, item = pcall(function()
							local e = v[i]
							if e == nil then return 'nil' end
							local okL, inner = pcall(function() return #e end)
							if okL and type(e) ~= 'string' then
								local names = {}
								for k = 1, math.min(inner, 8) do
									local okA, nm = pcall(function() return UnlockAsset(e[k]).name end)
									names[#names + 1] = okA and tostring(nm) or ('? ' .. tostring(e[k]))
								end
								return '[' .. table.concat(names, ',') .. ']'
							end
							local okA, nm = pcall(function() return Asset(e).name end)
							return okA and tostring(nm) or tostring(e)
						end)
						parts[#parts + 1] = i .. '=' .. (okI and tostring(item) or 'err')
					end
					text = text .. ' ' .. table.concat(parts, ' ')
				else
					text = text .. ' ' .. tostring(v)
				end
				table.insert(out, label .. ': ' .. text)
			end
			describe('player.weapons', function() return who.weapons end)
			describe('player.weaponUnlocks', function() return who.weaponUnlocks end)
			describe('player.selectedUnlocks', function() return who.selectedUnlocks end)
			describe('player.visualUnlocks', function() return who.visualUnlocks end)
			describe('player.customization', function() return who.customization end)
			local wc = who.soldier and who.soldier.weaponsComponent
			for slot = 0, 1 do
				describe('weapon' .. slot .. '.weaponModifier', function() return wc.weapons[slot + 1].weaponModifier end)
				describe('weapon' .. slot .. '.unlockAssets', function() return wc.weapons[slot + 1].unlockAssets end)
				describe('weapon' .. slot .. '.data', function() return wc.weapons[slot + 1].data end)
			end
			return out
		end
		if args[2] == 'kit' then
			-- (what the mirror's kit copy last did: VR_Stand given the mirrored player's weapons, the one in hand)
			local missing = {}
			for k in pairs(mirrorKit.missing) do
				table.insert(missing, k)
			end
			return { 'OK', string.format('kit copies %d, unlocks from the loadout %d, weapons without an unlock %d (%s), last: %s', mirrorKit.copies,
				mirrorKit.fromLoadout or 0, mirrorKit.skipped, table.concat(missing, ' '), mirrorKit.last) }
		end
		if args[2] == 'body' then
			return { 'OK', copyReport() }
		elseif args[2] == 'fire' then
			copy.fire = args[3] ~= 'off'
			return { 'OK', 'the copy ' .. (copy.fire and 'shoots as you do' or 'holds its fire') }
		elseif args[2] == 'button' then
			copy.button = args[3] ~= 'off'
			return { 'OK', 'the headsets\' button for it: ' .. (copy.button and 'on' or 'off') }
		elseif args[2] == 'me' then
			local human = firstHuman()
			if human == nil then
				return { 'OK', 'mirror: no living human (deploy first)' }
			end
			return { 'OK', 'mirror: ' .. mirrorWhole(human, args[3] == 'beside' and 'beside' or 'facing', tonumber(args[4]) or tonumber(args[3])) }
		else
			-- (a plain 'mirror <name>' leaves the stand-in's body still, as the headset rows before this one want it)
			stopCopy(args[2] == 'off')
		end
		mirror = (args[2] ~= nil and args[2] ~= 'off') and args[2] or nil
		mirrorKit.key, mirrorKit.missing, mirrorKit.fromLoadout, mirrorKit.skipped, mirrorKit.copies, mirrorKit.bare = nil, {}, 0, 0, 0, false
		return { 'OK', 'mirror ' .. (mirror or 'off') }
	elseif what == 'relay' then
		-- relay all | distance | (status): every pose to every player, or thinned by distance (src/relayrules.h); bots get none either way.
		if args[2] == 'all' or args[2] == 'distance' then
			relayAll = args[2] == 'all'
		end
		return { 'OK', string.format('relay %s: %d sent, %d thinned (within %d m every pose, to %d m one every %.2f s, past it one every %.2f s)',
			relayAll and 'all' or 'distance', stats.relayed, stats.thinned, RELAY_NEAR, RELAY_FAR, RELAY_MID_EVERY, RELAY_FAR_EVERY) }
	elseif what == 'directory' then
		-- directory <url> <guid> <token> <open|invite> [name ...] | off | (status). The token is never answered back.
		if args[2] == 'off' then
			directory.url, directory.token, directory.last = nil, nil, 'off'
			return { 'OK', 'directory off' }
		elseif args[2] ~= nil then
			local url, guid, token, join = args[2], string.lower(string.gsub(args[3] or '', '-', '')), args[4] or '', args[5]
			if not string.match(url, '^https?://[%w%.%-]+:?%d*$') or not string.match(guid, '^%x+$') or #guid ~= 32 or #token < 16 or
				(join ~= 'open' and join ~= 'invite') then
				return { 'InvalidArguments', 'bfvr.sync directory <http://host:port> <guid> <token, 16+> <open|invite> [name]' }
			end
			directory.url, directory.guid, directory.token, directory.join = url, guid, token, join
			directory.name = table.concat(args, ' ', 6)
			directory.due, directory.last = 0, 'set'
		end
		return { 'OK', string.format('directory %s (%s), %s, heartbeats sent %d, ok %d, last answer: %s', directory.url or 'off', directory.join,
			directory.name, directory.sent, directory.ok, directory.last) }
	elseif what == 'fake' or what == 'set' then
		local key, value = what == 'fake' and 'fake' or args[2], what == 'fake' and args[2] or table.concat(args, ' ', 3)
		if key == nil or value == nil or value == '' then
			return { 'InvalidArguments', 'bfvr.sync fake <sweep|reach|off> | set <key> <value>' }
		end
		NetEvents:Broadcast('bfvr:sync:config', key, value)
		return { 'OK', string.format('sent %s %s', key, value) }
	end
	return { 'InvalidArguments', 'bfvr.sync report|stats|status|recoil|bothealth|suppression|suppressblur|recoilaim|gamekick|spread|stand|mirror|fake|set|ammo|round|hurt|directory|relay' }
end)

-- The stand-in keeps the facing it was spawned with (its input's yaw did not turn it, 2026-12-01).
Events:Subscribe('Engine:Update', function(deltaTime)
	stepTellCopy()
	if copy.body ~= nil then
		local ok, err = pcall(stepCopy, deltaTime)
		if not ok then
			copy.body, copy.error = nil, 'stopped: ' .. tostring(err)
			pcall(stillCopy)
		end
		return
	end
	if stand.input ~= nil and stand.yaw ~= nil then
		stand.input.authoritativeAimingYaw = stand.yaw
		stand.input.authoritativeAimingPitch = stand.pitch or 0
		local move = stand.move or 'still'
		stand.clock = (stand.clock or 0) + deltaTime
		local side = (move == 'sway' or move == 'walk') and (math.floor(stand.clock / 1.5) % 2 == 0 and 1 or -1) or 0
		local down = (move == 'crouch' or move == 'walk') and math.floor(stand.clock / 2) % 2 == 0
		pcall(function()
			stand.input:SetLevel(EntryInputActionEnum.EIAStrafe, side)
			-- (There's no EIACrouch: the nil name threw here, so 'crouch' never crouched and nothing after it ran, 2026-12-26. The pose itself.)
			if stand.down ~= down then
				stand.down = down
				local player = PlayerManager:GetPlayerByName(STAND)
				if player ~= nil and player.soldier ~= nil then
					player.soldier:SetPose(down and CharacterPoseType.CharacterPoseType_Crouch or CharacterPoseType.CharacterPoseType_Stand, true, true)
				end
			end
		end)
		pcall(function()
			if stand.driveFor ~= nil then
				stand.driveFor = stand.driveFor - deltaTime
				local on = stand.driveFor > 0
				stand.input:SetLevel(EntryInputActionEnum.EIAThrottle, on and stand.throttle or 0)
				stand.input:SetLevel(EntryInputActionEnum.EIAYaw, on and stand.steer or 0)
				if not on then
					stand.driveFor = nil
				end
			end
		end)
	end
end)

print('bfvr-sync: server part loaded')

-- Research for #62 (bfvr.grenade): server/mods/bfvr-sync/ext/Server/grenadelab.lua
require('grenadelab')

-- A VR player's grenade thrown along the arm (#54): server/mods/bfvr-sync/ext/Server/grenadethrow.lua
require('grenadethrow')

-- (Last of all: every other Level:Destroy handler has let go of its own by then, #139.)
require('__shared/leveldata').Listen()
