-- A VR player's grenade thrown along the arm (#54): the client measures the throw (src/grenadehands.h, BF4-VR's grenade_hands) and sends its
-- velocity and the hand's offset from the eyes in the pose line's body frame (src/throwwire.h: x the soldier's left, y up, z its flat
-- forward, the game's aim yaw); this writes them into the M67's shot just before that player's own
-- throw, and puts the shot back once the grenade has left. BF4-VR's physical_grenade does the same on its client (the launch data written,
-- the game's throw fired, the data restored); in multiplayer the server makes the grenade, so the write is ours (docs/research/server-grenade.md:
-- the bench of 2026-12-15 measured a real player's grenade leaving at exactly the written speed, 18 and 36 m/s forward).
--
--   NetEvent bfvr:sync:throw (vl vu vf ol ou of what)  from the client: the throw's velocity (m/s) and the hand's offset from the eyes (m), body frame;
--                                                     what the gadget's kind (#97, bagthrow.h's GadgetOf: 1 the medic bag, 2 the ammo
--                                                     box, 3 C4, 4 the claymore, 5 the M15, 6 the T-UGS, 7 the radio beacon), 0 or none the M67
--   NetEvent bfvr:sync:throwready (ok, why)           to that client: the shot is written, fire now (or why not)
--   RCON bfvr.throw <name> <vl vu vf> [ol ou of]       the same from RCON, for the bench (then the player's fire throws it)
--   RCON bfvr.throw state                             what's written and the shot's own values
--
-- The shot is shared by every M67 on the server (its data is the weapon's), so it's written only around one throw: put back when that
-- player's M67 count drops (+ kSettle s for the grenade to be made), or after kWait s if no throw comes. Another player's grenade thrown in
-- that window flies the same way: a fraction of a second, accepted.
--
-- The bags, C4 and the mines (#97, src/bagthrow.h) the same way, the kind the client names: their shots are hold-and-release ones too
-- (docs/research/server-grenade.md, 2026-12-20: a bag written 15 m/s left at exactly that). Speed and start are written as the M67's; their
-- counts don't always drop (a bag comes back), so they're put back kBagSettle s after the write, to the values read before the first write.

local kMaxSpeed = 30.0   -- m/s (BF4-VR's cap: a hard throw is about 25)
local kMaxOffset = 1.5   -- m from the head
local kWait = 1.5        -- s the write waits for the throw (the client fires on the answer; a late write mustn't linger, #54's review)
local kSettle = 0.5      -- s after the count drops (the grenade is made spawnDelay later)
local kSlot = 6          -- the M67's slot (the told slots: 6 M67)
local kBagSettle = 1.0   -- s a bag's written shot stays (the client fires on the answer, the bag made 0 s after: spawnDelay written 0)

local throw = { firing = nil, shot = nil, logic = nil, saved = nil, armed = nil, lines = {} }

-- The gadgets let go of by hand (#97), by the client's kind: unlock, a part of the weapon's name. Their own values are read before the first write
-- (saved): the stock speeds read on our server, 2026-12-20, were (0 0 5) for the bags, (0 0 4) C4, (0 -2 1) the claymore, (0 -2 0.1) the M15.
-- The T-UGS and the radio beacon have no speed: the game stands them on the ground below their start (2026-12-23).
-- roomy: the game asks a man's room for it round the player's own feet, stretched out to its place (usePreview off: its other check, the T-UGS's, asks for a
-- hand's breadth at the place itself). So a wall within 35 cm of the player refused it wherever the hand held it. For a throw by hand the other check is
-- written, with the shot and put back with it; the mod has asked for the man's room where the beacon will stand (placecheck.cpp, 2026-12-25, #97).
local bags = {
	{ unlock = 'Weapons/Gadgets/Medicbag/U_Medkit', name = 'Medicbag/MedicBag', what = 'the medic bag' },
	{ unlock = 'Weapons/Gadgets/Ammobag/U_Ammobag', name = 'Ammobag/Ammobag', what = 'the ammo box' },
	{ unlock = 'Weapons/Gadgets/C4/U_C4', name = 'Gadgets/C4/C4', what = 'the C4', plants = true },
	{ unlock = 'Weapons/Gadgets/Claymore/U_Claymore', name = 'Claymore/Claymore', what = 'the claymore' },
	{ unlock = 'Weapons/Gadgets/M15/U_M15', name = 'Gadgets/M15/M15', what = 'the M15 mine' },
	{ unlock = 'Weapons/Gadgets/T-UGS/U_UGS', name = 'T-UGS/T-UGS', what = 'the T-UGS' },
	{ unlock = 'Weapons/Gadgets/RadioBeacon/U_RadioBeacon', name = 'RadioBeacon/Radio_Beacon', what = 'the radio beacon', roomy = true },
}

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

-- A bag's firing data, read once (unlock -> blueprint -> weapon -> firing -> primary fire's shot and hold-and-release).
local function bagData(bag)
	if bag.shot ~= nil then
		return true
	end
	local c = ResourceManager:SearchForDataContainer(bag.unlock)
	if c == nil then
		return false, bag.unlock .. ' not loaded'
	end
	local ok, err = pcall(function()
		local weapon = SoldierWeaponData(SoldierWeaponBlueprint(SoldierWeaponUnlockAsset(c).weapon).object)
		local firing = WeaponFiringData(weapon.weaponFiring)
		local fire = FiringFunctionData(firing.primaryFire)
		bag.firing, bag.shot, bag.logic = firing, fire.shot, fire.fireLogic.holdAndRelease
		if bag.roomy then
			bag.deploy = VehicleDeployWeaponData(weapon.customWeaponType)
		end
		if bag.saved == nil then
			local force = true
			pcall(function()
				force = bag.shot.forceSpawnToCamera
			end)
			bag.saved = { speed = bag.shot.initialSpeed:Clone(), position = bag.shot.initialPosition:Clone(), spawnDelay = bag.shot.spawnDelay,
				delay = bag.logic.delay, force = force, direction = bag.shot.initialDirection:Clone() }
		end
	end)
	if not ok then
		bag.firing, bag.shot, bag.logic, bag.deploy = nil, nil, nil, nil
		return false, tostring(err)
	end
	return true
end

-- The gadget of that kind if the soldier carries it (the client names the kind: the server's own idea of the weapon out lags the client's by a moment,
-- the bench of 2026-12-20 had a bag drawn 2 s before taken for the rifle; and a Support carries the ammo box and C4 at once), or nil.
local function bagOut(soldier, what)
	local bag = bags[what]
	if bag == nil then
		return nil
	end
	local found = nil
	pcall(function()
		for _, w in pairs(soldier.weaponsComponent.weapons) do
			if w ~= nil and string.find(w.name or '', bag.name, 1, true) ~= nil then
				found = bag
			end
		end
	end)
	return found
end

local function restoreBag(bag, why)
	if bag.shot == nil then
		return
	end
	local stock = bag.saved
	if stock == nil then
		return
	end
	bag.firing:MakeWritable()
	bag.shot.initialSpeed = stock.speed
	bag.shot.initialPosition = stock.position
	bag.shot.initialDirection = stock.direction
	bag.shot.spawnDelay = stock.spawnDelay
	bag.logic.delay = stock.delay
	if bag.deploy ~= nil then
		bag.deploy:MakeWritable()
		bag.deploy.usePreview = false
	end
	pcall(function()
		bag.shot.forceSpawnToCamera = stock.force
	end)
	note('put back ' .. bag.what .. ' (' .. why .. ')')
end

-- How far it's free from a place in the shot's frame about the soldier's eyes, turned that much to the left; kClear at the most, nil: not known.
local kClear = 3.0
local function freeTo(soldier, offset, pitch, turn)
	local t = soldier.transform
	local eyes = ({ [CharacterPoseType.CharacterPoseType_Crouch] = 1.1, [CharacterPoseType.CharacterPoseType_Prone] = 0.4 })[soldier.pose] or 1.6
	local function world(v)
		return t.left * v.x + Vec3(0, v.y, 0) + t.forward * v.z
	end
	local x, z = math.sin(turn), math.cos(turn)
	local from = t.trans + Vec3(0, eyes, 0) + world(offset)
	local to = from + world(Vec3(x, z * math.sin(pitch), z * math.cos(pitch))) * kClear
	local hits = RaycastManager:CollisionRaycast(from, to, 4, 0, RayCastFlags.DontCheckWater | RayCastFlags.DontCheckCharacter)
	local least = kClear
	for _, hit in pairs(hits) do
		least = math.min(least, (hit.position - from).magnitude)
	end
	return least
end
-- The turn with nothing near it: ahead if it can be, else the freest of the sides and behind.
local function clearTurn(soldier, offset, pitch)
	local best, most = 0, -1
	for _, degrees in ipairs({ 0, 90, -90, 180, 45, -45, 135, -135 }) do
		local ok, free = pcall(freeTo, soldier, offset, pitch, math.rad(degrees))
		if not ok then
			note('C4: no look round the hand: ' .. tostring(free))
			return 0, -1
		end
		if free > most + 0.05 then
			best, most = math.rad(degrees), free
		end
		if most >= kClear then
			break
		end
	end
	return best, most
end

-- The same player's throw written a moment ago and not yet put back, when another kind's is written now: put back first, or its shot, which every player
-- shares, would stay written. bag: the gadget written now, nil the M67.
local function putBackArmed(bag)
	local before = throw.armed
	if before == nil or before.bag == bag then
		return
	end
	if before.bag ~= nil then
		restoreBag(before.bag, 'another written')
		throw.armed = nil
	else
		restore('another written')
	end
end

-- Write one player's throw. velocity and offset are body frame; what the gadget's kind (0 the M67); returns ok and a line.
local function arm(player, velocity, offset, what)
	what = tonumber(what) or 0  -- (RCON's bfvr.throw names none: the M67)
	local soldier = player and player.soldier
	if soldier == nil then
		return false, 'no soldier'
	end
	if throw.armed ~= nil and throw.armed.player ~= player.name then
		return false, 'another throw is written (' .. throw.armed.player .. ')'
	end
	if what ~= 0 then
		local bag = bagOut(soldier, what)
		if bag == nil then
			return false, 'no gadget of kind ' .. tostring(what) .. ' carried'
		end
		local ok, err = bagData(bag)
		if not ok then
			return false, err
		end
		putBackArmed(bag)
		velocity, offset = clamp(velocity, kMaxSpeed), clamp(offset, kMaxOffset)
		local pitch = aimPitch(soldier)
		local speed, position = toShot(velocity, pitch), toShot(offset, pitch)
		bag.firing:MakeWritable()
		bag.shot.initialSpeed = speed
		bag.shot.initialPosition = position
		if bag.plants then
			-- The game puts a C4 straight onto a surface up to about 2 m from the hand along the shot's direction, at once (the bench of 2026-12-23: let
			-- go at rest 1 m from a wall it was on the wall). So the direction is turned to a side with nothing there, and the speed turned back by as much,
			-- since the direction turns it too: the pack leaves the hand as the hand threw it and sticks where it lands.
			local turn, free = clearTurn(soldier, offset, pitch)
			bag.shot.initialDirection = Vec3(math.sin(turn), 0, math.cos(turn))
			speed = Vec3(speed.x * math.cos(turn) - speed.z * math.sin(turn), speed.y, speed.x * math.sin(turn) + speed.z * math.cos(turn))
			bag.shot.initialSpeed = speed
			note(string.format('C4 not planted: its direction turned %.0f degrees, %.1f m free there', math.deg(turn), free))
		end
		if bag.deploy ~= nil then
			bag.deploy:MakeWritable()
			bag.deploy.usePreview = true
		end
		bag.shot.spawnDelay = 0
		bag.logic.delay = 0
		local forced = pcall(function()
			bag.shot.forceSpawnToCamera = false
		end)
		throw.armed = { player = player.name, bag = bag, settle = kBagSettle }
		local line = string.format('%s: %s, velocity %s -> shot speed %s, offset %s -> shot position %s, pitch %.3f', player.name, bag.what,
			v3(velocity), v3(speed), v3(offset), v3(position), pitch) .. (forced and '' or ', forceSpawnToCamera not writable')
		note(line)
		return true, line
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
	putBackArmed(nil)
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
	if a.bag ~= nil then
		a.settle = a.settle - deltaTime
		if a.settle <= 0 then
			throw.armed = nil
			local ok, err = pcall(restoreBag, a.bag, 'thrown, or ' .. kBagSettle .. ' s on')
			if not ok then
				note('put back failed: ' .. tostring(err))
			end
		end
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

-- On load and each level: whatever a reload left written, the M67's and the bags' own values again.
local function settle()
	if m67() then
		throw.saved = stock()
		pcall(restore, 'loaded')
	end
	for _, bag in ipairs(bags) do
		if bagData(bag) then
			pcall(restoreBag, bag, 'loaded')
		end
	end
end
Events:Subscribe('Level:Loaded', function()
	throw.firing, throw.shot, throw.logic = nil, nil, nil
	for _, bag in ipairs(bags) do
		bag.firing, bag.shot, bag.logic, bag.deploy = nil, nil, nil, nil
	end
	settle()
end)
pcall(settle)

Events:Subscribe('Level:Destroy', function()
	if throw.saved ~= nil and throw.firing ~= nil then
		pcall(restore, 'level ending')
	end
	if throw.armed ~= nil and throw.armed.bag ~= nil then
		pcall(restoreBag, throw.armed.bag, 'level ending')
	end
	for _, bag in ipairs(bags) do
		bag.firing, bag.shot, bag.logic, bag.deploy = nil, nil, nil, nil
	end
	throw.firing, throw.shot, throw.logic, throw.saved, throw.armed = nil, nil, nil, nil, nil
end)

NetEvents:Subscribe('bfvr:sync:throw', function(player, vx, vy, vz, ox, oy, oz, what)
	local nums = { tonumber(vx), tonumber(vy), tonumber(vz), tonumber(ox) or 0, tonumber(oy) or 0, tonumber(oz) or 0 }
	for i = 1, 6 do
		if not finite(nums[i]) then
			NetEvents:SendTo('bfvr:sync:throwready', player, false, 'not a velocity')
			return
		end
	end
	local ok, line = arm(player, Vec3(nums[1], nums[2], nums[3]), Vec3(nums[4], nums[5], nums[6]), tonumber(what) or 0)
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
		return { 'usage: bfvr.throw <name> <vx vy vz> [ox oy oz [kind]] | state' }
	end
	local ok, line = arm(player, Vec3(n[1], n[2], n[3]), Vec3(n[4], n[5], n[6]), args[8])
	return { ok and 'OK' or 'refused', line }
end)
