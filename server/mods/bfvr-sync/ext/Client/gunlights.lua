-- The light and laser on the player's own gun (#78). The game's flashlight and the laser's dot are spot lights on the first-person gun's socket
-- (docs/research/aks74u-attachments.md 4, scar-h.md 6): they shine from where the game holds its gun, 30-50 cm from the gun in the VR hand. The VR
-- mod says where the drawn gun is against the game's (its GET /gun, src/gunwire.h) and the light is carried over by the same move every frame,
-- after the game has placed it (the game places it anew each frame: nothing to put back). Only this client's own view: the others see their own.
-- 'bfvr.sync set lights off|on|list|up<m>' for tests.
local Lights = { mode = 'on', line = nil, url = nil }

local TYPE = 'SpotLightEntity'
local REACH = 1.2   -- m from the game's gun: its light sits on it (0.1-0.7 m); and nothing else of its files is placed at all (own)
local ALONG = 0.8   -- and it points where the gun does (a lamp overhead points down)
local LOOK = 500    -- ms between looks for a light while there's none
local STALE = 150   -- ms a gun line stays good

local shift = 0
local gun = { at = 0, inFlight = false, nextTry = 0, ok = 0, failed = 0 }
local wrote = nil -- the place written last frame: still there, the game isn't placing the light any more
local seen = { at = 0, stuck = 0, last = -100000, has = false, moved = 0, off = 0, away = 0 }

-- 'gun x y z x y z r11 .. r33' as a table, nil for anything else.
function Lights.parse(text)
	local rest = string.match(text or '', '^gun (.*)$')
	if rest == nil then
		return nil
	end
	local n = {}
	for word in string.gmatch(rest, '%S+') do
		local v = tonumber(word)
		if v == nil or v ~= v or math.abs(v) > 100000 then
			return nil
		end
		table.insert(n, v)
	end
	if #n ~= 15 then
		return nil
	end
	return n
end

-- The game's file a light comes from ('weapons/accessories/flashlight/flashlight_1p'), '' when it can't be told.
local function fileOf(entity)
	local ok, name = pcall(function() return entity.data.partition.name end)
	return ok and string.lower(tostring(name)) or ''
end

function Lights.firstPerson(file, along, off)
	if string.find(file, '^weapons/accessories/') == nil or string.find(file, '_3p$') ~= nil then
		return false
	end
	-- (a pistol's laser is one file for everybody: it must sit on our gun's own line and point along it; nobody else can stand there)
	return string.find(file, 'pistol_laser$') == nil or (along > 0.97 and off < 0.3)
end

-- How far (dx, dy, dz) is off the line along look.
local function aside(dx, dy, dz, look)
	local d = dx * look.x + dy * look.y + dz * look.z
	return math.sqrt(math.max(0, dx * dx + dy * dy + dz * dz - d * d))
end

local function turned(n, x, y, z)
	return n[7] * x + n[8] * y + n[9] * z, n[10] * x + n[11] * y + n[12] * z, n[13] * x + n[14] * y + n[15] * z
end

-- A point on the game's gun, where the drawn gun has it.
function Lights.carry(n, x, y, z)
	local tx, ty, tz = turned(n, x - n[1], y - n[2], z - n[3])
	return n[4] + tx, n[5] + ty, n[6] + tz
end

local function poll(now)
	if gun.inFlight or now < gun.nextTry or Lights.url == nil then
		return
	end
	gun.inFlight = true
	Net:GetHTTPAsync(Lights.url, function(response)
		gun.inFlight = false
		local t = SharedUtils:GetTimeMS()
		local n = response ~= nil and response.status == 200 and Lights.parse(response.body) or nil
		if n ~= nil then
			gun.line, gun.at, gun.ok = n, t, gun.ok + 1
		else
			-- (503: the gun isn't in the hands just now. Else no VR mod, or one from before this: asked seldom)
			gun.failed = gun.failed + 1
			gun.nextTry = t + ((response ~= nil and response.status == 503) and 100 or 5000)
		end
	end)
end

-- The gun's own light: the nearest spot light to (x, y, z) that points along the view.
-- Its file says whose: 'weapons/accessories/flashlight/flashlight_1p' and 'anpeq2/anpeq2' (the laser) or 'anpeq2/pistol_laser' are the first-person
-- gun's (the last everybody's), the others' shine from '..._3p' (their first-person ones are parked far off), and a street lamp's is the level's.
local function own(x, y, z, look)
	local ok, iterator = pcall(function() return EntityManager:GetIterator(TYPE) end)
	if not ok or iterator == nil then
		return nil
	end
	local best, bestT, bestAway = nil, nil, REACH
	local entity = iterator:Next()
	local count = 0
	while entity ~= nil and count < 2000 do
		count = count + 1
		local t = SpatialEntity(entity).transform
		local dx, dy, dz = t.trans.x - x, t.trans.y - y, t.trans.z - z
		local away = math.sqrt(dx * dx + dy * dy + dz * dz)
		local along = t.forward.x * look.x + t.forward.y * look.y + t.forward.z * look.z
		if away < bestAway and along > ALONG and Lights.firstPerson(fileOf(entity), along, aside(dx, dy, dz, look)) then
			best, bestT, bestAway = entity, t:Clone(), away
		end
		entity = iterator:Next()
	end
	return best, bestT, bestAway
end

local function list()
	local player = PlayerManager:GetLocalPlayer()
	if player == nil or player.soldier == nil then
		return 'no soldier'
	end
	local feet = player.soldier.transform.trans
	local lines, count = {}, 0
	local iterator = EntityManager:GetIterator(TYPE)
	local entity = iterator ~= nil and iterator:Next() or nil
	while entity ~= nil and count < 2000 do
		count = count + 1
		local t = SpatialEntity(entity).transform
		local away = (t.trans - feet).magnitude
		if away < 4 and #lines < 8 then
			table.insert(lines, string.format('%s at (%.3f %.3f %.3f) along (%.3f %.3f %.3f), %.2f m from the feet', fileOf(entity), t.trans.x, t.trans.y, t.trans.z,
				t.forward.x, t.forward.y, t.forward.z, away))
		end
		entity = iterator:Next()
	end
	return string.format('%d spot lights; within 4 m: %s', count, #lines > 0 and table.concat(lines, ' | ') or 'none')
end

function Lights.ask(value)
	local up = tonumber(string.match(value or '', '^up([%-%d%.]+)$') or '')
	shift = up or 0
	if value == 'files' then
		-- (the game's files the level's spot lights come from, with how many of each, and how many of those stand in the level: a weapon light that
		-- isn't shown, such as another player's first-person one, is parked at -9999999)
		local counts, placed, texts, iterator = {}, {}, {}, EntityManager:GetIterator(TYPE)
		local entity = iterator ~= nil and iterator:Next() or nil
		while entity ~= nil do
			local name = fileOf(entity)
			counts[name] = (counts[name] or 0) + 1
			if math.abs(SpatialEntity(entity).transform.trans.x) < 100000 then
				placed[name] = (placed[name] or 0) + 1
			end
			entity = iterator:Next()
		end
		for name, count in pairs(counts) do
			table.insert(texts, name .. ' x' .. count .. ' (' .. (placed[name] or 0) .. ' placed)')
		end
		table.sort(texts, function(a, b) return (string.find(a, '^weapons') and 0 or 1) < (string.find(b, '^weapons') and 0 or 1) end)
		Lights.line = table.concat(texts, ', ')
	elseif value == 'list' then
		local ok, text = pcall(list)
		Lights.line = tostring(text)
	elseif value == 'off' or value == 'on' or up ~= nil then
		Lights.mode, Lights.line = up ~= nil and 'on' or value, nil
	end
end

local function step()
	local now = SharedUtils:GetTimeMS()
	-- (every frame only while the VR mod tells where the gun is; soon again for a VR player whose gun was out of the hands; a flat player's
	-- client looks twice a second)
	local telling = gun.line ~= nil and now - gun.at < STALE
	if not (seen.has and telling) and now - seen.last < (gun.ok > 0 and seen.has and 50 or LOOK) then
		return
	end
	seen.last = now
	local camera = ClientUtils:GetCameraTransform()
	if camera == nil then
		return
	end
	-- The game's gun: the mod's word for it, else (not asked yet) the camera's place, near enough to see whether there's a light at all.
	local fresh = gun.line ~= nil and now - gun.at < STALE
	local n = fresh and gun.line or nil
	local x, y, z = camera.trans.x, camera.trans.y, camera.trans.z
	if n ~= nil then
		x, y, z = n[1], n[2], n[3]
	end
	local entity, t, away = own(x, y, z, camera.forward)
	seen.has = entity ~= nil
	if entity == nil then
		return
	end
	poll(now)
	if n == nil then
		return
	end
	if wrote ~= nil and math.abs(t.trans.x - wrote.x) + math.abs(t.trans.y - wrote.y) + math.abs(t.trans.z - wrote.z) < 0.00001 then
		seen.stuck = seen.stuck + 1 -- (carried once already: again would add up)
		return
	end
	local px, py, pz = Lights.carry(n, t.trans.x, t.trans.y, t.trans.z)
	seen.off = math.sqrt((px - t.trans.x) ^ 2 + (py - t.trans.y) ^ 2 + (pz - t.trans.z) ^ 2)
	seen.away = away
	t.left = Vec3(turned(n, t.left.x, t.left.y, t.left.z))
	t.up = Vec3(turned(n, t.up.x, t.up.y, t.up.z))
	t.forward = Vec3(turned(n, t.forward.x, t.forward.y, t.forward.z))
	t.trans = Vec3(px, py + shift, pz)
	SpatialEntity(entity).transform = t
	wrote = { x = t.trans.x, y = t.trans.y, z = t.trans.z }
	seen.moved = seen.moved + 1
end

-- Every frame, after the game has placed its lights.
function Lights.step(poseUrl)
	if Lights.mode == 'off' then
		return
	end
	Lights.url = string.gsub(poseUrl, '/pose$', '/gun')
	local ok, why = pcall(step)
	if not ok then
		Lights.mode, Lights.line = 'off', 'stopped: ' .. tostring(why)
	end
end

function Lights.summary()
	return string.format('%s, %s; %.2f m from the game\'s gun, carried %.2f m, %d frames (%d left be); gun line ok %d failed %d%s', Lights.mode,
		seen.has and 'one on the gun' or 'none on the gun', seen.away, seen.off, seen.moved, seen.stuck, gun.ok, gun.failed,
		Lights.line ~= nil and ('; ' .. Lights.line) or '')
end

return Lights
