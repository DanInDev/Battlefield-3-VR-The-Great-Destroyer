-- The server's part of #167. The server runs its own copy of every round a player fires, with its own recoil and hip spread (bench, 2026-12-27: with the
-- client's recoil at 0 the server's rounds still climbed 0.25 degrees a shot). The guns' data is shared with the bots here, so it's left alone: this works
-- on the live GunSway of a VR player's own gun, after each of the server's updates.
--   kick:   of what the game added to the recoil since the last look, that share is kept (0 none, 1 all: nothing touched).
--   spread: the scatter's angle brought from the hip's to the same gun's at its sights (0), or left (1).

--   suppression: scatter in degrees while suppressed, the same for every gun: setting x how suppressed x SUPPRESSED (the owner, 2026-12-27: "only very
--           minor mechnically"). Run on the server and on the VR player's own client (whose rounds the game's hits are).

local SUPPRESSED = 1.0 -- degrees at full suppression and setting 1

local G = { touched = 0, failed = 0, why = nil, last = {}, test = {}, live = '' } -- last[player id] = { gun, pitch, yaw, dp, dy }

local STANCE = { [CharacterPoseType.CharacterPoseType_Stand] = 'stand', [CharacterPoseType.CharacterPoseType_Crouch] = 'crouch',
	[CharacterPoseType.CharacterPoseType_Prone] = 'prone' }

-- What's left of 'now' when it grew away from zero since 'before' (what was left then): the growth's share. Back towards zero: as the game has it.
function G.Kept(before, now, share)
	if math.abs(now) <= math.abs(before) then
		return now
	end
	return before + (now - before) * share
end

local function one(player, kick, spread, suppression)
	local soldier = player.soldier
	local weapon = soldier.weaponsComponent ~= nil and soldier.weaponsComponent.currentWeapon or nil
	local sway = weapon ~= nil and weapon.weaponFiring ~= nil and weapon.weaponFiring.gunSway or nil
	if sway == nil then
		G.last[player.id] = nil
		return
	end
	local l = G.last[player.id]
	if l == nil or l.gun ~= weapon.name then
		l = { gun = weapon.name, pitch = 0, yaw = 0 }
		G.last[player.id] = l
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
	local extra = G.test.disp or suppression * level * SUPPRESSED
	if sway.data ~= nil and not sway.isJumping then
		local z = GunSwayData(sway.data)[STANCE[soldier.pose] or 'stand']
		local moves = sway.isMoving and 'moving' or 'baseValue'
		local hip, sights = z.noZoom[moves].minAngle, z.zoom[moves].minAngle
		local top = math.max(sights + math.max(0, hip - sights) * spread, extra)
		if (spread < 1 and sway.dispersionAngle > top) or sway.dispersionAngle < extra then
			sway.dispersionAngle = top
		end
		local d = sway.currentDispersionDeviation
		local size, most = math.sqrt(d.pitch * d.pitch + d.yaw * d.yaw), math.rad(top)
		if spread < 1 and size > most then
			d.pitch, d.yaw = d.pitch * most / size, d.yaw * most / size
			sway.currentDispersionDeviation = d
		end
	end
	local d = sway.currentDispersionDeviation
	G.live = string.format('%s level %.2f extra %.2f angle %.3f min %.3f suppressed x%.3f deviation %.4f/%.4f', weapon.name, level, extra, sway.dispersionAngle, sway.minDispersionAngle,
		sway.suppressionMinDispersionAngleFactor, d.pitch, d.yaw)
end

function G.StepOne(player, kick, spread, suppression)
	local ok, why = pcall(one, player, kick, spread, suppression)
	if not ok then
		G.failed, G.why = G.failed + 1, tostring(why)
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

function G.Report()
	return string.format('server: recoil taken out %d times (%d failed%s)', G.touched, G.failed, G.why and (': ' .. G.why) or '') .. '; ' .. G.live
end

return G
