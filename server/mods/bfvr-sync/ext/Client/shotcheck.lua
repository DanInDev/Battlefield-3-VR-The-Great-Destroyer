-- A bench check (#167): where this client's own rounds go. The game's hits are the client's, and the server's copy of a round shows no hip scatter, so the
-- server's 'bfvr.sync shots' alone can't say a gun shoots where it points. Asked by the server ('shots on'); each round's hole told back to it, in
-- degrees right and up of the world from the soldier's chest. Nothing is hooked till asked.

local C = { on = false, hooked = false }

-- (A client isn't told whose a round is: its own are those whose line back from the hole passes within a metre of its soldier's chest.)
local function line(entity, hit)
	local me = PlayerManager:GetLocalPlayer()
	if me == nil or me.soldier == nil then
		return nil
	end
	local v, at = SpatialEntity(entity).transform.forward, me.soldier.worldTransform.trans
	local x, y, z = hit.position.x - at.x, hit.position.y - at.y - 1.4, hit.position.z - at.z
	local along = x * v.x + y * v.y + z * v.z
	local dx, dy, dz = x - v.x * along, y - v.y * along, z - v.z * along
	if along < 0.5 or dx * dx + dy * dy + dz * dz > 1.0 then
		return nil
	end
	-- (Where the hole is, not the round's own transform: that one keeps the barrel's line and never shows the scatter. The bench, 2026-12-27: 3 degrees
	-- forced, the holes 2-3 degrees apart, every transform the same.)
	return string.format('%.2f/%.2f', -math.deg(math.atan(x, z)), math.deg(math.atan(y, math.sqrt(x * x + z * z))))
end

NetEvents:Subscribe('bfvr:sync:shots', function(on)
	C.on = on == true
	if not C.on or C.hooked then
		return
	end
	C.hooked = true
	Hooks:Install('BulletEntity:Collision', 100, function(hook, entity, hit, giver)
		if C.on then
			local ok, text = pcall(line, entity, hit)
			if not ok or text ~= nil then
				NetEvents:Send('bfvr:sync:shot', ok and text or ('? ' .. tostring(text)))
			end
		end
	end)
end)

return C
