"""Print the entity path (named ancestors) for dump lines matching a regex.
usage: python dumppath.py <dump.txt> <regex> [--depth N]"""
import re, sys
f, rx = sys.argv[1], re.compile(sys.argv[2])
stack = []  # (indent, name)
for no, line in enumerate(open(f, encoding='utf-8', errors='replace'), 1):
    m = re.match(r'^( *)ENT (\S+) "([^"]*)" : (\S+)', line)
    if m:
        ind = len(m.group(1))
        while stack and stack[-1][0] >= ind: stack.pop()
        name = m.group(3) or m.group(4).split('/')[-1]
        stack.append((ind, name))
    if rx.search(line):
        print(f'{no}: ' + ' / '.join(n for _, n in stack) + '  ::  ' + line.strip()[:110])
