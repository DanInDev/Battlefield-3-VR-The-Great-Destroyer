-- The game's own reload of an empty gun, switched off (#130). A gun's fire logic (FireLogicData, inside FiringFunctionData) has
-- AlwaysAutoReload: the game then reloads the magazine by itself as soon as it runs dry. A VR player reloads by hand (a magazine from the
-- pouch, or B held for the game's reload), so an automatic one is a reload nobody asked for: the owner, 2026-12-22, "a lot of weapons
-- still start the automatic reload if we click wrongly".
-- Kept as a list of every soldier gun's fire logic in the level's data, with the game's own value, so 'on' puts back exactly what
-- the data said. Required by the client's and the server's scripts alike: both simulate the gun, so both must agree.
-- The data is the server's, shared by every soldier on it: bots and players without the VR mod lose the automatic reload too. They get it
-- back from A.Pulse: their reload pressed for them when the gun in hand is dry and has spare rounds (the server for bots, a flat player's
-- own client Lua for them), so only VR players reload only by asking.
-- Bench, 2026-12-22 (sim client, L85A2, pouch off): on, an emptied gun reloaded itself within 4 s; off, it stayed 0/247 through 12 s, a
-- magazine fired dry and two trigger pulls on it, and R still reloaded it.

-- The lists keep the data by its ids (leveldata.lua): never a reference past the level's end (#139).
local LevelData = require('__shared/leveldata')

-- Off from the start (the owner, 2026-12-22: "turn it off globally"); 'bfvr.sync autoreload on' gives it back for a comparison.
local A = { off = true, seen = 0, changed = 0, failed = 0, last = '-', list = {}, own = {}, pulses = 0, pressed = {}, nextAt = {} }
-- (Pulse is called every frame whether off or on: a press made just before 'on' is still let go the next frame.)

local function write(kept, value)
	local ok, err = pcall(function()
		local data = kept:Get()
		data:MakeWritable()
		local logic = data.fireLogic
		logic.alwaysAutoReload = value
		data.fireLogic = logic
	end)
	if not ok then
		A.failed = A.failed + 1
		A.last = 'failed: ' .. tostring(err)
		return false
	end
	return true
end

-- Only a soldier's guns and launchers (the verifier, 2026-12-22): a gadget, grenade or placed item (Weapons/Gadgets/..., the M67, the
-- knife) readies its next one by the same flag (the next C4 or claymore in hand), and vehicles' and emplacements' guns are no soldier
-- weapon's. So the fire logics written are the ones a gun's SoldierWeaponData leads to (its WeaponFiringData's primary fire), found when
-- the level has loaded (its firing data is often in another partition, loaded later: bench, 89 of 90 unread at their own load).
-- Each fire logic is written as Partition:Loaded gave it (a FiringFunctionData cast of the runtime gun's primary fire read false: bench).
local function isGun(name)
	name = string.lower(tostring(name or ''))
	if string.find(name, '^weapons/gadgets/m320/') ~= nil or string.find(name, '^weapons/gadgets/m26mass/') ~= nil then
		return true -- (the two guns among the gadgets: the M320 and the M26 MASS, standalone or under a rifle; the verifier, 2026-12-22)
	end
	return string.find(name, '^weapons/') ~= nil and string.find(name, '^weapons/gadgets/') == nil and string.find(name, 'm67') == nil
		and string.find(name, 'knife') == nil
end

A.fires, A.weapons, A.byGuid = {}, {}, {}

Events:Subscribe('Partition:Loaded', function(partition)
	if partition == nil then
		return
	end
	for _, instance in pairs(partition.instances) do
		if instance:Is('FiringFunctionData') then
			local guid = tostring(instance.instanceGuid)
			local data = LevelData.Keep(partition, instance, FiringFunctionData)
			A.fires[guid] = data
			local i = A.byGuid[guid]
			if i ~= nil then
				-- (the same gun's data loaded again, as a mode of the same map might: the new instance written and kept, never the old one)
				A.list[i] = data
				if A.off and A.own[i] then
					write(data, false)
				end
			end
		elseif instance:Is('SoldierWeaponData') then
			-- (its data has no name: the partition's is the gun's, as 'weapons/xp1_l85a2/l85a2')
			table.insert(A.weapons, { data = LevelData.Keep(partition, instance, SoldierWeaponData), name = tostring(partition.name) })
		end
	end
end)

local function resolve()
	A.resolves = (A.resolves or 0) + 1
	A.weaponsAt = #A.weapons
	for _, weapon in ipairs(A.weapons) do
		local ok, name, guid = pcall(function()
			local firing = WeaponFiringData(weapon.data:Get().weaponFiring)
			return weapon.name, tostring(firing.primaryFire.instanceGuid)
		end)
		if not ok then
			A.missed = (A.missed or 0) + 1
			A.why = tostring(name)
		elseif not isGun(name) then
			A.notGun = name
		elseif not A.byGuid[guid] then
			local data = A.fires[guid]
			if data == nil then
				A.missed = (A.missed or 0) + 1
				A.why = name .. ': its fire logic not among the loaded'
			else
				local okWas, was = pcall(function() return data:Get().fireLogic.alwaysAutoReload end)
				if okWas then
					A.seen = A.seen + 1
					table.insert(A.list, data)
					A.own[#A.list] = was
					A.byGuid[guid] = #A.list
					if A.off and was and write(data, false) then
						A.changed = A.changed + 1
					end
					A.lastGun = name
				end
			end
		end
	end
end

-- (a Lua error inside is kept for the report: an event handler's error is seen nowhere on our server, which writes no log)
function A.Resolve()
	local ok, err = pcall(resolve)
	if not ok then
		A.why = 'resolve: ' .. tostring(err)
	end
end

Events:Subscribe('Level:Loaded', function()
	A.Resolve()
	if A.late then -- (switched while the last level was ending, when nothing could be written)
		A.Set(A.off)
	end
end)

-- Another map's resources about to load: the last one's data goes (the verifier: never write to a freed instance), and the new map's
-- partitions fill the lists again. The same map again (a round's end, a restart) keeps its data loaded and loads no partition anew, so the
-- lists are kept then (bench, 2026-12-22: emptied at Level:Destroy or LoadResources alike, 'on' had nothing to put back).
Events:Subscribe('Level:LoadResources', function(levelName)
	local name = tostring(levelName)
	if A.level ~= nil and name ~= A.level then
		A.list, A.own, A.byGuid, A.fires, A.weapons, A.seen, A.changed = {}, {}, {}, {}, {}, 0, 0
	end
	A.level = name
end)

-- off: every gun whose data had AlwaysAutoReload gets false (it reloads only when asked); on: the data's own value back.
-- Returns how many were written.
function A.Set(off)
	A.off = off
	A.late = LevelData.ending
	local n = 0
	for i, data in ipairs(A.list) do
		if A.own[i] and write(data, not off) then
			n = n + 1
		end
	end
	A.changed = n
	A.last = off and 'off' or 'on'
	return n
end

-- For a soldier that has no VR mod (a bot on the server; a flat player in their own client Lua), while the automatic reload is off: its
-- reload pressed for one frame when the gun in hand is dry with spare rounds, as the game itself would have reloaded it; at most once a
-- second each, so a reload already running is never pressed again. Called each frame with the player and the time in ms.
function A.Pulse(player, now)
	if player == nil or player.input == nil then
		return
	end
	local id = player.id
	if A.pressed[id] then
		player.input:SetLevel(EntryInputActionEnum.EIAReload, 0)
		A.pressed[id] = nil
		return
	end
	if not A.off or (A.nextAt[id] or 0) > now then
		return
	end
	local soldier = player.soldier
	if soldier == nil or not soldier.isAlive or soldier.weaponsComponent == nil then
		return
	end
	local weapon = soldier.weaponsComponent.currentWeapon
	if weapon == nil or weapon.primaryAmmo > 0 or weapon.secondaryAmmo <= 0 then
		return
	end
	player.input:SetLevel(EntryInputActionEnum.EIAReload, 1)
	A.pressed[id] = true
	A.nextAt[id] = now + 1000
	A.pulses = A.pulses + 1
end

function A.Report()
	local own = 0
	for i = 1, #A.list do
		if A.own[i] then
			own = own + 1
		end
	end
	return string.format('autoreload: the game\'s own reload of an empty gun %s for VR players; %d soldier guns seen (last %s), %d with it in their data, %d written, %d failed, %d unread (%s); resolved %d times over %d soldier weapons, last not a gun %s; %d reloads pressed for others; last %s',
		A.off and 'OFF' or 'on', A.seen, tostring(A.lastGun), own, A.changed, A.failed, A.missed or 0, tostring(A.why), A.resolves or 0, A.weaponsAt or 0, tostring(A.notGun), A.pulses, A.last)
end

return A
