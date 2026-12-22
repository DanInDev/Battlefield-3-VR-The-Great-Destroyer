-- The game's own reload of an empty gun, switched off (#130). A gun's fire logic (FireLogicData, inside FiringFunctionData) has
-- AlwaysAutoReload: the game then reloads the magazine by itself as soon as it runs dry. A VR player reloads by hand (a magazine from the
-- pouch, or B held for the game's reload), so an automatic one is a reload nobody asked for: the owner, 2026-12-22, "a lot of weapons
-- still start the automatic reload if we click wrongly".
-- Kept as a list of every fire logic seen as its data loads (Partition:Loaded), with the game's own value, so 'on' puts back exactly what
-- the data said. Required by the client's and the server's scripts alike: both simulate the gun, so both must agree.
-- The data is the server's, shared by every soldier on it: bots and players without the VR mod lose the automatic reload too. They get it
-- back from A.Pulse: their reload pressed for them when the gun in hand is dry and has spare rounds (the server for bots, a flat player's
-- own client Lua for them), so only VR players reload only by asking.
-- Bench, 2026-12-22 (sim client, L85A2, pouch off): on, an emptied gun reloaded itself within 4 s; off, it stayed 0/247 through 12 s, a
-- magazine fired dry and two trigger pulls on it, and R still reloaded it.

-- Off from the start (the owner, 2026-12-22: "turn it off globally"); 'bfvr.sync autoreload on' gives it back for a comparison.
local A = { off = true, seen = 0, changed = 0, failed = 0, last = '-', list = {}, own = {}, pulses = 0, pressed = {}, nextAt = {} }

local function write(data, value)
	local ok, err = pcall(function()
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

local function note(instance)
	if instance == nil or not instance:Is('FiringFunctionData') then
		return
	end
	local data = FiringFunctionData(instance)
	local ok, was = pcall(function() return data.fireLogic.alwaysAutoReload end)
	if not ok then
		return
	end
	A.seen = A.seen + 1
	table.insert(A.list, data)
	A.own[#A.list] = was
	if A.off and was and write(data, false) then
		A.changed = A.changed + 1
	end
end

Events:Subscribe('Partition:Loaded', function(partition)
	if partition == nil then
		return
	end
	for _, instance in pairs(partition.instances) do
		note(instance)
	end
end)

-- off: every fire logic whose data had AlwaysAutoReload gets false (a gun reloads only when asked); on: the data's own value back.
-- Returns how many were written.
function A.Set(off)
	A.off = off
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
	return string.format('autoreload: the game\'s own reload of an empty gun %s for VR players; %d fire logics seen, %d with it in their data, %d written, %d failed; %d reloads pressed for others; last %s',
		A.off and 'OFF' or 'on', A.seen, own, A.changed, A.failed, A.pulses, A.last)
end

return A
