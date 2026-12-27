-- The parts of the game's HUD a VR player turned off (the VR settings panel's HUD page), or has by a gesture instead (the owner, 2026-12-16: "such as the scouting gesture shows FLAG positions or
-- MCOM positions"): taken off the game's own screens, so they don't float in the view as well. Which: asked of the VR mod on 127.0.0.1,
--   GET /hud/without   ->   the stems of the widgets' names, a space between ("CapturepointManager"), or "-" for none
-- With no answer (no VR mod: a plain VU player; or one from before this) nothing is ever taken off.
--
-- The game names every part of its HUD: a screen (UIGraphAsset, "UI/Flow/Screen/HudConquestScreen") has nodes, its WidgetNodes' instanceName the part
-- ("Minimap_01", "TicketCounter_01"; the list: docs/research/hud-layout.md). A node taken out as the screen comes up is never made. It stays out
-- till the client loads the level again: a setting changed in between counts from the next level.

local H = { without = nil, due = 0, asking = false, taken = 0, last = '-', error = nil }

local kAgain = 2.0    -- asked again this soon with no answer (seconds)
local kRefresh = 5.0  -- and this often with one: the VR settings panel changes it in the game

local function wanted(text)
	local stems = {}
	for word in string.gmatch(text or '', '%S+') do
		if string.match(word, '^%a+$') then
			table.insert(stems, word)
		end
	end
	return stems
end

function H.Update(deltaTime, baseUrl)
	H.url = baseUrl
	H.due = H.due - deltaTime
	if H.due > 0 or H.asking then
		return
	end
	H.asking = true
	H.due = kAgain
	Net:GetHTTPAsync((string.gsub(baseUrl, '/pose$', '/hud/without')), function(response)
		H.asking = false
		if response ~= nil and response.status == 200 then
			H.without = wanted(response.body)
			H.due = kRefresh
		end
	end)
end

-- Whether the player has that part elsewhere or off (a widget's stem, or "Nametags": the names over people, which are no widget).
function H.Leaves(stem)
	for _, s in ipairs(H.without or {}) do
		if s == stem then
			return true
		end
	end
	return false
end

local function take(screen)
	if H.without == nil or #H.without == 0 then
		return
	end
	local asset = UIGraphAsset(screen)
	-- (The HUD's own screens, the chat's and the soldier's crosshair's: the last two are screens of their own.)
	local screenName = tostring(asset.name)
	if not (string.match(screenName, '/Hud%w*Screen$') or string.match(screenName, '/ChatLogScreen$') or string.match(screenName, '/CrosshairDefault$')) then
		return
	end
	for i = #asset.nodes, 1, -1 do
		local node = asset.nodes[i]
		if node ~= nil and node:Is('WidgetNode') then
			local name = tostring(WidgetNode(node).instanceName)
			for _, stem in ipairs(H.without) do
				if string.sub(name, 1, #stem) == stem then
					asset:MakeWritable()
					asset.nodes:erase(i)
					H.taken, H.last = H.taken + 1, name
					break
				end
			end
		end
	end
end

-- The screen the game brings up, told to the VR mod (issue #102: its flat view follows the game's menu, not presses counted), as
--   GET /ui/screen/<the screen's name without its folder>
local function tell(screen)
	if H.url == nil then
		return
	end
	local name = string.match(tostring(UIGraphAsset(screen).name), '([%w_]+)$')
	if name ~= nil then
		Net:GetHTTPAsync((string.gsub(H.url, '/pose$', '/ui/screen/' .. name)), function() end)
	end
end

Hooks:Install('UI:PushScreen', 1, function(hook, screen)
	pcall(tell, screen)
	local ok, err = pcall(take, screen)
	if not ok then
		H.error = tostring(err)
	end
end)

return H
