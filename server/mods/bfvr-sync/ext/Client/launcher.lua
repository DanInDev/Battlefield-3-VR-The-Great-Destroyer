-- The grenade launcher under this player's rifle, worked by hand (#78, src/underbarrel.h): the weapon in slot 2 by the rifle's own name. Its rounds are told to the VR mod
-- on 127.0.0.1 whenever they change (GET /ammo/launcher/<loaded>/<spare>/<holds>, or /ammo/launcher/none), the rifle in the hands or not: /ammo/state is the weapon in the
-- hands only. The VR mod presses the player's own keys to put it in the hands and back: neither player.input:SetLevel (Client:UpdateInput) nor the input concepts
-- (Hooks 'Input:PreUpdate') select a weapon on a client (the bench, 2026-12-25, 50 presses of seven of them).
local L = { said = nil, told = 0, trail = {}, slot = -1 }

local RIFLE, LAUNCHER = 0, 2 -- the slots, as currentWeaponSlot counts them

-- The launcher and the soldier's weapons, or nil.
function L.Of(player)
	local soldier = player ~= nil and player.soldier or nil
	if soldier == nil or not soldier.isAlive or soldier.weaponsComponent == nil then
		return nil
	end
	local component = soldier.weaponsComponent
	local rifle, launcher = component.weapons[RIFLE + 1], component.weapons[LAUNCHER + 1]
	if rifle == nil or launcher == nil or rifle.name == nil or launcher.name ~= rifle.name then
		return nil
	end
	return launcher, component
end

local function holds(weapon)
	local ok, n = pcall(function()
		return WeaponFiringData(weapon.weaponFiring.data).primaryFire.ammo.magazineCapacity
	end)
	return ok and tonumber(n) or 1
end

-- Each frame (Engine:Update): its rounds, on a change.
function L.Tell(url)
	local ok, launcher, component = pcall(L.Of, PlayerManager:GetLocalPlayer())
	if ok and component ~= nil and component.currentWeaponSlot ~= L.slot then
		L.slot = component.currentWeaponSlot
		table.insert(L.trail, tostring(L.slot))
		if #L.trail > 12 then
			table.remove(L.trail, 1)
		end
	end
	local text = 'none'
	if ok and launcher ~= nil then
		text = string.format('%d/%d/%d', launcher.primaryAmmo, launcher.secondaryAmmo, holds(launcher))
	end
	if text ~= L.said then
		L.said, L.told = text, L.told + 1
		Net:GetHTTPAsync((string.gsub(url, '/pose$', '/ammo/launcher/' .. text)), function(response) end)
	end
end

function L.Report()
	return string.format('launcher: %s (told %d); the slots in the hands, last ones: %s', tostring(L.said), L.told, table.concat(L.trail, ' '))
end

return L
