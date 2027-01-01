-- The server's part of #167. The server runs its own copy of every round a player fires, with its own recoil and hip spread (bench, 2026-12-27: with the
-- client's recoil at 0 the server's rounds still climbed 0.25 degrees a shot). The guns' data is shared with the bots here, so it's left alone: this works
-- on the live GunSway of a VR player's own gun, after each of the server's updates.
--   kick:   of what the game added to the recoil since the last look, that share is kept (0 none, 1 all: nothing touched).
--   spread: the scatter's angle brought from the hip's to the same gun's at its sights (0), or left (1).

--   suppression: scatter in degrees while suppressed, the same for every gun: setting x how suppressed x SUPPRESSED (the owner, 2026-12-27: "only very
--           minor mechnically"). Run on the server and on the VR player's own client (whose rounds the game's hits are).

local SUPPRESSED = 1.0 -- degrees at full suppression and setting 1

local G = { touched = 0, failed = 0, why = nil, last = {}, test = {}, live = {}, mine = {}, events = 0, tick = 1 / 30, peak = 0, peakLevel = 0, under = 0, mark = nil } -- last[player id .. the sway's name] = { gun, pitch, yaw }

local STANCE = { [CharacterPoseType.CharacterPoseType_Stand] = 'stand', [CharacterPoseType.CharacterPoseType_Crouch] = 'crouch',
	[CharacterPoseType.CharacterPoseType_Prone] = 'prone' }

-- What's left of 'now' when it grew away from zero since 'before' (what was left then): the growth's share. Back towards zero: as the game has it.
function G.Kept(before, now, share)
	if math.abs(now) <= math.abs(before) then
		return now
	end
	return before + (now - before) * share
end

-- The soldier's suppression as the game's data has it: nothing until enough fire has gathered to pass the high mark, then suppressed till it's faded to the
-- low one. mark (bench only, bfvr.sync swaytest x x both <mark>): that high mark instead, a tenth of it the low one; nil: the game's own back.
local marks = nil -- { high, low } as loaded
function G.Mark(player, mark)
	local function find(list, depth)
		for _, part in ipairs(list) do
			if part ~= nil and part:Is('SoldierSuppressionComponentData') then
				return SoldierSuppressionComponentData(part)
			end
			if part ~= nil and depth < 4 and part:Is('ComponentData') then
				local found = find(ComponentData(part).components, depth + 1)
				if found ~= nil then
					return found
				end
			end
		end
	end
	local ok, said = pcall(function()
		local data = find(SoldierEntityData(player.soldier.data).components, 0)
		if data == nil then
			return 'no suppression data on the soldier'
		end
		local r = data.reactionToSuppression
		if mark ~= G.mark then
			marks = marks or { r.suppressionHighThreshold, r.suppressionLowThreshold }
			data:MakeWritable()
			r.suppressionHighThreshold = mark or marks[1]
			r.suppressionLowThreshold = mark and mark / 10 or marks[2]
			data.reactionToSuppression = r
			r = data.reactionToSuppression -- (said as the game's data has it now, not as meant: whether the lowered mark of 2026-12-27 was ever in there isn't known)
			G.mark = mark
		end
		return string.format('suppressed past %.3f, till %.3f (shown %.3f), fades %.3f, reach %.2f m, waits %.2f x%.2f', r.suppressionHighThreshold, r.suppressionLowThreshold,
			r.suppressionUIThreshold, data.suppressionDecay, data.suppressionSphereRadius, data.fallOffDelay, data.fallOffMultiplier)
	end)
	return ok and said or 'marks not read: ' .. tostring(said)
end

-- One of a gun's live sways: the server has one (weaponFiring), a client two (predictedWeaponFiring, correctedWeaponFiring; its weaponFiring is nil).
local function turn(player, weapon, which, sway, kick, spread, suppression)
	local soldier, key = player.soldier, player.id .. which
	local l = G.last[key]
	if l == nil or l.gun ~= weapon.name then
		l = { gun = weapon.name, pitch = 0, yaw = 0 }
		G.last[key] = l
	end
	if kick < 1 then
		local r = sway.currentRecoilDeviation
		local pitch, yaw = G.Kept(l.pitch, r.pitch, kick), G.Kept(l.yaw, r.yaw, kick)
		if pitch ~= r.pitch or yaw ~= r.yaw then
			r.pitch, r.yaw = pitch, yaw
			sway.currentRecoilDeviation = r
			G.touched = G.touched + 1
		end
		l.pitch, l.yaw = pitch, yaw
	end
	-- How suppressed: the game's live factor (0 not at all) against what full suppression adds to this gun's (a pistol's is 0: left alone).
	local full = sway.data ~= nil and GunSwayData(sway.data).suppressionModifierUnzoomed.dispersionMod.minAngleModifier or 0
	local level = G.test.level or (full > 0 and math.max(0, math.min(1, sway.suppressionMinDispersionAngleFactor / full)) or 0)
	G.peak, G.peakLevel = math.max(G.peak, sway.suppressionMinDispersionAngleFactor), math.max(G.peakLevel, level)
	local extra = G.test.disp or suppression * level * SUPPRESSED
	if sway.data ~= nil and not sway.isJumping then
		local z = GunSwayData(sway.data)[STANCE[soldier.pose] or 'stand']
		local moves = sway.isMoving and 'moving' or 'baseValue'
		local hip, sights = z.noZoom[moves].minAngle, z.zoom[moves].minAngle
		local top = sights + math.max(0, hip - sights) * spread + extra
		-- (The game's next update takes a tick's worth of the gun's recovery off the angle before a round draws from it: a Mk11 suppressed at 0.2 flew as
		-- if not suppressed at all, its 0.2 degrees gone within the tick (the bench, 2026-12-27). That much is put on top.)
		local fades = extra > 0 and math.max(0, z.zoom[moves].decreasePerSecond, z.noZoom[moves].decreasePerSecond) * G.tick or 0
		if spread < 1 and sway.dispersionAngle > top + fades then
			sway.dispersionAngle = top + fades
		elseif extra > 0 and sway.dispersionAngle < sights + extra + fades then -- (on top of the gun's own at its sights: 0.2 of it was lost in the M16A4's 0.2)
			sway.dispersionAngle = sights + extra + fades
		end
		local d = sway.currentDispersionDeviation
		local size, most = math.sqrt(d.pitch * d.pitch + d.yaw * d.yaw), math.rad(top)
		if spread < 1 and size > most then
			d.pitch, d.yaw = d.pitch * most / size, d.yaw * most / size
			sway.currentDispersionDeviation = d
		end
	end
	local d = sway.currentDispersionDeviation
	G.live[which] = string.format('%s: %s level %.2f extra %.2f angle %.3f min %.3f suppressed x%.3f deviation %.4f/%.4f', which, weapon.name, level, extra, sway.dispersionAngle, sway.minDispersionAngle,
		sway.suppressionMinDispersionAngleFactor, d.pitch, d.yaw)
end

local PLACES = { 'weaponFiring', 'predictedWeaponFiring', 'correctedWeaponFiring' }
local function one(player, kick, spread, suppression)
	local component = player.soldier.weaponsComponent
	local weapon = component ~= nil and component.currentWeapon or nil
	if weapon == nil then
		return
	end
	for _, which in ipairs(PLACES) do
		local firing = weapon[which]
		local sway = firing ~= nil and firing.gunSway or nil
		if sway ~= nil then
			turn(player, weapon, which, sway, kick, spread, suppression)
		else
			G.last[player.id .. which] = nil
		end
	end
	return weapon.instanceId
end

-- again: from the game's own update (below): it doesn't keep a player who stopped being a VR one on the list.
function G.StepOne(player, kick, spread, suppression, again)
	local ok, why = pcall(one, player, kick, spread, suppression)
	if not ok then
		G.failed, G.why = G.failed + 1, tostring(why)
	elseif why ~= nil and not again then
		G.mine[why] = { name = player.name, kick = kick, spread = spread, suppression = suppression, at = SharedUtils:GetTimeMS() }
	end
end

-- isVr(player): the caller's own test. Seated players' guns are the vehicle's: left alone.
function G.Step(kick, spread, suppression, isVr)
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if player.onlineId ~= 0 and player.soldier ~= nil and player.attachedControllable == nil and isVr(player) then
			G.StepOne(player, kick, spread, suppression)
		end
	end
end

-- Again right after the game's own update of that gun's sway: a round leaving in the same update takes the game's fresh number otherwise.
Events:Subscribe('GunSway:Update', function(sway, weapon, firing, deltaTime)
	local m = weapon ~= nil and G.mine[weapon.instanceId] or nil
	local player = m ~= nil and PlayerManager:GetPlayerByName(m.name) or nil
	if player == nil and m ~= nil or m ~= nil and SharedUtils:GetTimeMS() - m.at > 1000 then
		G.mine[weapon.instanceId] = nil
		return
	end
	if player ~= nil and player.soldier ~= nil and player.attachedControllable == nil then
		G.events = G.events + 1
		G.tick = math.max(0, math.min(0.1, deltaTime))
		G.StepOne(player, m.kick, m.spread, m.suppression, true)
		if sway.suppressionMinDispersionAngleFactor > 0 then
			G.under = G.under + deltaTime
		end
	end
end)

function G.Report()
	local live = {}
	for _, which in ipairs(PLACES) do
		live[#live + 1] = G.live[which]
	end
	return string.format('sway: recoil taken out %d times (%d failed%s), %d updates, most suppressed x%.3f level %.2f, for %.1f s; ', G.touched, G.failed, G.why and (': ' .. G.why) or '', G.events, G.peak, G.peakLevel, G.under) .. table.concat(live, '; ')
end

return G
