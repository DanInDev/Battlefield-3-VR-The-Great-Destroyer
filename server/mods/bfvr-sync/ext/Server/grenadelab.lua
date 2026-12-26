-- Research for issue #62 (the server half of #54): can our server throw an M67 from a given place at a given velocity?
-- RCON (login needed), our unlisted, passworded server only (docs/SAFETY.md):
--   bfvr.grenade find [unlock]                 the M67's data from its unlock (or another's: a thrown gadget's, the medic bag's): the firing's shot (InitialPosition, InitialDirection,
--                                              InitialSpeed), its projectile blueprint and data (speed, fuse, gravity)
--   bfvr.grenade throw <x y z> <vx vy vz> [blueprint|bpnet|bpt|bpobj|data|datanet|datat]
--                                              one made there (from the shot's ProjectileBlueprint, or its GrenadeEntityData alone),
--                                              nothing else (each of the seven answered nil, 2026-12-03)
--   bfvr.grenade init | push                   then Init(Realm_Server) and its position kept every 0.1 s; push (the velocity set) is refused: it crashed the server twice
--   bfvr.grenade boom [x y z] [detonate]       the control: the M67's own explosion entity made the same way
--   bfvr.grenade spots                         every entity on the level walked, those named "Spawn" counted (where a soldier can stand)
--   bfvr.grenade bot <x y z> [yaw]             a player of the lab's own (VR_GrenadeLab, made as VR_Stand is) with the M67 in slot 6
--   bfvr.grenade fire [pitch]                  it throws, as fun-bots' bots do (EIASelectWeapon6, then EIAFire held 0.3 s); what the engine
--                                              makes is seen by an EntityFactory:Create hook and followed every 0.1 s
--   bfvr.grenade speed [up forward]            the shot's launch speed written (MakeWritable; every M67's): alone, 3 18 put back
--   bfvr.grenade later <command ...>           the command on the next Engine:Update instead of in the RCON callback (its answer on track)
--   bfvr.grenade watch [seconds]              any player's throw seen (the hook on for that long, 6 s by default): the bench's own G (#54)
--   bfvr.grenade near [m]                       the vehicles by each human player, the placed gadgets among them (#97)
--   bfvr.grenade put <name> <x y z>            a player's soldier stood there (a bench test's own spot)
--   bfvr.grenade track                         what was said and kept (VU's server keeps no log of print: RCON is the record)
-- Research code: nothing calls it but RCON (its EntityFactory hook is installed only while a throw of its own is watched). Remove or keep as a tool once #54 decides (docs/research/server-grenade.md).
-- DON'T run push: it crashed the server both times it ran (PhysicsEntity(entity).velocity on a ServerGrenadeEntity, 2026-12-03).
-- Run the server windowed (not -Headless) and wait for serverInfo's AcceptingPlayers: headless, nothing here made or found an entity;
-- windowed with no player, all seven throw modes made a ServerGrenadeEntity (docs/research/server-grenade.md).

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
local function find(other)
	local out = {}
	lab.shot = nil  -- (read again each time: a first find before anyone had spawned left it unread, 2026-12-15)
	for _, path in ipairs(other and { other } or M67) do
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
				lab.shot, lab.path, lab.firing = shot, path, firing
				local hok, herr = pcall(function()
					local h = fire.fireLogic.holdAndRelease
					table.insert(out, string.format('holdAndRelease: maxHoldTime %s, minPowerModifier %s, maxPowerModifier %s, powerIncreasePerSecond %s, delay %s',
						tostring(h.maxHoldTime), tostring(h.minPowerModifier), tostring(h.maxPowerModifier), tostring(h.powerIncreasePerSecond), tostring(h.delay)))
				end)
				if not hok then
					table.insert(out, 'holdAndRelease not read: ' .. tostring(herr))
				end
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

-- What the game asks of a placed gadget's spot (#97): the deploy weapon's own numbers and its projectile's ground and combat-area rules.
local function rules(path)
	local out = {}
	local c = ResourceManager:SearchForDataContainer(path or 'Weapons/Gadgets/RadioBeacon/U_RadioBeacon')
	if c == nil then
		return { 'not loaded' }
	end
	local ok, err = pcall(function()
		local weapon = SoldierWeaponData(SoldierWeaponBlueprint(SoldierWeaponUnlockAsset(c).weapon).object)
		local firing = WeaponFiringData(weapon.weaponFiring)
		local data = weapon.customWeaponType
		table.insert(out, 'weapon ' .. (data and data.typeInfo.name or 'nil'))
		if data ~= nil and data:Is('VehicleDeployWeaponData') then
			local d = VehicleDeployWeaponData(data)
			for _, k in ipairs({ 'deployAreaRadius', 'deployAreaGroundRayLength', 'deployAreaGroundFlatness', 'checkClearSky', 'usePreview' }) do
				local rok, v = pcall(function() return d[k] end)
				table.insert(out, k .. ' ' .. tostring(v) .. (rok and '' or ' (not read)'))
			end
		end
		local shot = FiringFunctionData(firing.primaryFire).shot
		if shot.projectileData ~= nil and shot.projectileData:Is('VehicleProjectileEntityData') then
			local p = VehicleProjectileEntityData(shot.projectileData)
			for _, k in ipairs({ 'deployInsideNeutralCombatAreaOnly', 'checkGroundWhenSpawned', 'alignWithGround', 'alignWithGroundRayLength' }) do
				local rok, v = pcall(function() return p[k] end)
				table.insert(out, k .. ' ' .. tostring(v) .. (rok and '' or ' (not read)'))
			end
		end
	end)
	if not ok then
		table.insert(out, 'walk failed: ' .. tostring(err))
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
			return { 'usage: bfvr.grenade throw <x y z> <vx vy vz> [blueprint|bpnet|bpt|bpobj|data|datanet|datat]' }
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
	-- how: blueprint / bpnet (params, networked) / bpt (a bare transform); data / datanet / datat (the GrenadeEntityData alone); bpobj (the
	-- blueprint's own object).
	local modes = { blueprint = true, bpnet = true, bpt = true, bpobj = true, data = true, datanet = true, datat = true }
	if how ~= nil and not modes[how] then
		return { 'no such way: ' .. how }
	end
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
	-- Made only: Init and the velocity are their own commands (the first try did all three in one; the server crashed on it right after a hot
	-- reload, 2026-12-03 00:04, the cause not known).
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

-- ---- Attempt 2 (the verifier of 29bfdb8): a control creation, and a real throw with no client ----

-- The control: the M67's own explosion made the same way (CreateEntity from the RCON callback). If this answers nil too, nothing can be
-- made from here; if not, the nils above are the projectile's own.
local function boom(args)
	if lab.data == nil then
		find()
	end
	if lab.data == nil then
		return { 'no M67 data loaded' }
	end
	local out = {}
	local explosion = lab.data.explosion
	table.insert(out, "the M67 data's explosion: " .. (explosion and explosion.typeInfo.name or 'nil'))
	if explosion == nil then
		return out
	end
	local at = Vec3(tonumber(args[2]) or 0, tonumber(args[3]) or 300, tonumber(args[4]) or 0)
	local transform = LinearTransform(Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1), at)
	local e = EntityManager:CreateEntity(explosion, transform)
	table.insert(out, 'CreateEntity(' .. explosion.typeInfo.name .. ', transform): ' .. (e and e.typeInfo.name or 'nil'))
	if e ~= nil then
		local ok, err = pcall(function()
			e:Init(Realm.Realm_ClientAndServer, true)
		end)
		table.insert(out, ok and 'Init(Realm_ClientAndServer) done' or ('Init failed: ' .. tostring(err)))
		if args[5] == 'detonate' then
			ok, err = pcall(function()
				ExplosionEntity(e):Detonate(transform, Vec3(0, 1, 0), 1.0, nil)
			end)
			table.insert(out, ok and 'Detonate done' or ('Detonate failed: ' .. tostring(err)))
		end
	end
	note('boom: ' .. table.concat(out, ' | '))
	return out
end

-- Where a soldier can stand on this level: spatial entities whose type names say spawn.
local function spots()
	local counts, first = {}, {}
	local seen = 0
	EntityManager:TraverseAllEntities(function(e)
		seen = seen + 1
		local name = e.typeInfo.name
		if string.find(name, 'Spawn') then
			counts[name] = (counts[name] or 0) + 1
			if first[name] == nil and e:Is('SpatialEntity') then
				local ok, t = pcall(function() return SpatialEntity(e).transform.trans end)
				first[name] = ok and v3(t) or ('? ' .. tostring(t))
			end
		end
	end)
	local out = { string.format('%d spatial entities looked at', seen) }
	for name, n in pairs(counts) do
		table.insert(out, string.format('%s x%d, the first at %s', name, n, first[name]))
	end
	return out
end

-- A player of the lab's own (as VR_Stand is made), with the M67 in slot 6, at a place and facing yaw (radians, 0 = +z).
local LAB = 'VR_GrenadeLab'
local function asset(path, cast)
	local c = ResourceManager:SearchForDataContainer(path)
	if c == nil then
		error('not loaded: ' .. path)
	end
	return cast(c)
end
local function bot(args)
	local x, y, z, yaw = tonumber(args[2]), tonumber(args[3]), tonumber(args[4]), tonumber(args[5]) or 0
	if x == nil or y == nil or z == nil then
		return { 'usage: bfvr.grenade bot <x y z> [yaw]' }
	end
	local player = PlayerManager:GetPlayerByName(LAB)
	if player == nil then
		player = PlayerManager:CreatePlayer(LAB, TeamId.Team1, SquadId.SquadNone)
		if player == nil then
			return { 'CreatePlayer refused' }
		end
		lab.input = EntryInput()
		lab.input.deltaTime = 1.0 / SharedUtils:GetTickrate()
		lab.input.flags = EntryInputFlags.AuthoritativeAiming
		player.input = lab.input
	end
	lab.yaw = yaw
	local f = Vec3(math.sin(yaw), 0, math.cos(yaw))
	local transform = LinearTransform(Vec3(f.z, 0, -f.x), Vec3(0, 1, 0), f, Vec3(x, y, z))
	if player.soldier ~= nil then
		player.soldier:SetTransform(transform)
		return { 'moved to ' .. v3(transform.trans) }
	end
	local look = asset('Persistence/Unlocks/Soldiers/Visual/MP/Us/MP_US_Assault_Appearance01', UnlockAsset)
	player:SelectUnlockAssets(asset('Gameplay/Kits/USAssault', VeniceSoldierCustomizationAsset), { look })
	player.selectedKit = asset('Characters/Soldiers/MpSoldier', SoldierBlueprint)
	local soldier = player:CreateSoldier(player.selectedKit, transform)
	if soldier == nil then
		return { 'CreateSoldier failed' }
	end
	soldier.maxHealth = 100
	player:SpawnSoldierAt(soldier, transform, CharacterPoseType.CharacterPoseType_Stand)
	local gun = UnlockWeaponAndSlot()
	gun.slot = WeaponSlot.WeaponSlot_0
	gun.weapon = asset('Weapons/M16A4/U_M16A4', SoldierWeaponUnlockAsset)
	local grenade = UnlockWeaponAndSlot()
	grenade.slot = WeaponSlot.WeaponSlot_6
	grenade.weapon = asset('Weapons/M67/U_M67', SoldierWeaponUnlockAsset)
	local kit = CustomizeSoldierData()
	kit.activeSlot = WeaponSlot.WeaponSlot_0
	kit.removeAllExistingWeapons = true
	kit.weapons:add(gun)
	kit.weapons:add(grenade)
	if player.soldier ~= nil then
		player.soldier:ApplyCustomization(kit)
	end
	return { 'spawned at ' .. v3(transform.trans) .. (player.soldier ~= nil and ', alive' or ', no soldier after the spawn') }
end

-- What the engine makes during the lab's throw: any projectile's data, where, and the made entity followed every 0.1 s. Installed only
-- while a throw is watched (fire, until 6 s after it) and taken off after: in a real game nothing of the lab's sees the engine's grenades
-- (the verifier of 8b22daf). lab.watching also guards it, should Uninstall fail.
lab.watching, lab.hook = false, nil
local function watch(on)
	lab.watching = on
	if on and lab.hook == nil then
		lab.hook = Hooks:Install('EntityFactory:Create', 1, function(hookCtx, entityData, transform)
			if not lab.watching then
				return
			end
			local name = entityData.typeInfo.name
			-- (the thrown gadgets too: the bags' SupplySphereEntityData, the C4's and mines' ExplosionPackEntityData, 2026-12-20, #97)
			if not (string.find(name, 'Grenade') or string.find(name, 'Projectile') or string.find(name, 'SupplySphere') or string.find(name, 'ExplosionPack')) then
				return
			end
			local e = hookCtx:Call()
			lab.made = lab.made + 1
			note(string.format('factory: %s made %s at %s, forward %s', name, e and e.typeInfo.name or 'nil', v3(transform.trans), v3(transform.forward)))
			if e ~= nil and e:Is('SpatialEntity') then
				table.insert(lab.live, { e = e, id = lab.made, t = 0, from = transform.trans })
			end
		end)
	end
	-- (the engine may make a soldier's grenade from its blueprint, not its data: that hook too, 2026-12-15, #54)
	if on and lab.bphook == nil then
		lab.bphook = Hooks:Install('EntityFactory:CreateFromBlueprint', 1, function(hookCtx, blueprint, transform, variation, parent)
			if not lab.watching then
				return
			end
			local name = blueprint and blueprint.name or '?'
			-- (and the placed gadgets' vehicles, the beacon, T-UGS and mortar, by their blueprints' folder: 2026-12-20, #97)
			if not (string.find(name, 'Grenade') or string.find(name, 'Projectile') or string.find(name, 'M67') or string.find(name, 'Gadgets')) then
				return
			end
			local bus = hookCtx:Call()
			lab.made = lab.made + 1
			local n = bus and bus.entities and #bus.entities or 0
			note(string.format('blueprint: %s made %d entities at %s, forward %s', name, n, v3(transform.trans), v3(transform.forward)))
			if bus ~= nil and bus.entities ~= nil then
				for _, e in ipairs(bus.entities) do
					if e:Is('SpatialEntity') then
						table.insert(lab.live, { e = e, id = lab.made, t = 0, from = transform.trans })
						break
					end
				end
			end
		end)
	end
	if not on then
		for _, k in ipairs({ 'hook', 'bphook' }) do
			if lab[k] ~= nil then
				local ok = pcall(function()
					lab[k]:Uninstall()
				end)
				if ok then
					lab[k] = nil
				end
			end
		end
	end
end

-- The throw, as fun-bots makes its bots throw: slot 6 selected (EIASelectWeapon6), then fire held and let go. Driven from Engine:Update.
lab.script = nil
local function fire(args)
	local player = PlayerManager:GetPlayerByName(LAB)
	if player == nil or player.soldier == nil or lab.input == nil then
		return { 'no lab soldier (bfvr.grenade bot first)' }
	end
	lab.pitch = math.rad(tonumber(args[2]) or 0)
	lab.script = { t = 0 }
	watch(true)
	return { 'throwing: select 6 now, fire held 1.5 s to 1.8 s, pitch ' .. string.format('%.1f', math.deg(lab.pitch)) .. ' degrees' }
end

-- The shot's launch speed written (MakeWritable): every M67 after it, everyone's. "speed <up> <forward>"; "speed" alone puts back 3, 18.
local function speed(args)
	if lab.shot == nil then
		find()
	end
	if lab.shot == nil then
		return { 'no M67 shot' }
	end
	local up, forward = tonumber(args[2]) or 3, tonumber(args[3]) or 18
	-- (MakeWritable is the data container's, WeaponFiringData: the shot is a struct inside it, 2026-12-15)
	lab.firing:MakeWritable()
	lab.shot.initialSpeed = Vec3(0, up, forward)
	return { 'shot initialSpeed now ' .. v3(lab.shot.initialSpeed) }
end

Events:Subscribe('Engine:Update', function(deltaTime)
	local s = lab.script
	if s == nil or lab.input == nil then
		return
	end
	local before = s.t
	s.t = s.t + deltaTime
	lab.input.authoritativeAimingYaw = lab.yaw or 0
	lab.input.authoritativeAimingPitch = lab.pitch or 0
	lab.input:SetLevel(EntryInputActionEnum.EIASelectWeapon6, s.t < 0.3 and 1 or 0)
	lab.input:SetLevel(EntryInputActionEnum.EIAFire, (s.t >= 1.5 and s.t < 1.8) and 1 or 0)
	if before < 1.8 and s.t >= 1.8 then
		local player = PlayerManager:GetPlayerByName(LAB)
		local slot = player and player.soldier and player.soldier.weaponsComponent.currentWeaponSlot
		note(string.format("fire let go at %.2f s, the soldier's slot %s", s.t, tostring(slot)))
	end
	if s.t > 6 then
		lab.script = nil
		watch(false)
	end
end)


Events:Subscribe('Level:Destroy', function()
	lab.live, lab.shot, lab.projectile, lab.data, lab.script, lab.input = {}, nil, nil, nil, nil, nil
	lab.firing = nil
	watch(false)
end)

-- "bfvr.grenade watch [seconds]": the hook on for a while without the lab's soldier, so a real player's throw (the bench's key G) is
-- followed the same way: where the engine makes it, its forward, and its path every 0.1 s (#54: does a write to the shot steer it?).
lab.watchLeft = nil
Events:Subscribe('Engine:Update', function(deltaTime)
	if lab.watchLeft == nil then
		return
	end
	lab.watchLeft = lab.watchLeft - deltaTime
	-- (neither factory hook saw a player's own throw on the bench, 2026-12-15: the grenades are looked for by their class instead)
	lab.seen = lab.seen or {}
	local looked, err = pcall(function()
	for _, kind in ipairs({ 'ServerGrenadeEntity', 'ServerProjectileEntity', 'ServerMeshProjectileEntity' }) do
		local it = EntityManager:GetIterator(kind)
		local e = it and it:Next()
		while e ~= nil do
			local id = e.instanceId
			if not lab.seen[id] then
				lab.seen[id] = true
				lab.made = lab.made + 1
				local ok, p = pcall(function()
					return SpatialEntity(e).transform
				end)
				note(string.format('found: %s #%d at %s, forward %s', kind, lab.made, ok and v3(p.trans) or '?', ok and v3(p.forward) or '?'))
				table.insert(lab.live, { e = e, id = lab.made, t = 0, from = ok and p.trans or nil })
			end
			e = it:Next()
		end
	end
	end)
	if not looked and not lab.lookErr then
		lab.lookErr = true
		note('the class search failed: ' .. tostring(err))
	end
	if lab.watchLeft <= 0 and lab.script == nil then
		lab.watchLeft = nil
		watch(false)
		note('watch over')
	end
end)
-- The vehicles near each human player, the placed gadgets (beacon, T-UGS, mortar) among them (#97): where from the soldier (his left, up, ahead), their up.
local function near(reach)
	local out = {}
	for _, player in ipairs(PlayerManager:GetPlayers()) do
		local s = player.soldier
		if s ~= nil and not string.find(player.name, '^BOT_') then
			local t = s.transform
			for _, kind in ipairs({ 'ServerVehicleEntity', 'ServerGameComponentEntity' }) do
				local it = EntityManager:GetIterator(kind)
				local e = it and it:Next()
				while e ~= nil do
					local ok, line = pcall(function()
						local at = SpatialEntity(e).transform
						local d = Vec3(at.trans.x - t.trans.x, at.trans.y - t.trans.y, at.trans.z - t.trans.z)
						if d.magnitude > reach then
							return nil
						end
						return string.format('%s %s: %.2f left, %.2f up, %.2f ahead of %s; its up %s', kind, e.data and e.data.partition and e.data.partition.name or '?',
							d.x * t.left.x + d.y * t.left.y + d.z * t.left.z, d.y, d.x * t.forward.x + d.y * t.forward.y + d.z * t.forward.z, player.name, v3(at.up))
					end)
					if line ~= nil then
						table.insert(out, ok and line or (kind .. ': ' .. tostring(line)))
					end
					e = it:Next()
				end
			end
		end
	end
	return out
end

local function watchFor(args)
	local seconds = tonumber(args[2]) or 6
	lab.lines = {}
	lab.watchLeft = seconds
	watch(true)
	local out = { string.format('watching every grenade made for %.1f s', seconds) }
	for _, player in ipairs(PlayerManager:GetPlayers()) do
		local s = player.soldier
		if s ~= nil then
			local t = s.transform
			local held = {}
			if not string.find(player.name, '^BOT_') then
				for i, w in pairs(s.weaponsComponent.weapons) do
					if w ~= nil then
						table.insert(held, string.format('%d %s %d/%d', i - 1, w.name, w.primaryAmmo, w.secondaryAmmo))
					end
				end
			end
			table.insert(out, string.format('%s at %s, forward %s, aim yaw %.3f pitch %.3f%s', player.name, v3(t.trans), v3(t.forward),
				player.input and player.input.authoritativeAimingYaw or -1, player.input and player.input.authoritativeAimingPitch or -1,
				#held > 0 and (' [' .. table.concat(held, ', ') .. ']') or ''))
		end
	end
	note(table.concat(out, ' | '))
	return out
end

-- "bfvr.grenade later <command ...>": the command run on the next Engine:Update instead of in the RCON callback, its answer noted (track).
-- (2026-12-03: from the callback, TraverseAllEntities saw 0 entities on a loaded level and the M67's explosion couldn't be made either.)
local dispatch
lab.queue = {}
Events:Subscribe('Engine:Update', function()
	if #lab.queue == 0 then
		return
	end
	local q = lab.queue
	lab.queue = {}
	for _, args in ipairs(q) do
		local ok, out = pcall(dispatch, args)
		note('later ' .. table.concat(args, ' ') .. ': ' .. (ok and table.concat(out, ' | ') or ('error: ' .. tostring(out))))
	end
end)

-- meshes <unlock>: that gun's own bodies in the hands and what fits change them (its weapon states and its modifiers' unlocks).
local function meshes(name)
	local found = name and ResourceManager:SearchForDataContainer(name)
	if not found then
		return { 'no unlock ' .. tostring(name) }
	end
	local out = {}
	local function try(label, get)
		local ok, v = pcall(get)
		out[#out + 1] = label .. ' ' .. (ok and tostring(v) or 'error ' .. tostring(v))
	end
	local unlock = SoldierWeaponUnlockAsset(found)
	local data = SoldierWeaponData(SoldierWeaponBlueprint(unlock.weapon).object)
	try('states', function()
		local t = {}
		for i = 1, #data.weaponStates do
			local st = data.weaponStates[i]
			t[i] = i .. '=' .. (st.mesh1p and Asset(st.mesh1p).name or 'none')
		end
		return table.concat(t, ' ')
	end)
	try('modifiers', function()
		local t = {}
		for i = 1, #data.weaponModifierData do
			local m = data.weaponModifierData[i]
			local kinds = {}
			for k = 1, #m.modifiers do
				kinds[k] = m.modifiers[k].typeInfo.name
			end
			t[i] = (m.unlockAsset and Asset(m.unlockAsset).name or 'none') .. '(' .. table.concat(kinds, ',') .. ')'
		end
		return table.concat(t, ' ')
	end)
	return out
end

-- parts <unlock>: what the game lets that gun be fitted with, a line a choice (its own customization table: the names `bfvr.sync give` takes).
local function parts(name)
	local found = name and ResourceManager:SearchForDataContainer(name)
	if not found then
		return { 'no unlock ' .. tostring(name) }
	end
	local out = {}
	local ok, why = pcall(function()
		local data = SoldierWeaponData(SoldierWeaponBlueprint(SoldierWeaponUnlockAsset(found).weapon).object)
		local tableOf = CustomizationTable(VeniceSoldierWeaponCustomizationAsset(data.customization).customization)
		for i = 1, #tableOf.unlockParts do
			local part = CustomizationUnlockParts(tableOf.unlockParts[i])
			local names = {}
			for k = 1, #part.selectableUnlocks do
				names[k] = UnlockAssetBase(part.selectableUnlocks[k]).debugUnlockId .. '=' .. tostring(Asset(part.selectableUnlocks[k]).name)
			end
			out[#out + 1] = i .. ' ' .. tostring(part.uiCategorySid) .. ': ' .. table.concat(names, ' ')
		end
	end)
	if not ok then
		out[#out + 1] = 'error ' .. tostring(why)
	end
	return out
end

RCON:RegisterCommand('bfvr.grenade', RemoteCommandFlag.RequiresLogin, function(command, args, loggedIn)
	if args and args[1] == 'later' then
		local rest = {}
		for i = 2, #args do
			table.insert(rest, args[i])
		end
		table.insert(lab.queue, rest)
		return { 'OK', 'queued for the next frame: ' .. table.concat(rest, ' ') .. ' (bfvr.grenade track)' }
	end
	local ok, out = pcall(dispatch, args)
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

-- One command's answer lines (errors raised: the callers pcall it).
dispatch = function(args)
	local what = args and args[1] or 'find'
	if what == 'find' then
		return find(args[2])
	elseif what == 'throw' then
		return throw(args, args[8])
	elseif what == 'boom' then
		return boom(args)
	elseif what == 'spots' then
		return spots()
	elseif what == 'bot' then
		return bot(args)
	elseif what == 'fire' then
		return fire(args)
	elseif what == 'speed' then
		return speed(args)
	elseif what == 'init' then
		return init()
	elseif what == 'push' then
		-- Refused: it crashed the server both times (2026-12-03). pushAll stays for reading, not for running.
		return { 'push refused: PhysicsEntity(e).velocity on a ServerGrenadeEntity crashed the server twice (docs/research/server-grenade.md)' }
	elseif what == 'watch' then
		return watchFor(args)
	elseif what == 'track' then
		return lab.lines
	elseif what == 'put' then
		-- (a bench test, #97: a player's soldier stood at a place: the game puts the beacon down at some and never at others)
		local player = PlayerManager:GetPlayerByName(args[2] or '')
		local x, y, z = tonumber(args[3]), tonumber(args[4]), tonumber(args[5])
		if player == nil or player.soldier == nil or not (x and y and z) then
			return { 'usage: bfvr.grenade put <name> <x y z>' }
		end
		local t = player.soldier.transform:Clone()
		t.trans = Vec3(x, y, z)
		player.soldier:SetTransform(t)
		return { player.name .. ' at ' .. v3(t.trans) }
	elseif what == 'rules' then
		return rules(args[2])
	elseif what == 'parts' then
		return parts(args[2])
	elseif what == 'meshes' then
		return meshes(args[2])
	elseif what == 'near' then
		return near(tonumber(args[2]) or 6)
	end
	return { 'bfvr.grenade [later] find | throw <x y z> <vx vy vz> [blueprint|bpnet|bpt|bpobj|data|datanet|datat] | init | push | boom [x y z] ' ..
		'[detonate] | spots | bot <x y z> [yaw] | fire [pitch] | speed [up forward] | near [m] | rules [unlock] | parts <unlock> | meshes <unlock> | put <name> <x y z> | track' }
end
