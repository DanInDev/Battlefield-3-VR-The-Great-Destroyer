-- The light and laser on the player's own gun (#78): research, off unless asked ('bfvr.sync set lights list|up <m>|off').
-- The game's flashlight and the laser's dot are SpotLightEntityData on the first-person gun's socket (docs/research/aks74u-attachments.md 4,
-- scar-h.md 6): they shine from where the game holds its gun, not from the gun in the VR hand. This finds them among the client's entities and moves them.
local Lights = { mode = 'off', shift = 0, line = nil, moved = 0 }

local kTypes = { 'ClientSpotLightEntity', 'SpotLightEntity', 'ClientLocalLightEntity', 'LocalLightEntity', 'ClientLightEntity', 'LightEntity' }

local function near()
	local player = PlayerManager:GetLocalPlayer()
	local soldier = player ~= nil and player.soldier or nil
	return soldier ~= nil and soldier.transform.trans or nil
end

-- Every light entity within reach of the player's feet: { entity, type, transform, away }.
local function found(reach)
	local feet, out, notes = near(), {}, {}
	if feet == nil then
		return out, 'no soldier'
	end
	for _, name in ipairs(kTypes) do
		local ok, iterator = pcall(function() return EntityManager:GetIterator(name) end)
		if ok and iterator ~= nil then
			local count = 0
			local entity = iterator:Next()
			while entity ~= nil and count < 2000 do
				count = count + 1
				local good, t = pcall(function() return SpatialEntity(entity).transform end)
				if good and t ~= nil then
					local d = t.trans - feet
					if d.magnitude < reach then
						table.insert(out, { entity = entity, type = name, transform = t, away = d.magnitude })
					end
				end
				entity = iterator:Next()
			end
			table.insert(notes, name .. ' ' .. count)
		else
			table.insert(notes, name .. ' none')
		end
	end
	return out, table.concat(notes, ', ')
end

function Lights.ask(value)
	local up = string.match(value or '', '^up([%-%d%.]+)$')
	Lights.mode, Lights.shift, Lights.moved, Lights.line = up and 'up' or value, tonumber(up) or 0, 0, nil
	if value ~= 'list' then
		return
	end
	local kinds = {}
	pcall(function()
		EntityManager:TraverseAllEntities(function(entity)
			local name = entity.typeInfo.name
			if string.find(name, 'Light') then
				kinds[name] = (kinds[name] or 0) + 1
			end
		end)
	end)
	local parts = {}
	for name, count in pairs(kinds) do
		table.insert(parts, name .. ' x' .. count)
	end
	local here, notes = found(4)
	local lines = { 'all with Light in their name: ' .. table.concat(parts, ', '), notes }
	for i, l in ipairs(here) do
		if i <= 12 then
			local t = l.transform
			table.insert(lines, string.format('%s #%s at (%.3f %.3f %.3f) along (%.3f %.3f %.3f), %.2f m from the feet', l.type, tostring(l.entity.instanceId),
				t.trans.x, t.trans.y, t.trans.z, t.forward.x, t.forward.y, t.forward.z, l.away))
		end
	end
	Lights.line = table.concat(lines, ' | ')
end

-- Every frame, after the game has placed them.
function Lights.step()
	if Lights.mode ~= 'up' then
		return
	end
	local here = found(4)
	for _, l in ipairs(here) do
		local ok, why = pcall(function()
			local t = l.transform:Clone()
			t.trans = Vec3(t.trans.x, t.trans.y + Lights.shift, t.trans.z)
			SpatialEntity(l.entity).transform = t
		end)
		if ok then
			Lights.moved = Lights.moved + 1
		else
			Lights.line = 'not moved: ' .. tostring(why)
		end
	end
	Lights.line = string.format('up %.2f: %d lights near, %d writes', Lights.shift, #here, Lights.moved)
end

return Lights
