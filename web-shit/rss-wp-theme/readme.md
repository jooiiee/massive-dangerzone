# RadioScouter Stockholm – WordPress theme

WordPress theme for Föreningen RadioScouter i Stockholm – SCØUT, built to the
association's graphic profile (purple #621388, Raleway Extra Bold and Roboto).

| Folder | What it is |
|---|---|
| `radioscouter-stockholm-theme/` | The theme itself. User documentation (in Swedish) and the changelog are in its `readme.txt`. |
| `tools/build_zip.py` | Builds the installable zip into `dist/` (not committed). |
| `tools/playground.py` | Starts a throwaway WordPress test site with the theme in WordPress Playground. |

## Install or update the theme

```
python tools/build_zip.py
```

Upload `dist/radioscouter-stockholm-theme-<version>.zip` under
**Utseende → Teman → Lägg till nytt → Ladda upp tema** (Appearance → Themes →
Add New → Upload Theme). When the theme is already installed, WordPress offers
to replace it.

## Test a change

```
python tools/playground.py
```

Open http://127.0.0.1:8765/ in a browser. It starts a WordPress site in the
browser tab (nothing is uploaded) with the theme, sample pages, posts, a menu and
Customizer values. Reload that address after editing to test the new version.

## Conventions

- **No hard-coded text.** Everything a visitor sees is a Customizer field,
  defined once in `radioscouter_customizer_fields()` in `inc/customizer.php`.
  Customizer labels are in Swedish.
- **No bundled logos.** The logo is uploaded under Webbplatsidentitet (Site
  Identity). Don't create, redraw or convert brand assets. The one exception is
  `screenshot.png` (the theme-list thumbnail): the white logo on purple.
- **Self-hosted fonts** in `assets/fonts/`, with their licences. Raleway is
  renamed "RSS Rubrik" there because its licence reserves the name for unmodified
  files.
- **Versioning:** bump `Version:` in `style.css`, `RADIOSCOUTER_VERSION` in
  `functions.php`, and add a changelog entry in `readme.txt`.

Version history before this folder was added to git (1.2.0–1.7.2) is in the
theme's `readme.txt`.
