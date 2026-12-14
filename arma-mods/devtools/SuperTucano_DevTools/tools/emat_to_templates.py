"""Copy the mod's .emat files into generator templates, turning GUID references into {{ref:...}}."""
import sys, os, re, glob

S, M = sys.argv[1], sys.argv[2]
for f in glob.glob(M + '/Assets/**/*.emat', recursive=True):
    rel = os.path.relpath(f, M).replace(os.sep, '/')
    t = open(f, encoding='utf-8').read()
    t = re.sub(r'"\{[0-9A-F]{16}\}(Assets/[^"]+)"', lambda m: '"{{ref:%s}}"' % m.group(1), t)
    dst = os.path.join(S, 'gen', 'templates', rel)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    open(dst, 'w', encoding='utf-8', newline='\n').write(t)
    print(rel, '|', t.replace('\n', ' ')[:110])
