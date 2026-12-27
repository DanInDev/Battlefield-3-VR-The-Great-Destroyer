-- The server's part of #167. The server runs its own copy of every round a player fires, with its own recoil and hip spread (bench, 2026-12-27: with the
-- client's recoil at 0 the server's rounds still climbed 0.25 degrees a shot). The guns' data is shared with the bots here, so it's left alone: this works
-- on the live GunSway of a VR player's own gun, after each of the server's updates.
--   kick:   of what the game added to the recoil since the last look, that share is kept (0 none, 1 all: nothing touched).
--   spread: the scatter's angle brought from the hip's to the same gun's at its sights (0), or left (1).

local G = { touched = 0, failed = 0, why = nil, last = {} } -- last[player id] = { gun, pitch, yaw, dp, dy }

local STANCE = { [CharacterPoseType.CharacterPoseType_Stand] = 'stand', [CharacterPoseType.CharacterPoseType_Crouch] = 'crouch',
	[CharacterPoseType.CharacterPoseType_Prone] = 'prone' }

-- What's left of 'now' when it grew away from zero since 'before' (what was left then): the growth's share. Back towards zero: as the game has it.
function G.Kept(before, now, share)
	if math.abs(now) <= math.abs(before) then
		return now
	end
	return before + (now - before) * share
end

local function one(player, kick, spread)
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
	if spread < 1 and sway.data ~= nil then
		local z = GunSwayData(sway.data)[STANCE[soldier.pose] or 'stand']
		local moves = sway.isMoving and 'moving' or 'baseValue'
		local hip, sights = z.noZoom[moves].minAngle, z.zoom[moves].minAngle
		local top = sights + (hip - sights) * spread
		if sway.dispersionAngle > top and not sway.isJumping and hip > sights then
			sway.dispersionAngle = top
		end
		local d = sway.currentDispersionDeviation
		local size = math.sqrt(d.pitch * d.pitch + d.yaw * d.yaw)
		local most = math.rad(top)
		if size > most and not sway.isJumping then
			d.pitch, d.yaw = d.pitch * most / size, d.yaw * most / size
			sway.currentDispersionDeviation = d
		end
	end
end

-- isVr(player): the caller's own test. Seated players' guns are the vehicle's: left alone.
function G.Step(kick, spread, isVr)
	if kick >= 1 and spread >= 1 then
		return
	end
	for _, player in pairs(PlayerManager:GetPlayers()) do
		if player.onlineId ~= 0 and player.soldier ~= nil and player.attachedControllable == nil and isVr(player) then
			local ok, why = pcall(one, player, kick, spread)
			if not ok then
				G.failed, G.why = G.failed + 1, tostring(why)
			end
		end
	end
end

function G.Report()
	return string.format('server: recoil taken out %d times (%d failed%s)', G.touched, G.failed, G.why and (': ' .. G.why) or '')
end

return G
