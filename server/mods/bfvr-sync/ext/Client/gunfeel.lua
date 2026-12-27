-- What the game itself adds to where a VR player's bullets go (#167, the owner 2026-12-27: "the bullets often went all over the place"): its own recoil
-- and its hip spread, in this client's copy of every gun's GunSwayData. The hands aim a VR player's gun and the mod draws its kick, so
--   kick   (bfvr.sync gamekick <0..1>)  what is left of the game's own recoil, which climbs the weapon camera on top of the drawn gun's kick: 0 none,
--          1 the game's (up to 9.6 degrees above the written look in the owner's match of 2026-12-27);
--   spread (bfvr.sync spread <0..1>)    the scatter from the hip: 0 as the same gun has it at its sights, 1 the game's hip fire. Free hands never zoom, or
--          only with the sights at the eye. A shotgun's pellets keep their pattern: it's in the sights' numbers too.
-- Jumping and sprinting keep the game's. As suppression.lua: only on a VR player's client, recoil and spread being each client's own for its own shots;
-- bots (the server's data) and players without VR keep the game's. The DLL's own finder of the hip scatter (skin.cpp ClearRifleSpread) changes a row
-- only while it reads as it left it, so what is written here stays.

local LevelData = require('__shared/leveldata') -- (#139: the guns' data by its ids, never held past the level's end)

local F = {
	list = {},                              -- { data = its GunSwayData kept (leveldata.lua), own = { [stance] = the numbers as loaded } }
	byGuid = {},                            -- instance guid -> index in list
	applied = { kick = 1.0, spread = 1.0 }, -- written now
	wanted = { kick = 1.0, spread = 1.0 },  -- the server's rule
	level = nil,
	written = 0, failed = 0, why = nil,
}

local STANCES = { 'stand', 'crouch', 'prone' }
local ZOOMS = { 'noZoom', 'zoom' }
local RECOIL = { 'recoilAmplitudeMax', 'recoilAmplitudeIncPerShot', 'horizontalRecoilAmplitudeIncPerShotMin', 'horizontalRecoilAmplitudeIncPerShotMax',
	'horizontalRecoilAmplitudeMax' }
local MOVES = { 'baseValue', 'moving' }
local SCATTER = { 'minAngle', 'maxAngle', 'increasePerShot', 'decreasePerSecond' }

local function read(data)
	local own = {}
	for _, stance in ipairs(STANCES) do
		own[stance] = {}
		for _, zoom in ipairs(ZOOMS) do
			local from, to = data[stance][zoom], { recoil = {} }
			for _, f in ipairs(RECOIL) do
				to.recoil[f] = from.recoil[f]
			end
			for _, move in ipairs(MOVES) do
				to[move] = {}
				for _, f in ipairs(SCATTER) do
					to[move][f] = from[move][f]
				end
			end
			own[stance][zoom] = to
		end
	end
	return own
end

local function write(entry, kick, spread)
	local ok, why = pcall(function()
		local data = entry.data:Get()
		data:MakeWritable()
		for _, stance in ipairs(STANCES) do
			local s = data[stance]
			for _, zoom in ipairs(ZOOMS) do
				local own, z = entry.own[stance][zoom], s[zoom]
				local r = z.recoil
				for _, f in ipairs(RECOIL) do
					r[f] = own.recoil[f] * kick
				end
				z.recoil = r
				if zoom == 'noZoom' then
					for _, move in ipairs(MOVES) do
						local d, sights = z[move], entry.own[stance].zoom[move]
						for _, f in ipairs(SCATTER) do
							d[f] = sights[f] + (own[move][f] - sights[f]) * spread
						end
						z[move] = d
					end
				end
				s[zoom] = z
			end
			data[stance] = s
		end
	end)
	if ok then
		F.written = F.written + 1
	else
		F.failed = F.failed + 1
		F.why = tostring(why)
	end
	return ok
end

Events:Subscribe('Level:LoadResources', function(levelName)
	if levelName ~= F.level then -- (the same map's round again may load none: kept, as suppression.lua)
		F.list, F.byGuid, F.level = {}, {}, levelName
	end
end)

Events:Subscribe('Partition:Loaded', function(partition)
	for _, instance in pairs(partition.instances) do
		if instance:Is('GunSwayData') then
			local ok, own = pcall(function() return read(GunSwayData(instance)) end)
			if ok then
				local guid = tostring(instance.instanceGuid)
				local entry = { data = LevelData.Keep(partition, instance, GunSwayData), own = own }
				local at = F.byGuid[guid]
				if at == nil then
					table.insert(F.list, entry)
					F.byGuid[guid] = #F.list
				else
					F.list[at] = entry
				end
				if F.applied.kick ~= 1.0 or F.applied.spread ~= 1.0 then
					write(entry, F.applied.kick, F.applied.spread)
				end
			else
				F.failed, F.why = F.failed + 1, tostring(own)
			end
		end
	end
end)

-- The rule on a VR player's client, else the game's: written to every gun when it changes.
function F.Step(isVr)
	local kick, spread = isVr and F.wanted.kick or 1.0, isVr and F.wanted.spread or 1.0
	if (kick == F.applied.kick and spread == F.applied.spread) or LevelData.ending then
		return
	end
	F.written, F.failed, F.why = 0, 0, nil
	for _, entry in ipairs(F.list) do
		write(entry, kick, spread)
	end
	F.applied.kick, F.applied.spread = kick, spread
end

function F.Report()
	local sample = ''
	for _, entry in ipairs(F.list) do
		local own = entry.own.stand.noZoom
		if own.recoil.recoilAmplitudeIncPerShot ~= 0 and own.baseValue.minAngle ~= entry.own.stand.zoom.baseValue.minAngle then
			local ok, r, d = pcall(function()
				local now = entry.data:Get().stand.noZoom
				return now.recoil.recoilAmplitudeIncPerShot, now.baseValue.minAngle
			end)
			if ok then
				sample = string.format('; one gun now climbs %.3g a shot (as loaded %.3g), hip scatter %.3g (%.3g)', r, own.recoil.recoilAmplitudeIncPerShot, d,
					own.baseValue.minAngle)
				break
			end
		end
	end
	return string.format('gamekick x%.2f, spread x%.2f written to %d guns (%d failed%s)%s', F.applied.kick, F.applied.spread, F.written, F.failed,
		F.why and (': ' .. F.why) or '', sample)
end

return F
