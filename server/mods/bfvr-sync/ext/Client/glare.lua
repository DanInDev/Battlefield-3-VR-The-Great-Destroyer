-- The lens flares and the lights' glare out of a VR player's eyes (#166, the owner 2026-12-27: "VR makes it very difficult to use and see through").
-- The game draws both as LensFlareEntityData: the sun's and the lamps' in the levels' files, a flashlight's and a laser sight's in
-- weapons/accessories/. Each element's size is taken to nothing in this client's copy; the light itself, on the walls and in the beam, is another
-- entity and stays. What each player wants is their own bf3vr.ini's ([together] lens_flare, light_glare: the VR mod's GET /look/flares, "flares 0 0");
-- no answer (no VR mod, or an older one): the game's.
-- 'bfvr.sync set glare list' for tests: what was found.

local LevelData = require('__shared/leveldata')

local G = {
	list = {},     -- { data = kept, sizes = { { x, y } per element }, lights = a light's glare, file = its partition }
	byGuid = {},
	flare = true, glare = true, -- drawn as the game has them, as asked last
	level = nil, askAt = 0, inFlight = false, written = 0, failed = 0, why = nil,
}

-- A flashlight's or a laser's, by the file it's in.
function G.OfLight(file)
	file = string.lower(file or '')
	return string.find(file, '^weapons/') ~= nil or string.find(file, 'flashlight') ~= nil or string.find(file, 'laser') ~= nil
end

local function write(entry)
	local shown = G.flare
	if entry.lights then
		shown = G.glare
	end
	if shown == entry.shown then
		return
	end
	local ok, why = pcall(function()
		local data = entry.data:Get()
		data:MakeWritable()
		for i, own in ipairs(entry.sizes) do
			local e = data.elements[i]
			e.size = shown and Vec2(own.x, own.y) or Vec2(0, 0)
			data.elements[i] = e
		end
	end)
	if ok then
		entry.shown = shown
		G.written = G.written + 1
	else
		G.failed, G.why = G.failed + 1, tostring(why)
	end
end

Events:Subscribe('Level:LoadResources', function(levelName)
	if levelName ~= G.level then
		G.list, G.byGuid, G.level = {}, {}, levelName
	end
end)

Events:Subscribe('Partition:Loaded', function(partition)
	for _, instance in pairs(partition.instances) do
		if instance:Is('LensFlareEntityData') then
			local ok, sizes = pcall(function()
				local out = {}
				for i, e in ipairs(LensFlareEntityData(instance).elements) do
					out[i] = { x = e.size.x, y = e.size.y }
				end
				return out
			end)
			if ok then
				local guid = tostring(instance.instanceGuid)
				local entry = { data = LevelData.Keep(partition, instance, LensFlareEntityData), sizes = sizes, lights = G.OfLight(partition.name),
					file = tostring(partition.name), shown = true }
				local at = G.byGuid[guid]
				if at == nil then
					table.insert(G.list, entry)
					G.byGuid[guid] = #G.list
				else
					G.list[at] = entry
				end
				write(entry)
			else
				G.failed, G.why = G.failed + 1, tostring(sizes)
			end
		end
	end
end)

function G.Want(flare, glare)
	G.flare, G.glare = flare, glare
	if LevelData.ending then
		return
	end
	for _, entry in ipairs(G.list) do
		write(entry)
	end
end

-- Asked of the VR mod: every 5 s till it answers, then every 30 s (its ini can be changed in play).
function G.Step(poseUrl, now)
	if G.inFlight or now < G.askAt then
		return
	end
	G.inFlight, G.askAt = true, now + 5000
	Net:GetHTTPAsync((string.gsub(poseUrl, '/pose$', '/look/flares')), function(response)
		G.inFlight = false
		local flare, glare
		if response ~= nil and response.status == 200 then
			flare, glare = string.match(response.body or '', '^flares (%d) (%d)$')
		end
		if flare ~= nil then
			G.askAt = SharedUtils:GetTimeMS() + 30000
			G.Want(flare == '1', glare == '1')
		end
	end)
end

function G.Report(all)
	local lights, off = 0, 0
	local files = {}
	for _, entry in ipairs(G.list) do
		lights = lights + (entry.lights and 1 or 0)
		off = off + (entry.shown and 0 or 1)
		if all then
			table.insert(files, (entry.lights and 'light ' or 'flare ') .. entry.file .. ' x' .. #entry.sizes)
		end
	end
	return string.format('lens flares: %d found, %d of them lights\' glare, %d left out (%d failed%s)', #G.list, lights, off, G.failed,
		G.why and (': ' .. G.why) or '') .. (all and ('; ' .. table.concat(files, ', ')) or '')
end

return G
