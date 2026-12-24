-- Each magazine keeps its own rounds (#72): a half-used one put back in the pouch comes out half. The pouch counts rounds (p.rounds: every
-- part of the mod adds to it and takes from it); this keeps how those rounds are shared over the magazines (p.mags), and is only asked when
-- a magazine goes in or out. Pure: no game calls (tools/magazineroundstest.cpp runs it in VU's own Lua).

local M = {}

local function sum(mags)
	local n = 0
	for _, rounds in ipairs(mags) do
		n = n + rounds
	end
	return n
end

-- The magazines made to hold `rounds` in all, `size` at most each: what came since (an ammo box, a kit, single shells) tops up the fullest
-- part-used ones, then makes new ones; what went is taken from the emptiest. The fullest first; no empty ones kept.
function M.Fit(mags, rounds, size)
	local list = {}
	for _, n in ipairs(mags or {}) do
		if n > 0 then
			table.insert(list, math.min(n, size))
		end
	end
	table.sort(list, function(a, b) return a > b end)
	local more = rounds - sum(list)
	for i = 1, #list do
		if more <= 0 then
			break
		end
		local add = math.min(size - list[i], more)
		list[i] = list[i] + add
		more = more - add
	end
	while more > 0 do
		local new = math.min(size, more)
		table.insert(list, new)
		more = more - new
	end
	while more < 0 and #list > 0 do
		local take = math.min(list[#list], -more)
		list[#list] = list[#list] - take
		more = more + take
		if list[#list] == 0 then
			table.remove(list)
		end
	end
	table.sort(list, function(a, b) return a > b end)
	return list
end

-- A magazine with `rounds` in it put back.
function M.Back(mags, rounds)
	if rounds > 0 then
		table.insert(mags, rounds)
		table.sort(mags, function(a, b) return a > b end)
	end
end

-- The fullest one taken out: its rounds, 0 with none left.
function M.Take(mags)
	return table.remove(mags, 1) or 0
end

function M.Text(mags)
	return table.concat(mags or {}, '+')
end

return M
