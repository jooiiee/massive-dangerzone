"""Build an installable WordPress theme zip.

Usage (from web-shit/rss-wp-theme):
    python tools/build_zip.py [output-folder]

Writes radioscouter-stockholm-theme-<version>.zip to dist/ (or the folder given),
with the version read from style.css. The theme folder sits at the top level of
the zip, which is what Appearance -> Themes -> Add New -> Upload Theme expects.
"""
import os
import re
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
THEME = 'radioscouter-stockholm-theme'
SKIP = {'desktop.ini', '.ds_store', 'thumbs.db'}


def theme_version(theme_dir):
    with open(os.path.join(theme_dir, 'style.css'), encoding='utf-8') as f:
        match = re.search(r'^Version:\s*(\S+)', f.read(), re.M)
    return match.group(1) if match else 'dev'


def main():
    theme_dir = os.path.join(ROOT, THEME)
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'dist')
    os.makedirs(out_dir, exist_ok=True)
    out = os.path.join(out_dir, '%s-%s.zip' % (THEME, theme_version(theme_dir)))

    count = 0
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        for folder, dirs, files in os.walk(theme_dir):
            dirs.sort()
            for name in sorted(files):
                if name.lower() in SKIP or name.startswith('~$'):
                    continue
                path = os.path.join(folder, name)
                z.write(path, os.path.relpath(path, ROOT).replace(os.sep, '/'))
                count += 1

    print('%s  (%d files)' % (out, count))


if __name__ == '__main__':
    main()
