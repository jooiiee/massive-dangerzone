"""Generate an AI ballistic table (.conf) for a projectile, in the format of the vanilla AIBT_*.conf files.

usage: python -I gen_aibt.py <out.conf> <init speed m/s> <AirDrag> <Mass>

Model (fitted to the vanilla AIBT_Grenade_HEDP_M433.conf, within ~3 %): gravity 9.81 plus quadratic drag with
acceleration (AirDrag / Mass) * v^2. Each row = one launch angle: horizontal range to the point where the projectile
is back at muzzle height, the aim height above the target (range * tan(angle)) and the time of flight. One table per
init-speed coefficient (the vanilla set 0.1 ... 5), angles from 0 up to the maximum-range angle.
"""
import math
import sys

COEFS = (0.1, 0.55, 0.775, 0.887, 0.944, 1, 1.25, 1.5, 2, 3, 5)
G = 9.81


def shoot(v0, theta, k, dt=0.001):
    x = y = t = 0.0
    vx, vy = v0 * math.cos(theta), v0 * math.sin(theta)
    while True:
        v = math.hypot(vx, vy)
        nx, ny = x + vx * dt, y + vy * dt
        vx += -k * v * vx * dt
        vy += (-G - k * v * vy) * dt
        t += dt
        if ny < 0 and t > 0.005:
            f = y / (y - ny)
            return x + (nx - x) * f, t - dt + dt * f
        x, y = nx, ny


def table(v0, k):
    rows = [(0.0, 0.0, 0.0)]
    angles = [a / 4 for a in range(1, 40)] + list(range(10, 46))   # 0.25 deg steps to 10 deg, then 1 deg
    best = 0.0
    for deg in angles:
        th = math.radians(deg)
        x, t = shoot(v0, th, k)
        if x <= best:
            break                                                      # past the maximum-range angle
        best = x
        rows.append((x, x * math.tan(th), t))
    return rows


def main():
    out, speed, drag, mass = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
    k = drag / mass
    lines = ['BallisticTableArray {', ' "Table data" {']
    for i, c in enumerate(COEFS):
        lines += ['  BallisticTable "{4A4B0000000007%02d}" {' % (i + 1),
                  '   InitSpeedCoefficient %g' % c,
                  '   "Table data" {']
        lines += ['    %s %s %s' % tuple(('%.3f' % v).rstrip('0').rstrip('.') or '0' for v in r)
                  for r in table(speed * c, k)]
        lines += ['   }', '  }']
    lines += [' }', '}']
    open(out, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    print('wrote', out, 'max range at coef 1: %.0f m' % table(speed, k)[-1][0])


main()
