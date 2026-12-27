-- Suppression's effect on a VR player's gun (#126, the owner 2026-12-22: "being suppressed as a VR player can be really bothersome ... its effect
-- on the gun"): the server's rule (bfvr.sync suppression <0..1>, the host's launcher [host] suppression) scales what suppression adds to this
-- client's own guns: each gun's GunSwayData suppressionModifierUnzoomed and suppressionModifierZoomed (a GunSwayStanceZoomModifierData each: its
-- dispersionMod's min angle, max angle, increase per shot and decrease per second, the recoil's magnitude and angle, the lag's yaw and pitch). Read on
-- the bench (bfvr.sync gundata, 2026-12-22): the L85A2 1.5/0/0.1/1, recoil 1/1.5, lag 0/0; the M9 0/0/0.1/0, 0/1, 0/0. The zeros a gun suppression
-- leaves alone: each value is what full suppression adds.
-- Since 0.2.43 a VR player's guns all scatter alike while suppressed (__shared/gunsway.lua: the server's rule x how suppressed x a degree), so the
-- game's own part, different on each gun, is taken down to TRACE of itself whatever the rule: not to nothing, or how suppressed couldn't be read
-- any more (gunsway.lua: the live factor against this data's). The rule 0: nothing of either.
-- Only on a VR player's client (its bridge answering with a pose lately): spread is worked out by each client for its own shots, so a plain VU
-- player and every bot (the server's data) keep the game's. The VR player's copy of every gun's data is scaled, the guns of others included: theirs
-- are worked out on their own clients.

local LevelData = require('__shared/leveldata') -- (#139: the guns' data by its ids, never held past the level's end)

local S = {
	list = {},       -- { data = its GunSwayData kept (leveldata.lua), own = { [field] = { the values as loaded } } }
	byGuid = {},     -- instance guid -> index in list
	applied = 1.0,   -- the scale written now
	wanted = 1.0,    -- the server's rule
	level = nil,     -- the level these were loaded for
	written = 0, failed = 0, why = nil,
}

local TRACE = 0.01 -- what is left of the game's own while the rule isn't 0
local FIELDS = { 'suppressionModifierUnzoomed', 'suppressionModifierZoomed' }

local function read(data)
	local own = {}
	for _, f in ipairs(FIELDS) do
		local m = data[f]
		if m == nil then
			return nil
		end
		local d = m.dispersionMod
		own[f] = {
			min = d.minAngleModifier, max = d.maxAngleModifier, inc = d.increasePerShotModifier, dec = d.decreasePerSecondModifier,
			mag = m.recoilMagnitudeMod, angle = m.recoilAngleMod, yaw = m.lagYawMod, pitch = m.lagPitchMod,
		}
	end
	return own
end

local function write(entry, scale)
	local ok, why = pcall(function()
		local data = entry.data:Get()
		data:MakeWritable()
		for _, f in ipairs(FIELDS) do
			local o = entry.own[f]
			local m = data[f]
			local d = m.dispersionMod
			d.minAngleModifier = o.min * scale
			d.maxAngleModifier = o.max * scale
			d.increasePerShotModifier = o.inc * scale
			d.decreasePerSecondModifier = o.dec * scale
			m.dispersionMod = d
			m.recoilMagnitudeMod = o.mag * scale
			m.recoilAngleMod = o.angle * scale
			m.lagYawMod = o.yaw * scale
			m.lagPitchMod = o.pitch * scale
			data[f] = m
		end
	end)
	if ok then
		S.written = S.written + 1
	else
		S.failed = S.failed + 1
		S.why = tostring(why)
	end
	return ok
end

Events:Subscribe('Level:LoadResources', function(levelName)
	-- (a new level's guns: its partitions load again. The same map's round again loads none: kept, as bfvr-sync's autoreload learned, #130)
	if levelName ~= S.level then
		S.list, S.byGuid, S.level = {}, {}, levelName
	end
end)

Events:Subscribe('Partition:Loaded', function(partition)
	for _, instance in pairs(partition.instances) do
		if instance:Is('GunSwayData') then
			local ok, data = pcall(function() return GunSwayData(instance) end)
			local own = ok and data ~= nil and read(data) or nil
			if own ~= nil then
				local guid = tostring(instance.instanceGuid)
				local entry = { data = LevelData.Keep(partition, instance, GunSwayData), own = own }
				local at = S.byGuid[guid]
				if at == nil then
					table.insert(S.list, entry)
					S.byGuid[guid] = #S.list
				else
					S.list[at] = entry
				end
				if S.applied ~= 1.0 then
					write(entry, S.applied)
				end
			end
		end
	end
end)

-- The scale wanted now: a trace (none by the rule 0) on a VR player's client, else the game's (1). Written to every gun when it changes.
function S.Step(isVr)
	local want = isVr and (S.wanted > 0 and TRACE or 0) or 1.0
	if want == S.applied or LevelData.ending then -- (a level ending: written once the next one is there)
		return
	end
	S.written, S.failed = 0, 0
	for _, entry in ipairs(S.list) do
		write(entry, want)
	end
	S.applied = want
end

function S.Report()
	local sample = ''
	for _, entry in ipairs(S.list) do
		local ok, m = pcall(function() return entry.data:Get().suppressionModifierUnzoomed end)
		if ok and m ~= nil and entry.own.suppressionModifierUnzoomed.min ~= 0 then
			sample = string.format('; one gun now min %.3g (as loaded %.3g), recoil angle %.3g (%.3g)', m.dispersionMod.minAngleModifier,
				entry.own.suppressionModifierUnzoomed.min, m.recoilAngleMod, entry.own.suppressionModifierUnzoomed.angle)
			break
		end
	end
	return string.format('suppression x%.2f wanted, x%.2f written to %d guns (%d failed%s)%s', S.wanted, S.applied, S.written, S.failed,
		S.why and (': ' .. S.why) or '', sample)
end

return S
