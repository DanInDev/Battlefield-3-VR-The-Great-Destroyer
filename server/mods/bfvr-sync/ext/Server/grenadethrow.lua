-- A VR player's grenade thrown along the arm (#54): the client measures the throw (src/grenadehands.h, BF4-VR's grenade_hands) and sends its
-- velocity and the hand's offset from the eyes in the pose line's body frame (src/throwwire.h: x the soldier's left, y up, z its flat
-- forward, the game's aim yaw); this writes them into the M67's shot just before that player's own
-- throw, and puts the shot back once the grenade has left. BF4-VR's physical_grenade does the same on its client (the launch data written,
-- the game's throw fired, the data restored); in multiplayer the server makes the grenade, so the write is ours (docs/research/server-grenade.md:
-- the bench of 2026-12-15 measured a real player's grenade leaving at exactly the written speed, 18 and 36 m/s forward).
--
--   NetEvent bfvr:sync:throw (vl vu vf ol ou of)      from the client: the throw's velocity (m/s) and the hand's offset from the eyes (m), body frame
--   NetEvent bfvr:sync:throwready (ok, why)           to that client: the shot is written, fire now (or why not)
--   RCON bfvr.throw <name> <vl vu vf> [ol ou of]       the same from RCON, for the bench (then the player's fire throws it)
--   RCON bfvr.throw state                             what's written and the shot's own values
--
-- The shot is shared by every M67 on the server (its data is the weapon's), so it's written only around one throw: put back when that
-- player's M67 count drops (+ kSettle s for the grenade to be made), or after kWait s if no throw comes. Another player's grenade thrown in
-- that window flies the same way: a fraction of a second, accepted.

local kMaxSpeed = 30.0   -- m/s (BF4-VR's cap: a hard throw is about 25)
local kMaxOffset = 1.5   -- m from the head
local kWait = 1.5        -- s the write waits for the throw (the client fires on the answer; a late write mustn't linger, #54's review)
local kSettle = 0.5      -- s after the count drops (the grenade is made spawnDelay later)
local kSlot = 6          -- the M67's slot (the told slots: 6 M67)

local throw = { firing = nil, shot = nil, logic = nil, saved = nil, armed = nil, lines = {} }

-- The M67's own values (read on the bench, 2026-12-15: bfvr.grenade find), put back after every throw and on load: a Lua reload while a throw was
-- written (modList.ReloadExtensions) loses what was saved, and the shot, shared by every M67, must never stay written (#54's review).
local function stock()
	return { speed = Vec3(0, 3, 18), position = Vec3(0, 0, 0), spawnDelay = 0.17, delay = 0.5, force = true }
end
local function finite(x)
	return x ~= nil and x == x and x > -math.huge and x < math.huge
end

local function v3(v)
	return string.format('(%.2f %.2f %.2f)', v.x, v.y, v.z)
end

local function note(line)
	table.insert(throw.lines, line)
	if #throw.lines > 40 then
		table.remove(throw.lines, 1)
	end
end

-- The M67's firing data: unlock -> blueprint -> weapon -> firing (the container MakeWritable needs) -> primary fire's shot and hold-and-release.
local function m67()
	if throw.shot ~= nil then
		return true
	end
	local c = ResourceManager:SearchForDataContainer('Weapons/M67/U_M67')
	if c == nil then
		return false, 'Weapons/M67/U_M67 not loaded'
	end
	local ok, err = pcall(function()
		local weapon = SoldierWeaponData(SoldierWeaponBlueprint(SoldierWeaponUnlockAsset(c).weapon).object)
		local firing = WeaponFiringData(weapon.weaponFiring)
		local fire = FiringFunctionData(firing.primaryFire)
		throw.firing, throw.shot, throw.logic = firing, fire.shot, fire.fireLogic.holdAndRelease
	end)
	if not ok then
		throw.firing, throw.shot, throw.logic = nil, nil, nil
		return false, tostring(err)
	end
	return true
end

local function m67Count(soldier)
	local w = soldier.weaponsComponent.weapons[kSlot + 1]
	if w == nil or not string.find(w.name, 'M67') then
		return nil
	end
	return w.primaryAmmo + math.max(0, w.secondaryAmmo)
end

local function clamp(v, most)
	local n = v.magnitude
	if n > most then
		return v * (most / n)
	end
	return v
end

-- A body-frame vector (x the soldier's left, y up, z its flat forward) in the shot's frame: z ahead along the aim (pitched), y up, x left
-- (the bench of 2026-12-15: the shot's +z along the soldier's forward, +x along Frostbite's LinearTransform.left; a world velocity written
-- so flew at exactly that velocity, and a start offset moved the start by exactly it). The aim's pitch from authoritativePitch, positive up
-- (not yet seen pitched).
local function aimPitch(soldier)
	local pitch = 0
	pcall(function()
		pitch = soldier.authoritativePitch or 0
	end)
	return pitch
end
local function toShot(v, pitch)
	local c, s = math.cos(pitch), math.sin(pitch)
	return Vec3(v.x, v.y * c - v.z * s, v.z * c + v.y * s)
end

local function restore(why)
	local saved = throw.saved
	if saved == nil then
		return
	end
	throw.saved, throw.armed = nil, nil
	throw.firing:MakeWritable()
	throw.shot.initialSpeed = saved.speed
	throw.shot.initialPosition = saved.position
	throw.shot.spawnDelay = saved.spawnDelay
	throw.logic.delay = saved.delay
	pcall(function()
		throw.shot.forceSpawnToCamera = saved.force
	end)
	note('put back (' .. why .. ')')
end

-- Write one player's throw. velocity and offset are world axes; returns ok and a line.
local function arm(player, velocity, offset)
	local soldier = player and player.soldier
	if soldier == nil then
		return false, 'no soldier'
	end
	local count = m67Count(soldier)
	if count == nil or count < 1 then
		return false, 'no M67 to throw'
	end
	local ok, err = m67()
	if not ok then
		return false, err
	end
	if throw.armed ~= nil and throw.armed.player ~= player.name then
		return false, 'another throw is written (' .. throw.armed.player .. ')'
	end
	velocity, offset = clamp(velocity, kMaxSpeed), clamp(offset, kMaxOffset)
	local pitch = aimPitch(soldier)
	local speed, position = toShot(velocity, pitch), toShot(offset, pitch)
	if throw.saved == nil then
		throw.saved = stock()
	end
	throw.firing:MakeWritable()
	throw.shot.initialSpeed = speed
	throw.shot.initialPosition = position
	throw.shot.spawnDelay = 0  -- (BF4-VR: no animation wait, the grenade leaves the hand at the let-go)
	throw.logic.delay = 0
	-- (the start at the hand needs the camera's spawn off: BF4-VR's ForceSpawnToCamera; the bench of 2026-12-15 had initialPosition ignored with it on)
	local forced = pcall(function()
		throw.shot.forceSpawnToCamera = false
	end)
	throw.armed = { player = player.name, count = count, left = kWait, settle = nil }
	local line = string.format('%s: velocity %s -> shot speed %s, offset %s -> shot position %s, pitch %.3f', player.name, v3(velocity), v3(speed),
		v3(offset), v3(position), pitch) .. (forced and '' or ', forceSpawnToCamera not writable')
	note(line)
	return true, line
end

Events:Subscribe('Engine:Update', function(deltaTime)
	local a = throw.armed
	if a == nil then
		return
	end
	if a.settle ~= nil then
		a.settle = a.settle - deltaTime
		if a.settle <= 0 then
			local ok, err = pcall(restore, 'thrown')
			if not ok then
				note('put back failed: ' .. tostring(err))
			end
		end
		return
	end
	a.left = a.left - deltaTime
	local player = PlayerManager:GetPlayerByName(a.player)
	local count = player and player.soldier and m67Count(player.soldier)
	if count ~= nil and count < a.count then
		a.settle = kSettle
		note(string.format('%s threw (M67 %d -> %d)', a.player, a.count, count))
	elseif count == nil then
		pcall(restore, 'no soldier or no M67 any more')
	elseif a.left <= 0 then
		pcall(restore, 'no throw within ' .. kWait .. ' s')
	end
end)

-- On load and each level: whatever a reload left written, the M67's own values again.
local function settle()
	if m67() then
		throw.saved = stock()
		pcall(restore, 'loaded')
	end
end
Events:Subscribe('Level:Loaded', function()
	throw.firing, throw.shot, throw.logic = nil, nil, nil
	settle()
end)
pcall(settle)

Events:Subscribe('Level:Destroy', function()
	if throw.saved ~= nil and throw.firing ~= nil then
		pcall(restore, 'level ending')
	end
	throw.firing, throw.shot, throw.logic, throw.saved, throw.armed = nil, nil, nil, nil, nil
end)

NetEvents:Subscribe('bfvr:sync:throw', function(player, vx, vy, vz, ox, oy, oz)
	local nums = { tonumber(vx), tonumber(vy), tonumber(vz), tonumber(ox) or 0, tonumber(oy) or 0, tonumber(oz) or 0 }
	for i = 1, 6 do
		if not finite(nums[i]) then
			NetEvents:SendTo('bfvr:sync:throwready', player, false, 'not a velocity')
			return
		end
	end
	local ok, line = arm(player, Vec3(nums[1], nums[2], nums[3]), Vec3(nums[4], nums[5], nums[6]))
	NetEvents:SendTo('bfvr:sync:throwready', player, ok, line)
end)

RCON:RegisterCommand('bfvr.throw', RemoteCommandFlag.RequiresLogin, function(command, args, loggedIn)
	if args == nil or args[1] == nil or args[1] == 'state' then
		local out = { 'OK' }
		local ok, err = m67()
		if ok then
			local force = '?'
			pcall(function()
				force = tostring(throw.shot.forceSpawnToCamera)
			end)
			table.insert(out, string.format('shot speed %s, position %s, spawnDelay %.2f, hold delay %.2f, forceSpawnToCamera %s; written %s',
				v3(throw.shot.initialSpeed), v3(throw.shot.initialPosition), throw.shot.spawnDelay, throw.logic.delay, force,
				throw.armed and throw.armed.player or 'no'))
		else
			table.insert(out, 'M67 data: ' .. err)
		end
		for _, line in ipairs(throw.lines) do
			table.insert(out, line)
		end
		return out
	end
	local player = PlayerManager:GetPlayerByName(args[1])
	local n = {}
	for i = 2, 7 do
		n[i - 1] = tonumber(args[i]) or 0
		if not finite(n[i - 1]) then
			return { 'not a number: ' .. tostring(args[i]) }
		end
	end
	if player == nil or tonumber(args[2]) == nil or tonumber(args[4]) == nil then
		return { 'usage: bfvr.throw <name> <vx vy vz> [ox oy oz] | state' }
	end
	local ok, line = arm(player, Vec3(n[1], n[2], n[3]), Vec3(n[4], n[5], n[6]))
	return { ok and 'OK' or 'refused', line }
end)
