-- bfvr-sync, server side: the only path between clients for VR poses (docs/VR-TOGETHER.md). Each pose is checked and held to
-- what a body allows (SAFETY.md rule 4: no advantage) and handed to every other player. Test helpers over RCON:
--   bfvr.sync report                     each client's last report
--   bfvr.sync stand <on [m] [aside m] [enemy]|off>  VR_Stand, a still soldier made by the server in front of the first human
--   bfvr.sync mirror <name|off>          that player's poses also shown on VR_Stand (to everyone, the sender too)
--   bfvr.sync fake <sweep|reach|up|side|look|down|leanleft|leanright|off>   every client makes up its own pose (tests with nobody in a headset)
--   bfvr.sync set <key> <value>          a client setting for everyone: apply, send, head, left, right, lean, check on/off
--   bfvr.sync stats                      poses seen, passed on, refused, clamped

local STAND = 'VR_Stand'
local reports = {}
local stats = { seen = 0, passed = 0, refused = 0, clamped = 0 }
local mirror = nil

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
	reports[player.name] = { text = text, at = SharedUtils:GetTimeMS() }
end)

Events:Subscribe('Player:Left', function(player)
	reports[player.name] = nil
end)

NetEvents:Subscribe('bfvr:sync:pose', function(player, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags)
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
	-- a head within 0.6 m of the soldier's eye, hands within arm's reach (0.9 m), angles a neck can turn
	local c1, c2, c3, c4, c5, c6
	hx, hy, hz, c1 = clampLength(hx, hy, hz, 0.6)
	lx, ly, lz, c2 = clampLength(lx, ly, lz, 0.9)
	rx, ry, rz, c3 = clampLength(rx, ry, rz, 0.9)
	yaw, c4 = clampValue(yaw, -1.6, 1.6)
	pitch, c5 = clampValue(pitch, -1.4, 1.4)
	roll, c6 = clampValue(roll, -0.8, 0.8)
	if c1 or c2 or c3 or c4 or c5 or c6 then
		stats.clamped = stats.clamped + 1
	end
	flags = finite(flags) and flags or 0
	local mirrored = mirror ~= nil and player.name == mirror
	for _, other in pairs(PlayerManager:GetPlayers()) do
		if other.id ~= player.id then
			NetEvents:SendUnreliableOrderedTo('bfvr:sync:from', other, player.name, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags)
		end
		if mirrored then
			NetEvents:SendUnreliableOrderedTo('bfvr:sync:from', other, STAND, hx, hy, hz, yaw, pitch, roll, lx, ly, lz, rx, ry, rz, flags)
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

-- A player who joins while the round is over hears it too.
Events:Subscribe('Player:Authenticated', function(player)
	if round.over then
		NetEvents:SendTo('bfvr:sync:round', player, 'over')
	end
end)

-- ---- VR_Stand (test body; docs/VU-LUA.md "Answered 2026-12-01") ----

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

local function spawnStand(distance)
	local human = firstHuman()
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
	local back = Vec3(-fwd.x, 0, -fwd.z)
	local transform = LinearTransform(Vec3(back.z, 0, -back.x), Vec3(0, 1, 0), back, at)
	stand.yaw = yaw + math.pi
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

RCON:RegisterCommand('bfvr.sync', RemoteCommandFlag.RequiresLogin, function(command, args, loggedIn)
	local what = args and args[1] or 'stats'
	if what == 'report' then
		local out = { 'OK' }
		local now = SharedUtils:GetTimeMS()
		for name, r in pairs(reports) do
			table.insert(out, string.format('%s (%d ms ago): %s', name, now - r.at, r.text))
		end
		return out
	elseif what == 'stats' then
		return { 'OK', string.format('seen=%d passed=%d refused=%d clamped=%d mirror=%s round=%s (overs %d, starts %d)', stats.seen, stats.passed,
			stats.refused, stats.clamped, mirror or 'off', round.over and 'over' or 'on', round.overs, round.starts) }
	elseif what == 'stand' then
		if args[2] == 'status' then
			local player = PlayerManager:GetPlayerByName(STAND)
			if player == nil or player.soldier == nil then
				return { 'OK', 'stand: ' .. (player and 'no soldier' or 'none') }
			end
			local p = player.soldier.worldTransform.trans
			return { 'OK', string.format('stand: team=%d health=%.1f at %.2f,%.2f,%.2f', player.teamId, player.soldier.health, p.x, p.y, p.z) }
		end
		if args[2] == 'off' then
			local player = PlayerManager:GetPlayerByName(STAND)
			if player ~= nil then
				if player.soldier ~= nil then
					player.soldier:Kill()
				end
				PlayerManager:DeletePlayer(player)
			end
			stand.input = nil
			return { 'OK', 'stand removed' }
		end
		stand.aside = tonumber(args[4]) or 0
		stand.enemy = args[5] == 'enemy'
		local ok, result = pcall(spawnStand, tonumber(args[3]) or 2.5)
		return { 'OK', 'stand ' .. (ok and result or ('error ' .. tostring(result))) }
	elseif what == 'round' then
		-- (a test of the clients' and the VR mod's part, as Server:RoundOver / RoundReset would say it: rcon mapList.endRound
		-- did not end the round on the bench, 2026-12-01)
		if args[2] ~= 'over' and args[2] ~= 'start' then
			return { 'InvalidArguments', 'bfvr.sync round over|start' }
		end
		sayRound(args[2] == 'over')
		return { 'OK', 'round ' .. args[2] .. ' said to every client' }
	elseif what == 'mirror' then
		mirror = (args[2] ~= nil and args[2] ~= 'off') and args[2] or nil
		return { 'OK', 'mirror ' .. (mirror or 'off') }
	elseif what == 'fake' or what == 'set' then
		local key, value = what == 'fake' and 'fake' or args[2], what == 'fake' and args[2] or table.concat(args, ' ', 3)
		if key == nil or value == nil or value == '' then
			return { 'InvalidArguments', 'bfvr.sync fake <sweep|reach|off> | set <key> <value>' }
		end
		NetEvents:Broadcast('bfvr:sync:config', key, value)
		return { 'OK', string.format('sent %s %s', key, value) }
	end
	return { 'InvalidArguments', 'bfvr.sync report|stats|stand|mirror|fake|set' }
end)

-- The stand-in keeps the facing it was spawned with (its input's yaw did not turn it, 2026-12-01).
Events:Subscribe('Engine:Update', function(deltaTime)
	if stand.input ~= nil and stand.yaw ~= nil then
		stand.input.authoritativeAimingYaw = stand.yaw
		stand.input.authoritativeAimingPitch = 0
	end
end)

print('bfvr-sync: server part loaded')
