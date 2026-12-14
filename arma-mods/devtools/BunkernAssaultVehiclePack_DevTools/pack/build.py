"""Bunkern Assault Vehicle Pack - render all generated text resources into the pack addon.

usage: python -I build.py [jackal] [fav]      (no argument = both vehicles)

1. each vehicle's generator (../<vehicle>/gen/gen_prefabs.py) writes its templates; its gen.py renders them into the
   pack addon with that vehicle's GUID registry (stable GUIDs, unchanged from the stand-alone mods);
2. the vehicles' catalog overrides (vanilla US catalogs, same path + GUID for every vehicle) are written to
   ../<vehicle>/gen/templates_catalog/ instead; this script merges them per list id into ONE override per catalog
   (gen/templates/Configs/EntityCatalog/...) and renders it with pack/gen/gen.py.
Model / texture builds stay per vehicle (Blender + the vehicle's Workbench import plugin).
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEV = os.path.dirname(HERE)
ADDON = os.path.join(os.path.dirname(DEV), 'addons', 'BunkernAssaultVehiclePack')
VEHICLES = [v for v in sys.argv[1:]] or ['jackal', 'fav']
ALL = ['jackal', 'fav']


def run(cmd, cwd):
    print('>', ' '.join(cmd), '(in %s)' % os.path.relpath(cwd, DEV))
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    out = (r.stdout or '') + (r.stderr or '')
    for line in out.splitlines():
        if re.search(r'unresolved|error|Traceback|Error', line):
            print('   ', line)
    if r.returncode:
        print(out)
        sys.exit('FAILED: ' + ' '.join(cmd))


def block_end(text, start):
    """Index after the brace block that opens at or after start."""
    i = text.index('{', start)
    depth = 0
    for j in range(i, len(text)):
        if text[j] == '{':
            depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                return j + 1
    raise ValueError('unbalanced braces')


def list_entities(text):
    """{list id: entities text} of a SCR_EntityCatalogMultiList override."""
    out = {}
    for m in re.finditer(r'SCR_EntityCatalogMultiListEntry "(\{[0-9A-F]{16}\})" \{', text):
        end = block_end(text, m.end() - 1)          # from the block's own opening brace
        body = text[m.end():end - 1]
        e = re.search(r'm_aEntities \{', body)
        if not e:
            continue
        ee = block_end(body, e.end() - 1)
        inner = body[e.end():ee - 1].strip('\n')
        out.setdefault(m.group(1), []).append(inner)
    return out


def merge_catalogs():
    names = set()
    for v in ALL:
        d = os.path.join(DEV, v, 'gen', 'templates_catalog', 'Configs', 'EntityCatalog', 'US')
        if os.path.isdir(d):
            names.update(os.listdir(d))
    for name in sorted(names):
        lists = {}
        for v in ALL:
            p = os.path.join(DEV, v, 'gen', 'templates_catalog', 'Configs', 'EntityCatalog', 'US', name)
            if not os.path.exists(p):
                continue
            text = open(p, encoding='utf-8').read()
            text = re.sub(r'"\{\{id\}\}"', '"{{{id}}}"', text)       # FAV wrote ids without braces
            for lid, parts in list_entities(text).items():
                lists.setdefault(lid, []).extend(parts)
            print('catalog part', v, name)
        out = ['SCR_EntityCatalogMultiList {', ' m_aMultiLists {']
        for lid, parts in lists.items():
            out += ['  SCR_EntityCatalogMultiListEntry "%s" {' % lid, '   m_aEntities {']
            out += parts
            out += ['   }', '  }']
        out += [' }', '}', '']
        dst = os.path.join(HERE, 'gen', 'templates', 'Configs', 'EntityCatalog', 'US', name)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
        print('merged', name, {k: len(v) for k, v in lists.items()})


for v in VEHICLES:
    g = os.path.join(DEV, v, 'gen')
    run([sys.executable, '-I', 'gen_prefabs.py'], g)
    run([sys.executable, '-I', 'gen.py', 'templates', ADDON, 'guids.tsv'], g)
merge_catalogs()
run([sys.executable, '-I', 'gen.py', 'templates', ADDON, os.path.join(DEV, 'jackal', 'gen', 'guids.tsv')],
    os.path.join(HERE, 'gen'))
print('pack build done ->', ADDON)
