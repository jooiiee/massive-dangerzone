"""Static pitch analysis of the A-29 with Propeller Flight Core's surface model (PFC_AeroSurface.CalculateForce,
same lift/drag/stall formulas). Level flight, wings level, no rotation: for each airspeed find the angle of attack
and elevator deflection that give lift = weight and zero pitch moment about the centre of mass, and the hands-off
pitch moment / stability slope dCm/dalpha.

usage: python pfc_trim.py [--tail-zero-lift DEG] [--wing-z Z] [--com-z Z] [--mass KG]
Surfaces are copied from A29_SuperTucano_base.et (keep in sync when they change)."""
import math, argparse

ap = argparse.ArgumentParser()
ap.add_argument('--tail-zero-lift', type=float, default=5.0)
ap.add_argument('--wing-z', type=float, default=0.42)
ap.add_argument('--com-z', type=float, default=0.18)
ap.add_argument('--mass', type=float, default=4060)
ap.add_argument('--flap-trim', type=float, default=0.0, help='extra nose-up elevator trim (deg), as A29 flap trim')
a = ap.parse_args()

RHO = 1.225
G = 9.81
COM = (0.0, 1.35, a.com_z)
MAXDEF = 28.0
STALL_BLEND = math.radians(15)

# (label, pos (x,y,z), chord, span, slope, skin, zeroLift, stallHi, stallLo, flapFrac, eff, arOverride, axis)
SURF = [
    ('wing', (3.0, 1.45, a.wing_z), 1.55, 4.6, 5.6, 0.009, -5.5, 17.5, -14, 0, 0.82, 6.4, None),
    ('aileron', (4.75, 1.6, -0.3), 0.65, 2.3, 5.6, 0.009, 0, 18, -18, 1, 0.8, 6.4, 'ail'),
    ('flaps', (1.9, 1.45, -0.3), 0.75, 2.4, 5.2, 0.009, 0, 16, -16, 1, 0.8, 6.4, 'flap'),
    ('elevator', (1.15, 1.95, -5.6), 1.05, 2.1, 4.8, 0.009, a.tail_zero_lift, 18, -18, 0.6, 0.85, 0, 'elev'),
]


def cl_of(aoa, slope, zl, hi, lo):
    zl, hi, lo = math.radians(zl), math.radians(hi), math.radians(lo)
    if lo <= aoa <= hi:
        return slope * (aoa - zl)
    st = hi if aoa > hi else lo
    cls = slope * (st - zl)
    flat = 2 * math.sin(aoa) * math.cos(aoa)
    d = abs(aoa - st)
    if d >= STALL_BLEND:
        return flat
    t = d / STALL_BLEND
    b = 0.5 + 0.5 * math.cos(math.pi * t)
    return cls * b + flat * (1 - b)


def forces(V, alpha_deg, elev_def):
    """Body frame: y up, z forward. Aircraft moves along velocity with body pitched alpha above it."""
    al = math.radians(alpha_deg)
    # flow direction = aircraft velocity in body frame
    fd = (0.0, -math.sin(al), math.cos(al))
    q = 0.5 * RHO * V * V
    Fy = Fz = My = 0.0
    for (lab, pos, ch, sp, sl, sk, zl, hi, lo, ff, e, aro, axis) in SURF:
        ndf = fd[1]                     # normal (0,1,0)
        lift = (-fd[0] * ndf, 1 - fd[1] * ndf, -fd[2] * ndf)
        ln = math.sqrt(sum(c * c for c in lift))
        lift = tuple(c / ln for c in lift)
        aoa = math.asin(max(-1, min(1, -ndf)))
        eff = aoa
        if ff > 0 and axis == 'elev':
            eff += math.radians(elev_def) * ff
        cl = cl_of(eff, sl, zl, hi, lo)
        ar = aro if aro > 0 else sp / ch
        cd = sk + cl * cl / (math.pi * ar * e) + 0.5 * math.sin(eff) ** 2
        area = ch * sp
        f = tuple((lift[i] * cl - fd[i] * cd) * q * area * 2 for i in range(3))   # mirrored pair
        Fy += f[1]
        Fz += f[2]
        ry, rz = pos[1] - COM[1], pos[2] - COM[2]
        My += ry * f[2] - rz * f[1]     # moment about +X (right): positive = nose DOWN?  (y up, z fwd: x = y cross z)
    return Fy, Fz, My


def lift_up(V, alpha, d):
    Fy, Fz, _ = forces(V, alpha, d)
    al = math.radians(alpha)
    # world up component (level flight path, body pitched alpha)
    return Fy * math.cos(al) + Fz * math.sin(al)


def trim(V):
    best = None
    for i in range(-80, 160):
        alpha = i * 0.1
        lo, hi = -MAXDEF, MAXDEF
        # elevator that zeroes the moment at this alpha (moment is monotonic in deflection)
        for _ in range(60):
            mid = (lo + hi) / 2
            if forces(V, alpha, mid)[2] > 0:
                hi = mid
            else:
                lo = mid
        d = (lo + hi) / 2
        err = lift_up(V, alpha, d) - a.mass * G
        if best is None or abs(err) < abs(best[2]):
            best = (alpha, d, err)
    return best


print('mass %.0f kg, CoM z %.2f, wing z %.2f, tail zero-lift %.1f deg' % (a.mass, a.com_z, a.wing_z, a.tail_zero_lift))
print('sign: My > 0 pushes the nose %s' % ('down' if forces(80, 5, 20)[2] > forces(80, 5, 0)[2] else 'up'))
for kmh in (180, 220, 260, 300, 340):
    V = kmh / 3.6
    alpha, d, err = trim(V)
    stick = -d / MAXDEF          # PFC: deflection = -pitch * max
    m0 = forces(V, alpha, 0)[2]
    dm = (forces(V, alpha + 1, d)[2] - forces(V, alpha - 1, d)[2]) / 2
    print('%3d km/h: trim alpha %5.2f deg, elevator %6.2f deg = stick %+.2f (%s), err %.0f N, '
          'hands-off moment %+.0f Nm, dM/dalpha %+.0f Nm/deg (%s)' % (
              kmh, alpha, d, stick, 'pull' if stick > 0 else 'push', err, m0, dm, 'stable' if dm > 0 else 'UNSTABLE'))


def stick_response(V, trim_def=0.0):
    """Equilibrium (moment = 0) for each stick position: alpha, load factor n, pitch rate of the flight path."""
    out = []
    for stick in (-1, -0.5, -0.25, 0, 0.25, 0.5, 1):
        d = -stick * MAXDEF + trim_def
        d = max(-45, min(45, d))
        lo, hi = -40.0, 40.0
        for _ in range(60):
            mid = (lo + hi) / 2
            if forces(V, mid, d)[2] > 0:
                hi = mid
            else:
                lo = mid
        alpha = (lo + hi) / 2
        n = lift_up(V, alpha, d) / (a.mass * G)
        q = G * (n - 1) / V * 180 / math.pi
        out.append((stick, alpha, n, q))
    return out


if __name__ == '__main__':
    import sys
    if '--stick' in sys.argv:
        pass
