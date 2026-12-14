"""Summarise the latest scripted game test: verdicts, script errors and screenshots.

usage: python test_report.py <profile_dir> <log_tag> [--since-minutes N] [--sheet]
  <log_tag>  the harness prefix without brackets, e.g. A29TEST, TDPFR, NHFR
  --sheet    also writes <profile_dir>/sheet.jpg, a contact sheet of the run's screenshots

Prints PASS/FAIL/COMPLETE lines, SCRIPT (E) errors and VM exceptions from the newest console.log,
then converts that run's .bmp screenshots (in <profile_dir>/profile) to small .jpg files you can view
with the Read tool (<profile_dir>/shots/*.jpg).
"""
import os, re, sys, time

prof, tag = sys.argv[1], sys.argv[2]
since_min = float(sys.argv[sys.argv.index('--since-minutes') + 1]) if '--since-minutes' in sys.argv else None
sys.stdout.reconfigure(encoding='utf-8')

logs = os.path.join(prof, 'logs')
runs = sorted((os.path.join(logs, d) for d in os.listdir(logs)), key=os.path.getctime)
run = runs[-1]
log = os.path.join(run, 'console.log')
start = os.path.getctime(run)
print('log:', log)

verdict = re.compile(r'\[%s\].*\b(PASS|FAIL|COMPLETE)\b' % re.escape(tag))
errors = re.compile(r'SCRIPT    \(E\)|VIRTUAL MACHINE EXCEPTION|Can\'t compile')
n_pass = n_fail = 0
complete = False
for line in open(log, encoding='utf-8', errors='replace'):
    if verdict.search(line):
        print(line.rstrip())
        n_pass += ' PASS ' in line
        n_fail += ' FAIL ' in line
        complete |= 'COMPLETE' in line
    elif errors.search(line):
        print('ERR', line.rstrip())
print(f'== {n_pass} PASS, {n_fail} FAIL, complete={complete}')
if not complete:
    print('== the test did not finish (crash, freeze, timeout or compile error) - read the end of console.log')

shots_dir = os.path.join(prof, 'profile')
cutoff = start - 5 if since_min is None else time.time() - since_min * 60
bmps = sorted((f for f in os.listdir(shots_dir) if f.lower().endswith('.bmp') and os.path.getmtime(os.path.join(shots_dir, f)) >= cutoff),
              key=lambda f: os.path.getmtime(os.path.join(shots_dir, f))) if os.path.isdir(shots_dir) else []
if not bmps:
    print('no screenshots from this run')
    sys.exit(0)

from PIL import Image
out = os.path.join(prof, 'shots')
os.makedirs(out, exist_ok=True)
thumbs = []
for f in bmps:
    im = Image.open(os.path.join(shots_dir, f)).convert('RGB')
    im.thumbnail((1200, 1200))
    dst = os.path.join(out, f[:-4] + '.jpg')
    im.save(dst, quality=85)
    thumbs.append((f[:-4], im))
    print('shot:', dst)

if '--sheet' in sys.argv:
    from PIL import ImageDraw
    w, h = 600, 338
    cols = 3
    rows = (len(thumbs) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * w, rows * h), 'black')
    for i, (name, im) in enumerate(thumbs):
        t = im.copy()
        t.thumbnail((w, h))
        x, y = (i % cols) * w, (i // cols) * h
        sheet.paste(t, (x, y))
        ImageDraw.Draw(sheet).text((x + 6, y + 6), name, fill='yellow')
    dst = os.path.join(prof, 'sheet.jpg')
    sheet.save(dst, quality=85)
    print('sheet:', dst)
