-- What the attachments on a gun do to its recoil (#78). The game keeps it with the gun's sway data (GunSwayData.modifiers, one for each attachment, read with
-- 'bfvr.sync gundata'): the M4A1's heavy barrel 1.15 times the recoil, its suppressor 0.9, its flash suppressor 0.8, its foregrip 0.75 of it sideways. The VR mod
-- draws the kick itself, so the game's own never reached it: it is told. Pure, for tools/magazineroundstest.cpp.
local G = {}

-- modifiers: { { name = 'U_M4A1_Foregrip', supported = false, light = false, mag = 1, side = 0.75 }, ... }; fitted: { ['U_M4A1_Foregrip'] = true, ... }.
-- Back: the recoil's size and its sideways part, each a factor, and the names counted. One only for a gun on its bipod is the bipod's own (src/bipod.h), and one only
-- with the light on isn't asked for.
function G.Factors(modifiers, fitted)
	local mag, side, names = 1, 1, {}
	for _, m in ipairs(modifiers) do
		if fitted[m.name] and not m.supported and not m.light and (m.mag ~= 1 or m.side ~= 1) then
			mag, side = mag * m.mag, side * m.side
			names[#names + 1] = m.name
		end
	end
	return math.max(0, math.min(3, mag)), math.max(0, math.min(3, side)), names
end

return G
