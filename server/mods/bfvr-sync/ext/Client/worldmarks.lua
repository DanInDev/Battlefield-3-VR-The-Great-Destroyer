-- The rest of the HUD where it belongs, for a VR player with wrist_panels = 1 (the owner, 2026-12-16, issue #100; the DLL's src/worldmarks.h draws it):
--   GET /people/<S|T|E>,<player id>,<x>,<y>,<z>_...   or /people/-      our squad, our team, the spotted enemies: every 0.5 s, every 0.1 s while
--                                                     the DLL answers "brow" (a hand at the brow shows them)
--   GET /mark/hit/<x>_<y>_<z>, /mark/kill/<x>_<y>_<z>_<h|b>, /mark/points/<n>   the server's word on our own shots (its Soldier:Damage, Player:Killed
--                                                     and Player:Score)
--   GET /mark/prompt/<V|K|M>_<x>_<y>_<z>_<name>   or /mark/prompt/-     a vehicle to get into, a dropped kit, an M-COM in reach: on a change, and each
--                                                     second while there is one
--   GET /mark/door/<0|1><0|1>                         every 0.1 s while the prompt is a vehicle: whether the left, the right hand is at its body (#165). The
--                                                     DLL answers "door" and each free hand's place in the world ("x,y,z", or "-"), for the next
-- Which of it: asked of hudelements.lua, which has it from the DLL (GET /hud/without). Nobody without the VR mod, or with the setting off, sends or
-- loses anything.
--
-- Spotting (measured 2026-12-16, VU 21097): a soldier's SpottingTargetComponent says it (spotType 1 spotted with Q, 2 only looked at, 3 by a sensor). It can
-- only be had as it is made: the component's creation inside its soldier's, in EntityFactory:Create. (Iterating 'ClientSpottingTargetComponent' gives
-- untyped objects, and reading those crashed the client: never do that.)

local H = require('hudelements')

local W = { error = nil, spotted = 0, people = 0, prompt = '-' }

local soldiers = {} -- by the record itself: { soldier = Entity, spot = SpottingTargetComponent }; only of soldiers the game still has
local making = {}

-- Soldiers are kept while the DLL wants the people told, and till it has said (those made as we join come before its answer). Each leaves the list as the
-- game takes it away (its deinit callback): a gone entity's fields must never be read, pcall wouldn't catch that.
local function keeping()
	return H.without == nil or H.Leaves('Nametags')
end

Hooks:Install('EntityFactory:Create', 1, function(hook, data, transform)
	if data == nil or not keeping() then
		return
	end
	if data:Is('SoldierEntityData') then
		table.insert(making, {})
		local entity = hook:Call()
		local made = table.remove(making)
		if entity ~= nil and made.spot ~= nil then
			local record = { soldier = entity, spot = made.spot }
			entity:RegisterDeinitCallback(function()
				soldiers[record] = nil
			end)
			soldiers[record] = true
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

-- The spotted players' ids.
local function spottedIds()
	local ids = {}
	for record in pairs(soldiers) do
		pcall(function()
			local kind = record.spot.spotType
			if kind == 1 or kind == 3 then
				local player = SoldierEntity(record.soldier).player
				if player ~= nil then
					ids[player.id] = true
				end
			end
		end)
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
				-- A teammate down who can be revived (D): the DLL marks them for a medic (the owner, 2026-12-22). Their body is the player's
				-- corpse while the game lets a defibrillator bring them back; gone (or isInteractiveManDown false) once they can't be.
				if tonumber(player.teamId) ~= team then
					return
				end
				local corpse = player.corpse
				if corpse == nil or not corpse.isInteractiveManDown then
					return
				end
				local c = corpse.worldTransform.trans
				if c:Distance(eye) < kFar then
					table.insert(entries, string.format('D,%d,%.2f,%.2f,%.2f', player.id, c.x, c.y, c.z))
				end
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

local prompt = { due = 0, said = '-', since = 0, x = nil, y = nil, z = nil, what = nil }
local kKit, kStation = 1.8, 2.2 -- metres from the feet: a dropped kit, an M-COM

-- The seats of a kind of vehicle, from its data: where each is got into, from the vehicle's own place, and from how near (EntryComponentData.entryRadius:
-- the game's use key took the TOW at 1.86 m from the feet to that place and not at 2.13 m, its radius 2.00; and the Humvee with a seat's place 82 degrees
-- off the look, not with the nearest 97 off, 2026-12-17).
local seatsOf = {}
local function seats(vehicle)
	local data = VehicleEntityData(vehicle.data)
	local key = tostring(data.controllableType or '')
	if seatsOf[key] ~= nil then
		return seatsOf[key]
	end
	local found = {}
	local function walk(list, parent, depth)
		for i = 1, #list do
			local c = list[i]
			if c ~= nil and c:Is('ComponentData') then
				local here = parent ~= nil and ComponentData(c).transform * parent or ComponentData(c).transform
				if c:Is('EntryComponentData') then
					local entry = EntryComponentData(c)
					found[#found + 1] = { at = here:Clone(), radius = entry.entryRadius, id = entry.entryOrderNumber }
				end
				if depth < 10 then
					walk(ComponentData(c).components, here, depth + 1)
				end
			end
		end
	end
	walk(data.components, nil, 0)
	seatsOf[key] = found
	return found
end

-- #165: the free hands' places as the DLL last said, and whether each is at the vehicle's body: a ray from the eyes through the hand meets it no further
-- than kAtBody past the hand (in a doorway: the seat behind it).
local door = { hands = {}, at = { false, false }, old = false }
local kAtBody = 0.25

local function touches(vehicle, eye, hand, flags)
	local x, y, z = hand.x - eye.x, hand.y - eye.y, hand.z - eye.z
	local far = math.sqrt(x * x + y * y + z * z)
	if far < 0.2 or far > 1.5 then
		return false
	end
	local k = (far + kAtBody) / far
	local hit = RaycastManager:Raycast(eye, Vec3(eye.x + x * k, eye.y + y * k, eye.z + z * k), flags)
	if hit == nil then
		return false
	end
	local box, q = SpatialEntity(vehicle).aabb, SpatialEntity(vehicle).transform:Inverse() * hit.position
	local grown = 0.1
	return q.x > box.min.x - grown and q.x < box.max.x + grown and q.y > box.min.y - grown and q.y < box.max.y + grown and q.z > box.min.z - grown and q.z < box.max.z + grown
end

local function tellDoor(baseUrl)
	send(baseUrl, string.format('/mark/door/%d%d', door.at[1] and 1 or 0, door.at[2] and 1 or 0), function(response)
		if response == nil or response.status ~= 200 then
			door.old = response ~= nil and response.status == 400 -- (a DLL that doesn't know it: never asked again)
			return
		end
		local n = 0
		for word in string.gmatch(string.sub(response.body, 6), '%S+') do
			n = n + 1
			local a, b, c = string.match(word, '^([%-%d%.]+),([%-%d%.]+),([%-%d%.]+)$')
			door.hands[n] = a ~= nil and Vec3(tonumber(a), tonumber(b), tonumber(c)) or nil
		end
	end)
end

-- The nearest vehicle the use key would put us in: a free seat within its radius of the feet, its place ahead of us.
local function vehiclePrompt(me)
	local camera = ClientUtils:GetCameraTransform()
	local eye, back = camera.trans, camera.forward -- (forward points backwards: the look is its negative)
	local feet = me.soldier.worldTransform.trans
	local best, seat, whose = 1e9, nil, nil
	local iterator = EntityManager:GetIterator('ClientVehicleEntity')
	local entity = iterator ~= nil and iterator:Next() or nil
	local count = 0
	while entity ~= nil and count < 256 do
		count = count + 1
		local place = SpatialEntity(entity).transform
		if place.trans:Distance(feet) < 15.0 then
			local vehicle = ControllableEntity(entity)
			local team = tonumber(vehicle.teamId) or 0
			if team == 0 or team == tonumber(me.teamId) then
				for _, s in ipairs(seats(entity)) do
					local at = (s.at * place).trans
					local d = at:Distance(feet)
					local ahead = (at.x - eye.x) * back.x + (at.z - eye.z) * back.z < 0
					if ahead and d <= s.radius and d < best and s.id < vehicle.entryCount and vehicle:GetPlayerInEntry(s.id) == nil then
						best, seat, whose = d, at, entity
					end
				end
			end
		end
		entity = iterator:Next()
	end
	if seat == nil then
		return nil
	end
	local name = string.match(tostring(VehicleEntityData(whose.data).controllableType or ''), '([^/]*)$')
	-- (Where the look meets it; looking past it, on its near side, where the way to the seat meets it. A hand's breadth out.)
	local flags = RayCastFlags.DontCheckWater | RayCastFlags.DontCheckCharacter
	local hit = RaycastManager:Raycast(eye, Vec3(eye.x - back.x * 5, eye.y - back.y * 5, eye.z - back.z * 5), flags)
	if hit ~= nil then
		local box, q = SpatialEntity(whose).aabb, SpatialEntity(whose).transform:Inverse() * hit.position
		local grown = 0.25
		if q.x < box.min.x - grown or q.x > box.max.x + grown or q.y < box.min.y - grown or q.y > box.max.y + grown or q.z < box.min.z - grown or q.z > box.max.z + grown then
			hit = nil
		end
	end
	hit = hit or RaycastManager:Raycast(eye, seat, flags)
	for h = 1, 2 do
		door.at[h] = door.hands[h] ~= nil and touches(whose, eye, door.hands[h], flags)
	end
	local p = hit ~= nil and hit.position or seat
	local x, y, z = eye.x - p.x, eye.y - p.y, eye.z - p.z
	local out = 0.15 / math.max(0.3, math.sqrt(x * x + y * y + z * z))
	return 'V', p.x + x * out, p.y + y * out, p.z + z * out, name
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
	door.at[1], door.at[2] = false, false
	local kind, x, y, z, name = findPrompt(me)
	if kind == 'V' and not door.old then
		tellDoor(baseUrl)
	else
		door.hands = {}
	end
	local what = kind ~= nil and (kind .. (name or '')) or nil
	-- (It stays where it came up while the same thing is meant: a sign on the thing, not one that follows the look. A vehicle's moves once it's 35 degrees
	-- off the look, or left behind as the vehicle drives.)
	if what ~= nil and what == prompt.what then
		local camera = ClientUtils:GetCameraTransform()
		local eye, back = camera.trans, camera.forward
		local ex, ey, ez = prompt.x - eye.x, prompt.y - eye.y, prompt.z - eye.z
		local far = math.sqrt(ex * ex + ey * ey + ez * ez)
		local dx, dy, dz = x - prompt.x, y - prompt.y, z - prompt.z
		local inSight = -(ex * back.x + ey * back.y + ez * back.z) > 0.82 * far
		if dx * dx + dy * dy + dz * dz < (kind == 'V' and inSight and 4.0 or 0.09) then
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
	if next(soldiers) ~= nil and not keeping() then
		soldiers = {}
	end
	-- (Told with the panels off too: the DLL draws it only with them on, but a dropped kit's place is what a hand reaches for, #23. Off, every 0.5 s.)
	if prompt.due <= 0 then
		local drawn = H.Leaves('InteractionManager')
		prompt.due = (prompt.what ~= nil and string.sub(prompt.what, 1, 1) == 'V' and not door.old) and 0.1 or drawn and 0.2 or 0.5
		tellPrompt(baseUrl, me, prompt.due)
	end
end

-- ---- Our own shots ----

NetEvents:Subscribe('bfvr:sync:mark', function(kind, x, y, z, head)
	if W.url == nil then
		return
	end
	if kind == 'points' then
		if H.Leaves('ScoreAggregator') then
			-- (with the reason's StatEvent when the server tells it, #104: an older DLL reads the number alone)
			local stat = tonumber(y)
			send(W.url, stat ~= nil and stat >= 0 and string.format('/mark/points/%d_%d', math.floor(tonumber(x) or 0), math.floor(stat))
				or string.format('/mark/points/%d', math.floor(tonumber(x) or 0)))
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

-- (The bench: how many soldiers are kept; as many as the game has.)
function W.Kept()
	local n = 0
	for _ in pairs(soldiers) do
		n = n + 1
	end
	return n
end

function W.Forget()
	soldiers, making = {}, {}
	prompt.said, prompt.what = '-', nil
end

return W
