-- The game's data kept from one round to the next without holding on to it (#139). A script's reference to a piece of it (a DataContainer) is
-- let go of by Lua's garbage collector, whenever that comes round, and letting go reads the piece itself: once the level it came with is gone,
-- that reads freed memory, and the server or the client crashes (veniceext.dll+72E1F4: the reference's own destructor, called by the collector).
-- So what is wanted later is kept by its two ids, and found again when it's asked for. As a level ends every reference is dropped and
-- collected, the ones other code only passed through too, while the data is still there.

local L = { ending = false, kept = setmetatable({}, { __mode = 'k' }), drops = 0, lost = 0 }

local Kept = {}
Kept.__index = Kept

-- One piece of data as Partition:Loaded gave it; cast: its type's (FiringFunctionData, ...).
function L.Keep(partition, instance, cast)
	local kept = setmetatable({ partition = partition.guid, instance = instance.instanceGuid, cast = cast, data = cast(instance) }, Kept)
	L.kept[kept] = true
	return kept
end

-- The data, looked up again after a level's end: nil while one is ending, or when the level loaded now hasn't got it.
function Kept:Get()
	if self.data == nil and not L.ending then
		local ok, found = pcall(function()
			local instance = ResourceManager:FindInstanceByGuid(self.partition, self.instance)
			return instance ~= nil and self.cast(instance) or nil
		end)
		self.data = ok and found or nil
		if self.data == nil then
			L.lost = L.lost + 1
		end
	end
	return self.data
end

function L.Drop()
	L.ending = true
	L.drops = L.drops + 1
	for kept in pairs(L.kept) do
		kept.data = nil
	end
	-- (Twice: what a first pass's destructors let go of goes in the second.)
	collectgarbage('collect')
	collectgarbage('collect')
end

-- The next level: lookups again. Subscribed as this file is first required, so before the handlers of whoever required it (a round of the same map may
-- come with no Level:LoadResources: bfvr-sync's own Level:Loaded handlers already look things up).
Events:Subscribe('Level:LoadResources', function() L.ending = false end)
Events:Subscribe('Level:Loaded', function() L.ending = false end)

-- Called last by each side's __init__.lua, so every other handler of Level:Destroy has let go of its own first.
function L.Listen()
	Events:Subscribe('Level:Destroy', L.Drop)
end

function L.Report()
	return string.format('level data: let go of at %d level ends; %d lookups found nothing', L.drops, L.lost)
end

return L
