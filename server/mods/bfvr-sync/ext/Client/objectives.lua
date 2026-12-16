-- The round's objectives for the VR mod's scout's look (the owner, 2026-12-06: a hand flat at the brow shows the in-world markers; the
-- DLL's objmarks.h draws them). Every 2 s on a change, and every 10 s regardless (a line lost on its way, the VR mod not listening yet, was never told
-- again: Rush's stations don't change for a whole stage; 2026-12-16), told on 127.0.0.1 as
--   GET /objectives/<my team>/<flags seen>/<M-COMs seen>/<entry>_<entry>_...   (or .../- with none)
-- an entry "<kind>,<label>,<team>,<state>,<x>,<y>,<z>": kind F a capture point (Conquest's flags; the HQs left out) or M an M-COM (Rush:
-- the interaction a soldier arms it at), label its letter ('-' unknown: a '?' would start the URL's query), team its owner (0 none), state c held, x changing hands, n neither
-- (M-COMs: n), x y z the world's metres. ('_' between entries: VU's HTTP call percent-encodes a '~'.) Read with pcall throughout: a type or field this VU build lacks reads as none, never an error.

local O = {}

local kEvery = 2.0
local kAgain = 10.0
local kSame = 3.0 -- M-COM interactions this close are one station (metres)

local state = { due = 0, said = nil, told = 0, sinceTold = 0 }

local function position(entity)
	local ok, t = pcall(function() return SpatialEntity(entity).transform.trans end)
	if ok and t ~= nil then
		return t.x, t.y, t.z
	end
	return nil
end

local function iterate(typeName, each)
	local ok, iterator = pcall(function() return EntityManager:GetIterator(typeName) end)
	if not ok or iterator == nil then
		return
	end
	local entity = iterator:Next()
	local count = 0
	while entity ~= nil and count < 256 do
		count = count + 1
		pcall(each, entity)
		entity = iterator:Next()
	end
end

local function isHq(point)
	local okData, hq = pcall(function()
		local data = point.data
		return data ~= nil and data:Is('CapturePointEntityData') and CapturePointEntityData(data).capturableType == 1
	end)
	if okData and hq then
		return true
	end
	local okName, name = pcall(function() return CapturePointEntity(point).name end)
	return okName and name ~= nil and string.sub(name, -2) == 'HQ'
end

local function flags(entries)
	local seen = 0
	iterate('ClientCapturePointEntity', function(entity)
		seen = seen + 1
		if isHq(entity) then
			return
		end
		local point = CapturePointEntity(entity)
		local x, y, z = position(entity)
		if x == nil then
			return
		end
		local name = tostring(point.name or '')
		local label = string.match(name, '([A-Ga-g])$') or '-'
		local team = tonumber(point.team) or 0
		-- (What a point reads, watched through captures on Grand Bazaar, 2026-12-16: nobody's yet: team 0, contested TRUE, controlled false; its flag on
		-- the way up or down: that flag's team, contested false, controlled false, location 0 to 1; held: controlled true.)
		local held = point.controlled and 'c' or (team ~= 0 and 'x' or 'n')
		table.insert(entries, string.format('F,%s,%d,%s,%.1f,%.1f,%.1f', string.upper(label), team, held, x, y, z))
	end)
	return seen
end

local function mcoms(entries)
	local found = {}
	-- (Only in Rush: the levels keep the stations' interactions in the other modes too, and Team Deathmatch on Operation Metro showed an A and a B,
	-- 2026-12-17.)
	if not string.match(tostring(SharedUtils:GetCurrentGameMode()), 'Rush') then
		return 0
	end
	iterate('ClientInteractionEntity', function(entity)
		if entity.data == nil or not entity.data:Is('GameInteractionEntityData') then
			return
		end
		local x, y, z = position(entity)
		if x == nil then
			return
		end
		for _, p in ipairs(found) do
			local dx, dy, dz = p[1] - x, p[2] - y, p[3] - z
			if dx * dx + dy * dy + dz * dz < kSame * kSame then
				return
			end
		end
		table.insert(found, { x, y, z })
	end)
	for _, p in ipairs(found) do
		table.insert(entries, string.format('M,-,2,n,%.1f,%.1f,%.1f', p[1], p[2], p[3]))
	end
	return #found
end

function O.Update(deltaTime, baseUrl)
	state.due = state.due - deltaTime
	state.sinceTold = state.sinceTold + deltaTime
	if state.due > 0 then
		return
	end
	state.due = kEvery
	local me = PlayerManager:GetLocalPlayer()
	local team = (me ~= nil and tonumber(me.teamId)) or 0
	local entries = {}
	local okF, nFlags = pcall(flags, entries)
	local okM, nMcoms = pcall(mcoms, entries)
	local text = string.format('%d/%d/%d/%s', team, okF and nFlags or -1, okM and nMcoms or -1,
		#entries > 0 and table.concat(entries, '_') or '-')
	if text ~= state.said or state.sinceTold >= kAgain then
		state.said, state.told, state.sinceTold = text, state.told + 1, 0
		Net:GetHTTPAsync((string.gsub(baseUrl, '/pose$', '/objectives/' .. text)), function(response) end)
	end
end

-- The player's team for the wrist minimap (radar.h, #89): every 0.5 s on a change (to the metre), and every 5 s regardless (the DLL drops a
-- line older than 15 s: a team gone quiet, or a client that stopped telling, isn't kept for ever), told on 127.0.0.1 as
--   GET /mates/<entry>_<entry>_...   (or /mates/- with none)
-- an entry "<S|T>,<x>,<z>": S a squad mate, T a teammate in another squad, x z the soldier's place on the ground (world metres). Living soldiers
-- only, ourselves left out; a teammate in a vehicle has no soldier here and is left out too. (Enemies: BF3's minimap shows the spotted ones;
-- the spotting isn't read yet.)
local kMatesEvery = 0.5
local kMatesAgain = 5.0
local mates = { due = 0, said = nil, sinceTold = 0 }

function O.Mates(deltaTime, baseUrl)
	mates.due = mates.due - deltaTime
	mates.sinceTold = mates.sinceTold + deltaTime
	if mates.due > 0 then
		return
	end
	mates.due = kMatesEvery
	local me = PlayerManager:GetLocalPlayer()
	if me == nil then
		return
	end
	local team, squad = tonumber(me.teamId) or 0, tonumber(me.squadId) or 0
	local entries = {}
	for _, player in pairs(PlayerManager:GetPlayers()) do
		pcall(function()
			if player.id == me.id or tonumber(player.teamId) ~= team or #entries >= 32 then
				return
			end
			local soldier = player.soldier
			if soldier == nil or not soldier.isAlive then
				return
			end
			local t = soldier.worldTransform.trans
			local kind = (squad ~= 0 and tonumber(player.squadId) == squad) and 'S' or 'T'
			table.insert(entries, string.format('%s,%.0f,%.0f', kind, t.x, t.z))
		end)
	end
	local text = #entries > 0 and table.concat(entries, '_') or '-'
	if text ~= mates.said or mates.sinceTold >= kMatesAgain then
		mates.said, mates.sinceTold = text, 0
		Net:GetHTTPAsync((string.gsub(baseUrl, '/pose$', '/mates/' .. text)), function(response) end)
	end
end

function O.Forget()
	state.said = nil
	mates.said = nil
end

return O
