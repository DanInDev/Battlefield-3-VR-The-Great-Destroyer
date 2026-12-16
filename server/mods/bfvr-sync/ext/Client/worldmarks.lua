-- The rest of the HUD where it belongs, for a VR player with wrist_panels = 1 (the owner, 2026-12-16, issue #100; the DLL's src/worldmarks.h draws it):
--   GET /people/<S|T|E>,<player id>,<x>,<y>,<z>_...   or /people/-      our squad, our team, the spotted enemies: every 0.5 s, every 0.1 s while
--                                                     the DLL answers "brow" (a hand at the brow shows them)
--   GET /mark/hit/<x>_<y>_<z>, /mark/kill/<x>_<y>_<z>_<h|b>, /mark/points/<n>   the server's word on our own shots (its Soldier:Damage, Player:Killed
--                                                     and Player:Score)
--   GET /mark/prompt/<V|K|M>_<x>_<y>_<z>_<name>   or /mark/prompt/-     a vehicle looked at, a dropped kit, an M-COM in reach: on a change, and each
--                                                     second while there is one
-- Which of it: asked of hudelements.lua, which has it from the DLL (GET /hud/without). Nobody without the VR mod, or with the setting off, sends or
-- loses anything.
--
-- Spotting (measured 2026-12-16, VU 21097): a soldier's SpottingTargetComponent says it (spotType 1 spotted with Q, 2 only looked at, 3 by a sensor). It can
-- only be had as it is made: the component's creation inside its soldier's, in EntityFactory:Create. (Iterating 'ClientSpottingTargetComponent' gives
-- untyped objects, and reading those crashed the client: never do that.)

local H = require('hudelements')

local W = { error = nil, spotted = 0, people = 0, prompt = '-' }

local soldiers = {} -- { soldier = Entity, spot = SpottingTargetComponent }
local making = {}

Hooks:Install('EntityFactory:Create', 1, function(hook, data, transform)
	if data == nil then
		return
	end
	if data:Is('SoldierEntityData') then
		table.insert(making, {})
		local entity = hook:Call()
		local made = table.remove(making)
		if entity ~= nil and made.spot ~= nil then
			table.insert(soldiers, { soldier = entity, spot = made.spot })
		end
	elseif #making > 0 and data:Is('SpottingTargetComponentData') then
		local entity = hook:Call()
		if entity ~= nil then
			local ok, spot = pcall(function() return SpottingTargetComponent(entity) end)
			if ok then
				making[#making].spot = spot
			end
		end
	end
end)

-- The spotted players' ids. A soldier that's gone raises an error: dropped from the list.
local function spottedIds()
	local ids = {}
	for i = #soldiers, 1, -1 do
		local ok = pcall(function()
			local kind = soldiers[i].spot.spotType
			if kind == 1 or kind == 3 then
				local player = SoldierEntity(soldiers[i].soldier).player
				if player ~= nil then
					ids[player.id] = true
				end
			end
		end)
		if not ok then
			table.remove(soldiers, i)
		end
	end
	return ids
end

local function send(baseUrl, path, answer)
	Net:GetHTTPAsync((string.gsub(baseUrl, '/pose$', path)), answer or function(response) end)
end

-- ---- People ----

local people = { due = 0, brow = false, asking = 0 }
local kFar = 250 -- metres: none further

local function tellPeople(baseUrl, me)
	local team, squad = tonumber(me.teamId) or 0, tonumber(me.squadId) or 0
	local eye = ClientUtils:GetCameraTransform().trans
	local spotted = spottedIds()
	local entries, enemies = {}, 0
	for _, player in pairs(PlayerManager:GetPlayers()) do
		pcall(function()
			if player.id == me.id or #entries >= 40 then
				return
			end
			local soldier = player.soldier
			if soldier == nil or not soldier.isAlive then
				return
			end
			local kind
			if tonumber(player.teamId) == team then
				kind = (squad ~= 0 and tonumber(player.squadId) == squad) and 'S' or 'T'
			elseif spotted[player.id] then
				kind = 'E'
				enemies = enemies + 1
			else
				return
			end
			local t = soldier.worldTransform.trans
			if t:Distance(eye) < kFar then
				table.insert(entries, string.format('%s,%d,%.2f,%.2f,%.2f', kind, player.id, t.x, t.y, t.z))
			end
		end)
	end
	W.people, W.spotted = #entries, enemies
	people.asking = 1.0
	send(baseUrl, '/people/' .. (#entries > 0 and table.concat(entries, '_') or '-'), function(response)
		people.asking = 0
		people.brow = response ~= nil and response.body == 'brow'
	end)
end

-- ---- The prompt ----

local aimed = nil -- the vehicle the game says is aimed at
local prompt = { due = 0, said = '-', since = 0, x = nil, y = nil, z = nil, what = nil }
local kReach, kKit, kStation = 5.0, 1.8, 2.2 -- metres: a vehicle's side from the eye, a kit from the feet, an M-COM likewise

Events:Subscribe('Client:AimTargetChanged', function(entity, hasFriend, hasEnemy, hasVehicle, hasSoldier)
	aimed = (entity ~= nil and entity:Is('ClientVehicleEntity')) and entity or nil
end)

local function vehiclePrompt(me)
	if aimed == nil then
		return nil
	end
	local camera = ClientUtils:GetCameraTransform()
	local a, f = camera.trans, camera.forward -- (forward points backwards: the look is its negative)
	local hit = RaycastManager:Raycast(a, Vec3(a.x - f.x * kReach, a.y - f.y * kReach, a.z - f.z * kReach), RayCastFlags.DontCheckWater | RayCastFlags.DontCheckCharacter)
	if hit == nil then
		return nil
	end
	local vehicle = ControllableEntity(aimed)
	local team = tonumber(vehicle.teamId) or 0
	if team ~= 0 and team ~= tonumber(me.teamId) then
		return nil
	end
	local free = false
	for i = 0, vehicle.entryCount - 1 do
		free = free or vehicle:GetPlayerInEntry(i) == nil
	end
	if not free then
		return nil
	end
	local name = string.match(tostring(VehicleEntityData(aimed.data).controllableType or ''), '([^/]*)$')
	-- (A hand's breadth off its side, towards the eye.)
	local p = hit.position
	return 'V', p.x + f.x * 0.15, p.y + f.y * 0.15, p.z + f.z * 0.15, name
end

-- The nearest entity of a type within reach of the feet whose data is of dataType.
local function nearest(typeName, dataType, reach, feet)
	local best, at = reach, nil
	local iterator = EntityManager:GetIterator(typeName)
	local entity = iterator ~= nil and iterator:Next() or nil
	local count = 0
	while entity ~= nil and count < 256 do
		count = count + 1
		pcall(function()
			if entity.data ~= nil and entity.data:Is(dataType) then
				local t = SpatialEntity(entity).transform.trans
				local d = t:Distance(feet)
				if d < best then
					best, at = d, t
				end
			end
		end)
		entity = iterator:Next()
	end
	return at
end

local function findPrompt(me)
	if me == nil or me.soldier == nil or not me.soldier.isAlive or me.inVehicle then
		return nil
	end
	local ok, kind, x, y, z, name = pcall(vehiclePrompt, me)
	if not ok then
		W.error = tostring(kind)
		aimed = nil
	elseif kind ~= nil then
		return kind, x, y, z, name
	end
	local feet = me.soldier.worldTransform.trans
	if string.match(tostring(SharedUtils:GetCurrentGameMode()), 'Rush') then
		local okM, at = pcall(nearest, 'ClientInteractionEntity', 'GameInteractionEntityData', kStation, feet)
		if okM and at ~= nil then
			return 'M', at.x, at.y + 0.35, at.z, ''
		end
	end
	local okK, at = pcall(nearest, 'ClientPickupEntity', 'KitPickupEntityData', kKit, feet)
	if okK and at ~= nil then
		return 'K', at.x, at.y + 0.45, at.z, ''
	end
	return nil
end

local function tellPrompt(baseUrl, me, passed)
	local kind, x, y, z, name = findPrompt(me)
	local what = kind ~= nil and (kind .. (name or '')) or nil
	-- (It stays where it came up while the same thing is meant and the place hasn't moved far: a sign on the thing, not one that follows the look.)
	if what ~= nil and what == prompt.what then
		local dx, dy, dz = x - prompt.x, y - prompt.y, z - prompt.z
		if dx * dx + dy * dy + dz * dz < 1.2 * 1.2 then
			x, y, z = prompt.x, prompt.y, prompt.z
		end
	end
	prompt.what, prompt.x, prompt.y, prompt.z = what, x, y, z
	local text = '-'
	if kind ~= nil then
		text = string.format('%s_%.2f_%.2f_%.2f_%s', kind, x, y, z, (string.gsub(name or '', '[^%w%-]', '')))
	end
	prompt.since = prompt.since + passed
	if text ~= prompt.said or (text ~= '-' and prompt.since >= 1.0) then
		prompt.said, prompt.since, W.prompt = text, 0, text
		send(baseUrl, '/mark/prompt/' .. text)
	end
end

function W.Update(deltaTime, baseUrl)
	W.url = baseUrl
	local me = PlayerManager:GetLocalPlayer()
	people.due = people.due - deltaTime
	people.asking = people.asking - deltaTime
	if me ~= nil and people.due <= 0 and people.asking <= 0 and H.Leaves('Nametags') then
		people.due = people.brow and 0.1 or 0.5
		tellPeople(baseUrl, me)
	end
	prompt.due = prompt.due - deltaTime
	if prompt.due <= 0 and H.Leaves('InteractionManager') then
		prompt.due = 0.2
		tellPrompt(baseUrl, me, 0.2)
	end
end

-- ---- Our own shots ----

NetEvents:Subscribe('bfvr:sync:mark', function(kind, x, y, z, head)
	if W.url == nil then
		return
	end
	if kind == 'points' then
		if H.Leaves('ScoreAggregator') then
			send(W.url, string.format('/mark/points/%d', math.floor(tonumber(x) or 0)))
		end
	elseif (kind == 'hit' or kind == 'kill') and H.Leaves('Hitindicator') then
		local text = string.format('/mark/%s/%.2f_%.2f_%.2f', kind, x, y, z)
		send(W.url, kind == 'kill' and (text .. (head and '_h' or '_b')) or text)
	end
end)

-- ---- The names over people ----

Hooks:Install('UI:DrawNametags', 1, function(hook)
	if H.Leaves('Nametags') then
		hook:Return()
	end
end)

-- The game's own words on a kill of ours ("ENEMY KILLED" and who with what, the middle low in the view: no widget's of its own, they stayed with the
-- kill feed's and the points' widgets gone, 2026-12-16): the points beside the gun say it. Who killed us (UI:CreateSelfKilledMessage) stays.
Hooks:Install('UI:CreateKilledOtherMessage', 1, function(hook)
	if H.Leaves('ScoreAggregator') then
		hook:Return()
	end
end)
Hooks:Install('UI:CreateKillMessage', 1, function(hook)
	if H.Leaves('LogMessage') then
		hook:Return()
	end
end)

function W.Forget()
	aimed, soldiers, making = nil, {}, {}
	prompt.said, prompt.what = '-', nil
end

return W
