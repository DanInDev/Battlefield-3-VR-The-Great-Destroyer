-- No switch to the primary when a gun runs dry (#106). A VR player's spare rounds live in the server's pouch (#94), so the game sees a gun
-- with its magazine empty as out of ammo, and a gun whose data says SwitchToPrimaryWhenOutOfAmmo is put away for the primary: the owner,
-- 2026-12-21 in the headset, "emptying out the pistol, it immediately switches to my primary". The field is the soldier weapon's data's
-- (SoldierWeaponData, beside HideWhenOutOfAmmo and AllowSwitchingToWeaponOutOfAmmo in the game's type names, vu_mem.exe 2026-12-21).
-- Turned off for every gun as its data loads (Partition:Loaded), and on the guns a soldier carries (Sweep), for a mod loaded mid-round.
-- Required by the client's and the server's scripts alike: the switch may be either side's decision, so both have it off.

local E = { changed = 0, seen = 0, failed = 0, last = '-', byLoad = 0, bySweep = 0 }

local function apply(instance, how)
	if instance == nil or not instance:Is('SoldierWeaponData') then
		return
	end
	local data = SoldierWeaponData(instance)
	E.seen = E.seen + 1
	local ok, err = pcall(function()
		if data.switchToPrimaryWhenOutOfAmmo then
			data:MakeWritable()
			data.switchToPrimaryWhenOutOfAmmo = false
			E.changed = E.changed + 1
			if how == 'load' then
				E.byLoad = E.byLoad + 1
			else
				E.bySweep = E.bySweep + 1
			end
			E.last = tostring(data.name)
		end
	end)
	if not ok then
		E.failed = E.failed + 1
		E.last = 'failed: ' .. tostring(err)
	end
end
E.apply = apply

Events:Subscribe('Partition:Loaded', function(partition)
	if partition == nil then
		return
	end
	for _, instance in pairs(partition.instances) do
		apply(instance, 'load')
	end
end)

-- A soldier's carried guns (a weapons component's weapons): their data, as Partition:Loaded would have had it. apply writes only a gun
-- whose switch is still on, so a sweep of guns already done costs a read each and keeps nothing.
function E.Sweep(weapons)
	if weapons == nil then
		return
	end
	for _, weapon in pairs(weapons) do
		if weapon ~= nil and weapon.data ~= nil then
			apply(weapon.data, 'sweep')
		end
	end
end

function E.Report()
	return string.format('emptyswitch: %d soldier weapons had the switch to the primary on empty, turned off (%d as their data loaded, %d carried); %d looked at; %d failed; last %s',
		E.changed, E.byLoad, E.bySweep, E.seen, E.failed, E.last)
end

return E
