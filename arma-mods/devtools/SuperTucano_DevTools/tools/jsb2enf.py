"""JSBSim aircraft XML -> Aviation Toolkit (AeroLabs, Workshop 69B307004DF5C417) config templates.

Python port of EnfusionJSBTools/XMLParser (MIT, ncdoe5002; source in thirdparty/EnfusionJSBTools) so we need no C++
build and no RunCmd/FileIO plugin. Same output classes and layout as the original:
  <Prefix>_AircraftGeometry.conf  FGAircraftConfig   (metrics, JSBSim units: ft, ft2)
  <Prefix>_FlightControls.conf    FGFCSConfig        (channels: summer, aerosurface_scale, pure_gain, kinematic, ...)
  <Prefix>_Aerodynamics.conf      AerodynamicsConfig (functions per axis, 1-D / 2-D lookup tables)
Differences to the original, on purpose:
  - writes gen.py TEMPLATES ("{{{id}}}" container ids) - gen.py gives stable ids and writes the .meta files
    (the original used random GUIDs on every run)
  - <difference> becomes Add(a, Mul(-1, b, ...)): the toolkit has no FGParamSub and its FGParamSubstract negates
    every argument; <quotient> is not supported by the toolkit -> error
  - 2-D tables: the toolkit's SCR_LookupRow2 holds 4 columns (r1..r4) like the original's output -> error if wider
  - <kinematic> traverse settings are written the same way; <switch>/<fcs_function> as name + outputs only (as the
    original - no logic)

usage: python jsb2enf.py <aircraft.xml> <templates_out_dir> <Prefix> ["Aircraft name"]
"""
import sys, os, re
import xml.etree.ElementTree as ET

ID = '"{{{id}}}"'


def num(x):
    """C++ ostream default (6 significant digits) look."""
    v = float(x)
    s = '%.6g' % v
    return s


def text(e, default=''):
    return (e.text or '').strip() if e is not None else default


def child_num(e, tag, default=0.0):
    c = e.find(tag)
    if c is None or not text(c):
        return default
    return float(text(c))


# ------------------------------------------------------------------ metrics
def metrics(root, name):
    m = root.find('metrics')
    if m is None:
        return None
    v = {k: child_num(m, k) for k in ('wingarea', 'wingspan', 'chord', 'wing_incidence', 'htailarea', 'vtailarea',
                                     'htailarm', 'vtailarm', 'lbarh', 'lbarv', 'vbarh', 'vbarv')}
    if not v['htailarea'] and v['wingarea']: v['htailarea'] = v['wingarea'] * 0.233
    if not v['vtailarea'] and v['wingarea']: v['vtailarea'] = v['wingarea'] * 0.100
    if not v['htailarm'] and v['wingspan']: v['htailarm'] = v['wingspan'] * 0.410
    if not v['vtailarm'] and v['wingspan']: v['vtailarm'] = v['htailarm']
    if v['chord']:
        if not v['lbarh'] and v['htailarm']: v['lbarh'] = v['htailarm'] / v['chord']
        if not v['lbarv'] and v['vtailarm']: v['lbarv'] = v['vtailarm'] / v['chord']
    if v['wingarea'] and v['chord'] and v['htailarea'] and v['htailarm'] and not v['vbarh']:
        v['vbarh'] = v['htailarea'] * v['htailarm'] / (v['wingarea'] * v['chord'])
    if v['wingarea'] and v['wingspan'] and v['vtailarea'] and v['vtailarm'] and not v['vbarv']:
        v['vbarv'] = v['vtailarea'] * v['vtailarm'] / (v['wingarea'] * v['wingspan'])
    o = ['FGAircraftConfig {', ' AircraftName "%s"' % name]
    for key, k in (('WingArea', 'wingarea'), ('WingSpan', 'wingspan'), ('cbar', 'chord'), ('WingIncidence', 'wing_incidence'),
                   ('HTailArea', 'htailarea'), ('VTailArea', 'vtailarea'), ('HTailArm', 'htailarm'), ('VTailArm', 'vtailarm')):
        o.append(' %s %s' % (key, num(v[k])))
    for key in ('lbarh', 'lbarv', 'vbarh', 'vbarv'):
        if v[key]:
            o.append(' %s %s' % (key, num(v[key])))
    o.append('}')
    return '\n'.join(o) + '\n'


# ------------------------------------------------------------------ flight controls
def default_output(name):
    p = re.sub(r'[ _]', '-', name).lower()
    return p if p.startswith('fcs/') else 'fcs/' + p


def outputs(comp, ind):
    outs = [text(o) for o in comp.findall('output') if text(o)]
    if not outs and comp.get('name'):
        outs = [default_output(comp.get('name'))]
    r = [ind + 'OutputNodes {']
    r += [ind + ' "%s"' % o for o in outs]
    r.append(ind + '}')
    return r


def inputs(comp, ind):
    r = [ind + 'InputNodes {']
    for i in comp.findall('input'):
        r += [ind + ' FGParameterProperty %s {' % ID, ind + '  propName "%s"' % text(i), ind + ' }']
    r.append(ind + '}')
    return r


def fcs_component(comp):
    tag = comp.tag.lower()
    I = '     '
    nm = comp.get('name')
    head = []
    if tag == 'summer':
        r = ['    FGSummer %s {' % ID] + ([I + 'Name "%s"' % nm] if nm else []) + outputs(comp, I)
        clip = comp.find('clipto') if comp.find('clipto') is not None else comp.find('clip')
        if clip is not None:
            r += [I + 'ClipMin ' + num(child_num(clip, 'min', -1)), I + 'ClipMax ' + num(child_num(clip, 'max', 1)), I + 'clip 1']
        return r + inputs(comp, I) + ['    }']
    if tag in ('aerosurface_scale', 'pure_gain'):
        ins = comp.findall('input')
        negated = tag == 'aerosurface_scale' and len(ins) == 1 and text(ins[0]).startswith('-')
        if negated:
            # the toolkit's FCS inputs are plain properties ("-prop" is looked up literally and reads 0):
            # out = scale(-x) == (-gain) * scale'(x) with the range mirrored (min' = -max, max' = -min)
            ins[0].text = text(ins[0])[1:]
        r = ['    FGGain %s {' % ID] + ([I + 'Name "%s"' % nm] if nm else []) + outputs(comp, I) + inputs(comp, I)
        if tag == 'aerosurface_scale':
            d, g = comp.find('domain'), comp.find('range')
            gain = child_num(comp, 'gain', 1)
            omin = child_num(g, 'min', -1) if g is not None else -1
            omax = child_num(g, 'max', 1) if g is not None else 1
            if negated:
                gain, omin, omax = -gain, -omax, -omin
            r += [I + 'Type "AEROSURFACE_SCALE"', I + 'Gain ' + num(gain),
                  I + 'InMin ' + num(child_num(d, 'min', -1) if d is not None else -1),
                  I + 'InMax ' + num(child_num(d, 'max', 1) if d is not None else 1),
                  I + 'OutMin ' + num(omin),
                  I + 'OutMax ' + num(omax),
                  I + 'ZeroCentered 1']
            # the toolkit's Clip() defaults to [0, 1] and runs after the gain: give a range around the output (its
            # own FlightControls_Base uses -1..1), or negative deflections (nose-up elevator, one aileron) are cut to 0
            lim = max(abs(omin), abs(omax), 1) * max(abs(gain), 1)
            r += [I + 'ClipMin ' + num(-lim), I + 'ClipMax ' + num(lim), I + 'clip 1']
        else:
            r += [I + 'Type "PURE_GAIN"', I + 'Gain ' + num(child_num(comp, 'gain', 1))]
        return r + ['    }']
    if tag == 'kinematic':
        tr = comp.find('traverse')
        sets = tr.findall('setting') if tr is not None else []
        # clip to the detent range (the toolkit's default [0, 1] held the flaps at 1 deg)
        pos = [child_num(s, 'position') for s in sets] or [0, 1]
        r = ['    FGKinemat %s {' % ID] + ([I + 'Name "%s"' % nm] if nm else []) + outputs(comp, I) + inputs(comp, I)
        r += [I + 'ClipMin ' + num(min(pos)), I + 'ClipMax ' + num(max(pos)), I + 'clip 1']
        if sets:
            r.append(I + 'traverses {')
            for s in sets:
                r += [I + ' FGTraverse %s {' % ID, I + '  pos ' + num(child_num(s, 'position')), I + '  time ' + num(child_num(s, 'time')), I + ' }']
            r.append(I + '}')
        return r + [I + 'DoScale 1', '    }']
    if tag in ('switch', 'fcs_function'):
        cls = 'FGSwitch' if tag == 'switch' else 'FGFCSFunction'
        print('[jsb2enf] warning: <%s name="%s"> written as name + outputs only (no logic, as the original)' % (tag, nm))
        return ['    %s %s {' % (cls, ID)] + ([I + 'Name "%s"' % nm] if nm else []) + outputs(comp, I) + ['    }']
    print('[jsb2enf] warning: FCS component <%s> skipped (not supported by the original converter)' % tag)
    return []


def flight_controls(root, name):
    f = root.find('flight_control')
    if f is None:
        return None
    o = ['FGFCSConfig {', ' configName "%s"' % (f.get('name') or name + '-FlightControls-Configuration'), ' Channels {']
    for ch in f.findall('channel'):
        o += ['  FGFCSChannel %s {' % ID, '   name "%s"' % ch.get('name', 'CHANNEL'), '   FCSComponents {']
        for comp in ch:
            o += fcs_component(comp)
        o += ['   }', '   ExecRate 1', '   isOn 1', '  }']
    o += [' }', '}']
    return '\n'.join(o) + '\n'


# ------------------------------------------------------------------ aerodynamics
def numbers(line):
    line = re.sub(r'<!--.*?-->', '', line)
    out = []
    for t in line.split():
        try:
            out.append(float(t))
        except ValueError:
            pass
    return out


def param(node, ind):
    """returns lines; first line has no indent (follows 'parameter ' / argument indent)"""
    tag = node.tag.lower()
    close = ind[:-1] + '}' if ind else '}'
    if tag in ('product', 'sum'):
        cls = 'FGParamMul' if tag == 'product' else 'FGParamAdd'
        r = ['%s %s {' % (cls, ID), ind + ' arguments {']
        for c in node:
            if c.tag == 'description':
                continue
            sub = param(c, ind + '  ')
            r.append(ind + '  ' + sub[0])
            r += sub[1:]
        return r + [ind + ' }', close]
    if tag == 'difference':
        args = [c for c in node if c.tag != 'description']
        # a - b - c = Add(a, Mul(-1, b), Mul(-1, c))
        r = ['FGParamAdd %s {' % ID, ind + ' arguments {']
        for k, c in enumerate(args):
            if k == 0:
                sub = param(c, ind + '  ')
                r.append(ind + '  ' + sub[0]); r += sub[1:]
            else:
                j = ind + '  '
                r += [j + 'FGParamMul %s {' % ID, j + ' arguments {', j + '  FGParameterValue %s {' % ID, j + '   Value -1', j + '  }']
                sub = param(c, j + '   ')
                r.append(j + '  ' + sub[0]); r += sub[1:]
                r += [j + ' }', j + '}']
        return r + [ind + ' }', close]
    if tag == 'quotient':
        sys.exit('[jsb2enf] ERROR: <quotient> has no Aviation Toolkit parameter class')
    if tag == 'property':
        return ['FGParameterProperty %s {' % ID, ind + ' propName "%s"' % text(node), close]
    if tag == 'table':
        return table(node, ind)
    # value and anything else
    return ['FGParameterValue %s {' % ID, ind + ' Value ' + num(text(node) or 0), close]


def table(node, ind):
    close = ind[:-1] + '}' if ind else '}'
    iv = [text(v) for v in node.findall('independentVar')]
    r = ['FGParameterTable %s {' % ID]
    if iv:
        r += [ind + ' input FGParameterProperty %s {' % ID, ind + '  propName "%s"' % iv[0], ind + ' }']
    if len(iv) > 1:
        r += [ind + ' inputY FGParameterProperty %s {' % ID, ind + '  propName "%s"' % iv[1], ind + ' }']
    if len(iv) > 2:
        sys.exit('[jsb2enf] ERROR: 3-D table (%s) not supported by the original converter' % iv)
    rows = [numbers(l) for l in (node.find('tableData').text or '').split('\n')]
    rows = [x for x in rows if x]
    r.append(ind + ' table SCR_LookupTable %s {' % ID)
    if len(iv) <= 1 or len(rows) <= 1:
        r.append(ind + '  xAxis {')
        r += [ind + '   ' + num(x[0]) for x in rows if len(x) >= 2]
        r += [ind + '  }', ind + '  values1D {']
        r += [ind + '   ' + num(x[1]) for x in rows if len(x) >= 2]
        r.append(ind + '  }')
    else:
        cols = rows[0]
        if len(cols) > 4:
            sys.exit('[jsb2enf] ERROR: 2-D table with %d columns (toolkit rows hold 4): %s' % (len(cols), iv))
        r.append(ind + '  xAxis {')
        r += [ind + '   ' + num(x[0]) for x in rows[1:]]
        r += [ind + '  }', ind + '  yAxis {']
        r += [ind + '   ' + num(c) for c in cols]
        r += [ind + '  }', ind + '  values2D {']
        for x in rows[1:]:
            r.append(ind + '   SCR_LookupRow2 %s {' % ID)
            r += [ind + '    r%d %s' % (k, num(x[k])) for k in range(1, min(len(x), 5))]
            r.append(ind + '   }')
        r.append(ind + '  }')
    r += [ind + ' }', close]
    return r


def function(f, ind):
    nm = f.get('name', '')
    nm = nm.rsplit('/', 1)[-1] if '/' in nm else nm
    r = [ind + 'FGFunction %s {' % ID]
    if nm:
        r.append(ind + ' name "%s"' % nm)
    for c in f:
        if c.tag.lower() == 'description':
            continue
        sub = param(c, ind + ' ')
        r.append(ind + ' parameter ' + sub[0])
        r += sub[1:]
        break
    r.append(ind + '}')
    return r


def aerodynamics(root):
    a = root.find('aerodynamics')
    if a is None:
        return None
    o = ['AerodynamicsConfig {']
    g = a.findall('function')
    if g:
        o.append(' globalFunctions {')
        for f in g:
            o += function(f, '  ')
        o.append(' }')
    axes = a.findall('axis')
    if axes:
        o.append(' AeroFunctions {')
        for ax in axes:
            o += ['  AeroFunctionArray %s {' % ID, '   functionGroup "%s"' % ax.get('name', 'GROUP').upper(), '   functions {']
            for f in ax.findall('function'):
                o += function(f, '    ')
            o += ['   }', '  }']
        o.append(' }')
    o.append('}')
    return '\n'.join(o) + '\n'


def main():
    xml, out, prefix = sys.argv[1], sys.argv[2], sys.argv[3]
    root = ET.parse(xml).getroot()
    name = sys.argv[4] if len(sys.argv) > 4 else (root.get('name') or os.path.splitext(os.path.basename(xml))[0])
    os.makedirs(out, exist_ok=True)
    n = 0
    for suffix, txt in (('AircraftGeometry', metrics(root, name)), ('FlightControls', flight_controls(root, name)),
                        ('Aerodynamics', aerodynamics(root))):
        if txt is None:
            continue
        p = os.path.join(out, '%s_%s.conf' % (prefix, suffix))
        open(p, 'w', encoding='utf-8', newline='\n').write(txt)
        print('[jsb2enf] wrote', p)
        n += 1
    print('[jsb2enf] %d config templates' % n)


if __name__ == '__main__':
    main()
