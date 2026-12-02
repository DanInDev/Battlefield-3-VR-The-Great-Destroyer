-- Research for issue #62 (the server half of #54): can our server throw an M67 from a given place at a given velocity?
-- RCON (login needed), our unlisted, passworded server only (docs/SAFETY.md):
--   bfvr.grenade find                          the M67's data from its unlock: the firing's shot (InitialPosition, InitialDirection,
--                                              InitialSpeed), its projectile blueprint and data (speed, fuse, gravity)
--   bfvr.grenade throw <x y z> <vx vy vz> [blueprint|bpnet|bpt|bpobj|data|datanet|datat]
--                                              one made there (from the shot's ProjectileBlueprint, or its GrenadeEntityData alone),
--                                              nothing else (each of the seven answered nil, 2026-12-03)
--   bfvr.grenade init | push                   then Init(Realm_Server) and its position kept every 0.1 s; the velocity set
--   bfvr.grenade track                         what was said and kept (VU's server keeps no log of print: RCON is the record)
-- Research code: nothing calls it but RCON. Remove or keep as a tool once #54 decides (docs/research/server-grenade.md).
-- Reload it by restarting the server: the one crash came right after modList.ReloadExtensions.

local lab = { shot = nil, projectile = nil, data = nil, path = nil, live = {}, lines = {}, clock = 0, next = 0, made = 0 }

local M67 = { 'Weapons/M67/U_M67', 'Weapons/Gadgets/M67/U_M67', 'Weapons/M67/U_M67_Grenade' }

local function v3(v)
	return string.format('(%.3f %.3f %.3f)', v.x, v.y, v.z)
end

local function note(line)
	table.insert(lab.lines, line)
	if #lab.lines > 400 then
		table.remove(lab.lines, 1)
	end
	print('[grenadelab] ' .. line)
end

-- The unlock -> blueprint -> weapon data -> firing -> its primary fire -> the shot.
local function find()
	local out = {}
	for _, path in ipairs(M67) do
		local c = ResourceManager:SearchForDataContainer(path)
		table.insert(out, path .. ': ' .. (c and c.typeInfo.name or 'not loaded'))
		if c ~= nil and lab.shot == nil then
			local ok, err = pcall(function()
				local unlock = SoldierWeaponUnlockAsset(c)
				local bp = SoldierWeaponBlueprint(unlock.weapon)
				local weapon = SoldierWeaponData(bp.object)
				local firing = WeaponFiringData(weapon.weaponFiring)
				local fire = FiringFunctionData(firing.primaryFire)
				local shot = fire.shot
				lab.shot, lab.path = shot, path
				table.insert(out, string.format('shot: initialPosition %s, initialDirection %s, initialSpeed %s, spawnDelay %s, inheritWeaponSpeedAmount %s',
					v3(shot.initialPosition), v3(shot.initialDirection), v3(shot.initialSpeed), tostring(shot.spawnDelay), tostring(shot.inheritWeaponSpeedAmount)))
				if shot.projectile ~= nil then
					lab.projectile = ProjectileBlueprint(shot.projectile)
					table.insert(out, 'projectile blueprint: ' .. tostring(lab.projectile.name) .. ' (' .. lab.projectile.typeInfo.name .. ')')
				end
				if shot.projectileData ~= nil then
					local d = shot.projectileData
					table.insert(out, 'projectile data: ' .. d.typeInfo.name)
					if d:Is('GrenadeEntityData') then
						lab.data = GrenadeEntityData(d)
						table.insert(out, string.format('  initialSpeed %.2f, timeToLive %.2f, detonateOnTimeout %s, gravity %.2f, collisionSpeedMultiplier %.2f',
							lab.data.initialSpeed, lab.data.timeToLive, tostring(lab.data.detonateOnTimeout), lab.data.gravity, lab.data.collisionSpeedMultiplier))
					end
				end
			end)
			if not ok then
				table.insert(out, 'walk failed: ' .. tostring(err))
			end
		end
	end
	return out
end

-- Each documented way of giving a made entity a velocity, tried and said.
local function push(entity, velocity)
	local tried = {}
	local ok, err = pcall(function()
		local p = PhysicsEntity(entity)
		p.velocity = velocity
		table.insert(tried, 'PhysicsEntity.velocity set, reads ' .. v3(p.velocity))
	end)
	if not ok then
		table.insert(tried, 'PhysicsEntity.velocity: ' .. tostring(err))
	end
	return table.concat(tried, '; ')
end

local function throw(args, how)
	if lab.shot == nil then
		find()
	end
	local n = {}
	for i = 1, 6 do
		n[i] = tonumber(args[i + 1])
		if n[i] == nil then
			return { 'usage: bfvr.grenade throw <x y z> <vx vy vz> [blueprint|data]' }
		end
	end
	local at, velocity = Vec3(n[1], n[2], n[3]), Vec3(n[4], n[5], n[6])
	local speed = velocity.magnitude
	local f = speed > 0 and Vec3(n[4] / speed, n[5] / speed, n[6] / speed) or Vec3(0, 0, 1)
	-- (left = up x forward, up from forward x left)
	local up0 = Vec3(0, 1, 0)
	local left = up0:Cross(f)
	if left.magnitude < 1e-4 then
		left = Vec3(1, 0, 0)
	end
	left = left:Normalize()
	local up = f:Cross(left)
	local transform = LinearTransform(left, up, f, at)
	local params = EntityCreationParams()
	params.transform = transform
	params.networked = how == 'bpnet' or how == 'datanet'
	local out = {}
	local made = {}
	if lab.projectile == nil or lab.data == nil then
		return { 'no M67 data loaded (bfvr.grenade find)' }
	end
	-- how: blueprint / bpnet (params, networked) / bpt (a bare transform); data / datanet / datat (the GrenadeEntityData alone).
	if how == nil or how == 'blueprint' or how == 'bpnet' or how == 'bpt' then
		local bus
		if how == 'bpt' then
			bus = EntityManager:CreateEntitiesFromBlueprint(lab.projectile, transform)
		else
			bus = EntityManager:CreateEntitiesFromBlueprint(lab.projectile, params)
		end
		if bus == nil then
			table.insert(out, 'CreateEntitiesFromBlueprint (' .. (how or 'blueprint') .. '): nil')
		else
			for _, e in pairs(bus.entities) do
				table.insert(made, e)
			end
			table.insert(out, string.format('CreateEntitiesFromBlueprint (%s): %d entities', how or 'blueprint', #made))
		end
	else
		local e
		if how == 'bpobj' then
			local object = lab.projectile.object
			table.insert(out, "the blueprint's object: " .. (object and object.typeInfo.name or 'nil') ..
				(object ~= nil and object.instanceGuid == lab.data.instanceGuid and " (the shot's data)" or ' (another instance)'))
			e = object ~= nil and EntityManager:CreateEntity(object, params) or nil
		elseif how == 'datat' then
			e = EntityManager:CreateEntity(lab.data, transform)
		else
			e = EntityManager:CreateEntity(lab.data, params)
		end
		table.insert(out, 'CreateEntity(GrenadeEntityData, ' .. how .. '): ' .. (e and e.typeInfo.name or 'nil'))
		if e ~= nil then
			table.insert(made, e)
		end
	end
	-- Made only: Init and the velocity are their own commands (the first try did all three in one and the server crashed, 2026-12-03 00:04:
	-- the step that did it unknown).
	lab.pending = { made = made, at = at, velocity = velocity }
	for _, e in ipairs(made) do
		table.insert(out, e.typeInfo.name .. (e:Is('SpatialEntity') and ' (spatial)' or ''))
	end
	note(string.format('made from %s at %s (%.2f m/s): %s', v3(at), v3(velocity), speed, table.concat(out, ' | ')))
	return out
end

local function init()
	local p = lab.pending
	if p == nil then
		return { 'nothing made' }
	end
	local out = {}
	for _, e in ipairs(p.made) do
		local ok, err = pcall(function()
			e:Init(Realm.Realm_Server, true)
		end)
		table.insert(out, e.typeInfo.name .. (ok and ': Init(Realm_Server) done' or (': Init failed: ' .. tostring(err))))
		if ok and e:Is('SpatialEntity') then
			lab.made = lab.made + 1
			table.insert(lab.live, { e = e, id = lab.made, t = 0, from = p.at })
		end
	end
	note('init: ' .. table.concat(out, ' | '))
	return out
end

local function pushAll()
	local p = lab.pending
	if p == nil then
		return { 'nothing made' }
	end
	local out = {}
	for _, e in ipairs(p.made) do
		if e:Is('SpatialEntity') then
			table.insert(out, e.typeInfo.name .. ': ' .. push(e, p.velocity))
		end
	end
	note('push: ' .. table.concat(out, ' | '))
	return out
end

Events:Subscribe('Engine:Update', function(deltaTime)
	if #lab.live == 0 then
		return
	end
	lab.clock = lab.clock + deltaTime
	for i = #lab.live, 1, -1 do
		local g = lab.live[i]
		g.t = g.t + deltaTime
		if g.t >= (g.nextAt or 0) then
			g.nextAt = (g.nextAt or 0) + 0.1
			local ok, p = pcall(function()
				return SpatialEntity(g.e).transform.trans
			end)
			if ok and p ~= nil then
				note(string.format('g%d t=%.2f pos %s', g.id, g.t, v3(p)))
			else
				note(string.format('g%d t=%.2f gone (%s)', g.id, g.t, tostring(p)))
				table.remove(lab.live, i)
			end
		end
		if g.t > 8 then
			note(string.format('g%d t=%.2f still there after 8 s: no longer followed', g.id, g.t))
			table.remove(lab.live, i)
		end
	end
end)

Events:Subscribe('Level:Destroy', function()
	lab.live, lab.shot, lab.projectile, lab.data = {}, nil, nil, nil
end)

RCON:RegisterCommand('bfvr.grenade', RemoteCommandFlag.RequiresLogin, function(command, args, loggedIn)
	local what = args and args[1] or 'find'
	local ok, out = pcall(function()
		if what == 'find' then
			return find()
		elseif what == 'throw' then
			return throw(args, args[8])
		elseif what == 'init' then
			return init()
		elseif what == 'push' then
			return pushAll()
		elseif what == 'track' then
			return lab.lines
		end
		return { 'bfvr.grenade find | throw <x y z> <vx vy vz> [blueprint|data] | track' }
	end)
	local answer = { 'OK' }
	if not ok then
		table.insert(answer, 'error: ' .. tostring(out))
	else
		for _, line in ipairs(out) do
			table.insert(answer, line)
		end
	end
	return answer
end)
