-- Quaternions and vectors as plain numbers (VU's Quat and Vec3 for input and output only): x, y, z, w; Hamilton product.

local Q = {}

function Q.new(x, y, z, w)
	return { x = x, y = y, z = z, w = w }
end

function Q.ofQuat(q)
	return { x = q.x, y = q.y, z = q.z, w = q.w }
end

function Q.toQuat(q)
	return Quat(q.x, q.y, q.z, q.w)
end

function Q.identity()
	return { x = 0, y = 0, z = 0, w = 1 }
end

function Q.mul(a, b)
	return {
		x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
		y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
		w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
	}
end

function Q.conj(q)
	return { x = -q.x, y = -q.y, z = -q.z, w = q.w }
end

function Q.normalize(q)
	local n = math.sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w)
	if n < 1e-9 then
		return Q.identity()
	end
	return { x = q.x / n, y = q.y / n, z = q.z / n, w = q.w / n }
end

-- v rotated by q (q v q*).
function Q.rotate(q, v)
	local tx = 2 * (q.y * v.z - q.z * v.y)
	local ty = 2 * (q.z * v.x - q.x * v.z)
	local tz = 2 * (q.x * v.y - q.y * v.x)
	return {
		x = v.x + q.w * tx + (q.y * tz - q.z * ty),
		y = v.y + q.w * ty + (q.z * tx - q.x * tz),
		z = v.z + q.w * tz + (q.x * ty - q.y * tx),
	}
end

function Q.axisAngle(ax, ay, az, angle)
	local n = math.sqrt(ax * ax + ay * ay + az * az)
	if n < 1e-9 then
		return Q.identity()
	end
	local s = math.sin(angle / 2) / n
	return { x = ax * s, y = ay * s, z = az * s, w = math.cos(angle / 2) }
end

-- The shortest turn taking direction a onto direction b (both need not be unit).
function Q.fromTo(a, b)
	local la = math.sqrt(a.x * a.x + a.y * a.y + a.z * a.z)
	local lb = math.sqrt(b.x * b.x + b.y * b.y + b.z * b.z)
	if la < 1e-9 or lb < 1e-9 then
		return Q.identity()
	end
	local ax, ay, az = a.x / la, a.y / la, a.z / la
	local bx, by, bz = b.x / lb, b.y / lb, b.z / lb
	local d = ax * bx + ay * by + az * bz
	if d < -0.999999 then
		-- opposite: any axis at right angles to a
		local px, py, pz = 0, -az, ay
		if px * px + py * py + pz * pz < 1e-6 then
			px, py, pz = az, 0, -ax
		end
		return Q.axisAngle(px, py, pz, math.pi)
	end
	return Q.normalize({ x = ay * bz - az * by, y = az * bx - ax * bz, z = ax * by - ay * bx, w = 1 + d })
end

-- The turn taking the axes x, y, z (unit and square to each other, right-handed) to the given vectors: the rotation whose columns they are.
function Q.fromBasis(x, y, z)
	local tr = x.x + y.y + z.z
	if tr > 0 then
		local s = 2 * math.sqrt(1 + tr)
		return Q.normalize({ x = (y.z - z.y) / s, y = (z.x - x.z) / s, z = (x.y - y.x) / s, w = s / 4 })
	elseif x.x > y.y and x.x > z.z then
		local s = 2 * math.sqrt(math.max(1e-12, 1 + x.x - y.y - z.z))
		return Q.normalize({ x = s / 4, y = (y.x + x.y) / s, z = (z.x + x.z) / s, w = (y.z - z.y) / s })
	elseif y.y > z.z then
		local s = 2 * math.sqrt(math.max(1e-12, 1 + y.y - x.x - z.z))
		return Q.normalize({ x = (y.x + x.y) / s, y = s / 4, z = (z.y + y.z) / s, w = (z.x - x.z) / s })
	end
	local s = 2 * math.sqrt(math.max(1e-12, 1 + z.z - x.x - y.y))
	return Q.normalize({ x = (z.x + x.z) / s, y = (z.y + y.z) / s, z = s / 4, w = (x.y - y.x) / s })
end

function Q.v(x, y, z)
	return { x = x, y = y, z = z }
end

function Q.add(a, b)
	return { x = a.x + b.x, y = a.y + b.y, z = a.z + b.z }
end

function Q.sub(a, b)
	return { x = a.x - b.x, y = a.y - b.y, z = a.z - b.z }
end

function Q.scale(a, k)
	return { x = a.x * k, y = a.y * k, z = a.z * k }
end

function Q.dot(a, b)
	return a.x * b.x + a.y * b.y + a.z * b.z
end

function Q.cross(a, b)
	return { x = a.y * b.z - a.z * b.y, y = a.z * b.x - a.x * b.z, z = a.x * b.y - a.y * b.x }
end

function Q.length(a)
	return math.sqrt(a.x * a.x + a.y * a.y + a.z * a.z)
end

function Q.unit(a)
	local n = Q.length(a)
	if n < 1e-9 then
		return { x = 0, y = 0, z = 0 }
	end
	return { x = a.x / n, y = a.y / n, z = a.z / n }
end

-- A head's turn in a frame of axes f { up, forward, left }: yaw about up (left positive), then pitch about left (up positive), then roll about
-- forward (the right ear down positive). S.apply turns the drawn head the same way.
function Q.lookIn(f, yaw, pitch, roll)
	local turn = Q.mul(Q.axisAngle(f.up.x, f.up.y, f.up.z, yaw), Q.axisAngle(f.left.x, f.left.y, f.left.z, -pitch))
	return Q.mul(turn, Q.axisAngle(f.forward.x, f.forward.y, f.forward.z, roll))
end

-- A look in the level world (yaw: 0 along z, left positive) as yaw, pitch and roll in a seat's own axes f, tilted as the vehicle or raised as the gun (#24).
local kLevel = { up = { x = 0, y = 1, z = 0 }, forward = { x = 0, y = 0, z = 1 }, left = { x = 1, y = 0, z = 0 } }
function Q.lookFromSeat(f, yaw, pitch, roll)
	local turn = Q.lookIn(kLevel, yaw, pitch, roll)
	local forward, left, up = Q.rotate(turn, kLevel.forward), Q.rotate(turn, kLevel.left), Q.rotate(turn, kLevel.up)
	return math.atan(Q.dot(forward, f.left), Q.dot(forward, f.forward)), math.asin(math.max(-1, math.min(1, Q.dot(forward, f.up)))),
		math.atan(Q.dot(left, f.up), Q.dot(up, f.up))
end

function Q.finite(x)
	return type(x) == 'number' and x == x and x > -1e6 and x < 1e6
end

return Q
