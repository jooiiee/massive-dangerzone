"""Render Enfusion text resources (prefabs, configs) from templates and write their .meta files.

usage: python gen.py <templates_dir> <mod_dir> <guids.tsv>

Keep the templates in <ModId>_DevTools/gen/templates; the GUID registry (guid_registry.json) and
{{file:...}} snippets live next to the templates folder (in gen/), so every mod has its own.

Template syntax
  {{ref:Some/Path.et}}  -> "{GUID}Some/Path.et"  (GUID from: this mod's metas / generated files / vanilla+PFC table)
  {{guid:Some/Path.et}} -> "GUID"
  {{id}}                -> a fresh 16-hex id, deterministic per file+occurrence (component / container ids)

Files whose name starts with '!' keep the GUID of an existing (vanilla) resource: they are overrides
(e.g. entity catalog patches). The '!' is stripped from the output name.
"""
import hashlib, json, os, re, sys

TPL, MOD, TSV = sys.argv[1], sys.argv[2], sys.argv[3]
GEN_DIR = os.path.dirname(os.path.normpath(os.path.abspath(TPL)))
REG = os.path.join(GEN_DIR, 'guid_registry.json')
SEED = os.path.basename(os.path.normpath(os.path.abspath(MOD)))
registry = json.load(open(REG)) if os.path.exists(REG) else {}

vanilla = {}
for line in open(TSV, encoding='utf-8'):
    parts = line.rstrip('\n').split('\t')
    if len(parts) >= 2:
        vanilla.setdefault(parts[1], parts[0])

mod_metas = {}
for root, _, files in os.walk(MOD):
    for f in files:
        if f.endswith('.meta'):
            txt = open(os.path.join(root, f), encoding='utf-8', errors='replace').read(400)
            m = re.search(r'Name "\{([0-9A-F]{16})\}/?([^"]+)"', txt)
            if m:
                mod_metas[m.group(2)] = m.group(1)

templates = []
for root, _, files in os.walk(TPL):
    for f in files:
        rel = os.path.relpath(os.path.join(root, f), TPL).replace('\\', '/')
        templates.append(rel)

def out_rel(rel):
    d, f = os.path.split(rel)
    return (d + '/' if d else '') + f.lstrip('!')

def new_guid(path):
    h = hashlib.sha1((SEED + ':' + path).encode()).hexdigest()[:16].upper()
    return h

generated = {}
for rel in templates:
    o = out_rel(rel)
    if os.path.basename(rel).startswith('!'):
        g = vanilla.get(o)
        if not g:
            sys.exit(f'override target not found in vanilla table: {o}')
    else:
        g = mod_metas.get(o) or registry.get(o) or new_guid(o)
    registry[o] = g
    generated[o] = g

def resolve(path):
    for table in (generated, mod_metas, vanilla):
        if path in table:
            return table[path]
    sys.exit(f'unresolved reference: {path}')

META_CLASS = {'.et': 'EntityTemplateResourceClass', '.conf': 'CONFResourceClass', '.ct': 'ComponentTemplateResourceClass',
              '.pap': 'ProcAnimProjectResourceClass', '.siga': 'ProcAnimSignalResourceClass'}   # E9 leaf-sight fold
missing = []
for rel in templates:
    o = out_rel(rel)
    src = open(os.path.join(TPL, rel), encoding='utf-8').read()
    counter = [0]

    def sub(m):
        kind, arg = m.group(1), m.group(2)
        if kind == 'ref':
            return '{%s}%s' % (resolve(arg), arg)
        if kind == 'guid':
            return resolve(arg)
        if kind == 'id':
            counter[0] += 1
            # include the mod (SEED): with the path alone, two mods overriding the same catalog .conf got the same
            # entry ids, so one mod's catalog entry replaced the other's when both were loaded (found by the FAV session)
            return hashlib.sha1(f'{SEED}:{o}#{counter[0]}'.encode()).hexdigest()[:16].upper()
        if kind == 'file':
            return open(os.path.join(GEN_DIR, arg), encoding='utf-8').read().strip()
        raise ValueError(kind)

    text = re.sub(r'\{\{(ref|guid|id|file):?([^}]*)\}\}', sub, src)
    dst = os.path.join(MOD, o)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    open(dst, 'w', encoding='utf-8', newline='\n').write(text)

    ext = os.path.splitext(o)[1]
    cls = META_CLASS.get(ext)
    if cls:
        meta = dst + '.meta'
        cfgs = ''.join(f'  {cls} {p}{" : PC" if p != "PC" else ""} {{\n  }}\n' for p in ('PC', 'XBOX_ONE', 'XBOX_SERIES', 'PS4', 'PS5', 'HEADLESS'))
        open(meta, 'w', encoding='utf-8', newline='\n').write(
            'MetaFileClass {\n Name "{%s}%s"\n Configurations {\n%s }\n}' % (generated[o], o, cfgs))
    print(f'{generated[o]}  {o}')

json.dump(registry, open(REG, 'w'), indent=1, sort_keys=True)
print('registry:', REG)
