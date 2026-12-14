"""List {{ref:...}} paths in gen/templates that neither the GUID table nor the templates themselves provide.

usage: python -I check_refs.py <templates dir> <guids.tsv> [ignored prefix ...]
"""
import os, re, sys

tpl, tsv = sys.argv[1], sys.argv[2]
ignore = tuple(sys.argv[3:])
known = {l.split('\t')[1] for l in open(tsv, encoding='utf-8') if '\t' in l}
generated = set()
for root, _, files in os.walk(tpl):
    for f in files:
        generated.add(os.path.relpath(os.path.join(root, f), tpl).replace(os.sep, '/').replace('/!', '/'))
missing = set()
for root, _, files in os.walk(tpl):
    for f in files:
        for m in re.finditer(r'\{\{ref:([^}]*)\}\}', open(os.path.join(root, f), encoding='utf-8').read()):
            p = m.group(1)
            if p not in known and p not in generated and not p.startswith(ignore):
                missing.add(p)
print('unresolved:', sorted(missing) or 'none')
