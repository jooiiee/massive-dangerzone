"""Dump path -> GUID from Enfusion resourceDatabase.rdb files.
usage: python rdb.py out.tsv <rdb> [<rdb> ...]
"""
import re, struct, sys

if len(sys.argv) < 3 or sys.argv[1].lower().endswith('.rdb'):
    # the first argument is the OUTPUT file: never open a resource database for writing
    sys.exit('usage: python rdb.py out.tsv <rdb> [<rdb> ...]  (first argument is the output .tsv)')
out = open(sys.argv[1], 'w', encoding='utf-8')
pat = re.compile(rb'([\x01-\xff])\x00\x00\x00([A-Za-z0-9_][\x20-\x7e]{2,254}?\.[A-Za-z0-9]{1,12})\x00\x06\x00\x00\x00\x00\x00(.{8})', re.S)
for rdb in sys.argv[2:]:
    d = open(rdb, 'rb').read()
    n = 0
    for m in pat.finditer(d):
        ln = m.group(1)[0]
        path = m.group(2)
        if len(path) != ln:
            # length byte may count trailing NUL in some versions; accept either
            if len(path) + 1 != ln:
                continue
        guid = m.group(3)[::-1].hex().upper()
        out.write(f'{guid}\t{path.decode()}\t{rdb}\n')
        n += 1
    print(rdb, n)
