-- The light and laser on the player's own gun (#78). The game's flashlight and the laser's dot are spot lights on the first-person gun's socket
-- (docs/research/aks74u-attachments.md 4, scar-h.md 6): they shine from where the game holds its gun, 30-50 cm from the gun in the VR hand. The VR
-- mod says where the drawn gun is against the game's (its GET /gun, src/gunwire.h) and the light is carried over by the same move every frame,
-- after the game has placed it (the game places it anew each frame: nothing to put back). Only this client's own view: the others see their own.
-- 'bfvr.sync set lights off|on|list|up<m>' for tests.
local Lights = { mode = 'on', line = nil, url = nil }

local TYPE = 'SpotLightEntity'
local REACH = 1.2   -- m from the game's gun: its light sits on it (0.1-0.7 m); a street lamp or another's light seldom comes so near
local ALONG = 0.8   -- and it points where the gun does (a lamp overhead points down)
local LOOK = 500    -- ms between looks for a light while there's none
local STALE = 150   -- ms a gun line stays good

local shift = 0
local gun = { at = 0, inFlight = false, nextTry = 0, ok = 0, failed = 0 }
local seen = { at = 0, last = -100000, has = false, moved = 0, off = 0, away = 0 }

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
		-- (a light shines along its -forward or its forward, by the socket: either way in line with the view)
		local along = math.abs(t.forward.x * look.x + t.forward.y * look.y + t.forward.z * look.z)
		if away < bestAway and along > ALONG then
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
			table.insert(lines, string.format('at (%.3f %.3f %.3f) along (%.3f %.3f %.3f), %.2f m from the feet', t.trans.x, t.trans.y, t.trans.z,
				t.forward.x, t.forward.y, t.forward.z, away))
		end
		entity = iterator:Next()
	end
	return string.format('%d spot lights; within 4 m: %s', count, #lines > 0 and table.concat(lines, ' | ') or 'none')
end

function Lights.ask(value)
	local up = tonumber(string.match(value or '', '^up([%-%d%.]+)$') or '')
	shift = up or 0
	if value == 'all' then
		-- (every spot light's place: where a level is dark enough to see a beam)
		local places, iterator = {}, EntityManager:GetIterator(TYPE)
		local entity = iterator ~= nil and iterator:Next() or nil
		while entity ~= nil and #places < 200 do
			local t = SpatialEntity(entity).transform.trans
			table.insert(places, string.format('%.0f,%.0f,%.0f', t.x, t.y, t.z))
			entity = iterator:Next()
		end
		Lights.line = table.concat(places, ' ')
	elseif value == 'list' then
		local ok, text = pcall(list)
		Lights.line = tostring(text)
	elseif value == 'off' or value == 'on' or up ~= nil then
		Lights.mode, Lights.line = up ~= nil and 'on' or value, nil
	end
end

local function step()
	local now = SharedUtils:GetTimeMS()
	if not seen.has and now - seen.last < LOOK then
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
	local px, py, pz = Lights.carry(n, t.trans.x, t.trans.y, t.trans.z)
	seen.off = math.sqrt((px - t.trans.x) ^ 2 + (py - t.trans.y) ^ 2 + (pz - t.trans.z) ^ 2)
	seen.away = away
	t.left = Vec3(turned(n, t.left.x, t.left.y, t.left.z))
	t.up = Vec3(turned(n, t.up.x, t.up.y, t.up.z))
	t.forward = Vec3(turned(n, t.forward.x, t.forward.y, t.forward.z))
	t.trans = Vec3(px, py + shift, pz)
	SpatialEntity(entity).transform = t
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
	return string.format('%s, %s; %.2f m from the game\'s gun, carried %.2f m, %d frames; gun line ok %d failed %d%s', Lights.mode,
		seen.has and 'one on the gun' or 'none on the gun', seen.away, seen.off, seen.moved, gun.ok, gun.failed,
		Lights.line ~= nil and ('; ' .. Lights.line) or '')
end

return Lights
