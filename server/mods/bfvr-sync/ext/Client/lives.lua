-- A revive or a new life (#72). The game hands a revived soldier new gun objects, so the VR mod took each for another gun fresh from the server and
-- its chamber for loaded: a gun gone down with a fresh magazine in and its handle not drawn came back ready to fire. Only the server knows which of
-- the two it was (it carries a revived soldier's rounds to the new guns, four times a second), so after each life lost this holds back the new
-- guns' numbers and counts till it says (bfvr:sync:life), or kWait seconds at most: a respawn's guns are then told as they are, a revive's under
-- the numbers of the guns that went down, once their carried rounds are here too.
local Lives = {}

local WAIT = 1.5

local wasAlive = false
local was = {}      -- the last living frame's guns: [slot] = { name, serial (as told) }
local same = {}     -- [a new gun's instance] = the number it's told under
local waiting = nil -- seconds waited since the soldier is back, nil: not waiting
local word = nil    -- the server's word on this life: { revived, loaded = { slot 1's, slot 2's } }
Lives.last = 'no life lost yet'

local function weaponsOf()
	local me = PlayerManager:GetLocalPlayer()
	if me == nil or me.soldier == nil or not me.soldier.isAlive or me.soldier.weaponsComponent == nil then
		return nil
	end
	return me.soldier.weaponsComponent.weapons
end

local function numberOf(weapon)
	return weapon ~= nil and (math.tointeger(weapon.instanceId) or 0) & 0xFFFFFFFF or 0
end

function Lives.Told(revived, first, second)
	word = { revived = revived == true, loaded = { first or 0, second or 0 } }
end

-- The number a gun is told under.
function Lives.Serial(weapon)
	local number = numberOf(weapon)
	return same[number] or number
end

-- A life just begun, nothing told of its guns yet.
function Lives.Waiting()
	return waiting ~= nil
end

function Lives.Update(deltaTime)
	local weapons = weaponsOf()
	if weapons == nil then
		if wasAlive then
			wasAlive, waiting, word = false, nil, nil
		end
		return
	end
	if not wasAlive then
		wasAlive = true
		waiting = next(was) ~= nil and 0 or nil
	end
	if waiting ~= nil then
		waiting = waiting + deltaTime
		local late = waiting >= WAIT
		if late then
			waiting = nil -- (first, so that nothing that goes wrong below can hold the counts back for good)
		end
		local done = late
		if word ~= nil and not word.revived then
			done, same = true, {} -- (its guns are their own)
		elseif word ~= nil then
			local here = true
			for slot = 1, 2 do
				local weapon = weapons[slot]
				if weapon ~= nil and was[slot] ~= nil and was[slot].name == weapon.name then
					same[numberOf(weapon)] = was[slot].serial
					here = here and weapon.primaryAmmo >= word.loaded[slot]
				elseif weapon == nil and was[slot] ~= nil then
					here = false -- (not here yet)
				end
			end
			done = done or here
		end
		if not done then
			return
		end
		Lives.last = string.format('%s, told after %.2f s', word == nil and 'the server said nothing' or word.revived and 'a revive' or 'a new life', waiting or WAIT)
		waiting = nil
	end
	for slot = 1, 2 do
		local weapon = weapons[slot]
		was[slot] = weapon ~= nil and { name = weapon.name, serial = Lives.Serial(weapon) } or nil
	end
end

return Lives
