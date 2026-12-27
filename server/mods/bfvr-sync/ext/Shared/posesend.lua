-- How often a VR player's pose goes to the server (#21), engine-free (tools/othersposetest.cpp).
local P = {}

P.close = 12 -- m: another VR player this near sees the hands well (src/relayrules.h kClose)
P.apart = 14 -- m: ... till this far again, so that two players at the line don't switch back and forth

-- Poses a second: `base`, or with another VR player close by as many as the server steps (tick), at most `most`: more than its steps would only
-- arrive in pairs. nearest: the nearest other VR player (m) or nil. fast: whether it's the faster rate now.
function P.Rate(base, most, nearest, tick, fast)
	base, most = tonumber(base) or 30, tonumber(most) or 60 -- (typed over RCON: words)
	if nearest == nil or nearest > (fast and P.apart or P.close) then
		return base
	end
	return math.max(base, math.min(most, tonumber(tick) or base))
end

-- Whether this frame's pose is sent: `since` seconds after the last one, this frame having taken dt. The frame nearest the time due, not the first
-- one after it: at 72 frames a second the first after 1/30 s was the third, 24 poses a second; the nearest is the second, 36.
function P.Due(since, dt, rate)
	return since >= 1 / rate - 0.5 * math.min(dt, 1 / rate)
end

return P
