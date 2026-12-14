"""A-29 JSBSim aircraft XML from JSBSim's t6texan2 (T-6A Texan II, Aeromatic / David Culp, LGPL 2.1 - credit it).

User decision 2026-10-14: use a similar aircraft's numbers, tune later. The aerodynamic coefficients (dimensionless)
stay as the T-6A's; the geometry (metrics) is scaled to the A-29. Mass, inertia, gear and engine are set on the
prefab's Aviation Toolkit components, not here (the toolkit's converter only reads metrics, flight_control and
aerodynamics).

usage: python make_a29_xml.py <t6texan2.xml> <out.xml>
"""
import sys, re

FT = 3.28084
A29 = {
    'wingarea': 19.4 * FT * FT,   # m2 -> ft2 (EMB-314)
    'wingspan': 11.14 * FT,       # m -> ft
}
LENGTH_RATIO = 11.38 / 10.16      # A-29 / T-6A fuselage length (tail arms)
# Tuning 2026-10-16 (BUGLIST #6): the T-6A lift curve on the heavier A-29 (4.06 t on 19.4 m2) lifted off only at
# ~200 km/h at 8 deg with take-off flaps; +20 % wing-body lift -> ~165-170 km/h (real A-29 ~160-170 km/h).
LIFT_SCALE = 1.2

src, out = sys.argv[1], sys.argv[2]
s = open(src, encoding='utf-8').read()


def get(tag):
    m = re.search(r'<%s unit="([A-Z0-9]+)">\s*([-0-9.]+)\s*</%s>' % (tag, tag), s)
    return float(m.group(2))


def put(tag, value):
    global s
    s, n = re.subn(r'(<%s unit="[A-Z0-9]+">)\s*[-0-9.]+\s*(</%s>)' % (tag, tag), r'\g<1> %.3f \g<2>' % value, s, count=1)
    assert n == 1, tag


area_ratio = A29['wingarea'] / get('wingarea')
chord = A29['wingarea'] / A29['wingspan']
put('htailarea', get('htailarea') * area_ratio)
put('vtailarea', get('vtailarea') * area_ratio)
put('htailarm', get('htailarm') * LENGTH_RATIO)
put('vtailarm', get('vtailarm') * LENGTH_RATIO)
put('wingarea', A29['wingarea'])
put('wingspan', A29['wingspan'])
put('chord', chord)


def scale_table_column(function_name, factor):
    """Multiply the value column of a 1-D <tableData> inside <function name=...> by factor."""
    global s
    start = s.index('<function name="%s">' % function_name)
    end = s.index('</function>', start)
    block = s[start:end]
    a = block.index('<tableData>') + len('<tableData>')
    b = block.index('</tableData>')
    rows = []
    for line in block[a:b].splitlines():
        parts = line.split()
        if len(parts) == 2:
            indent = line[:len(line) - len(line.lstrip())]
            line = '%s%s\t%.4f' % (indent, parts[0], float(parts[1]) * factor)
        rows.append(line)
    s = s[:start] + block[:a] + '\n'.join(rows) + block[b:] + s[end:]


scale_table_column('aero/coefficient/CLwbh', LIFT_SCALE)

s = s.replace('<description> T-6 Texan trainer </description>',
              '<description> A-29 Super Tucano (game model): T-6A Texan II aerodynamics, geometry scaled to the EMB-314 </description>')
s = re.sub(r'(<fdm_config name=")[^"]*"', r'\g<1>A29"', s, count=1)
open(out, 'w', encoding='utf-8', newline='\n').write(s)
print('A-29 XML written: wing %.1f ft2, span %.2f ft, chord %.2f ft, tail area x%.3f, tail arm x%.3f, lift x%.2f' % (
    A29['wingarea'], A29['wingspan'], chord, area_ratio, LENGTH_RATIO, LIFT_SCALE))
