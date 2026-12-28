# Install Battlefield 2 + OpenBF2 + AIX2 (Windows)

Instructions for an AI assistant that can control this PC. The person using the PC is called "the user".

## Rules for the assistant

- Read the whole guide before starting, then do the steps in order.
- Use only the links in this guide. If a link is dead or a file is not what the guide describes, stop and ask the user.
- Do not turn off antivirus. If a file is flagged, stop and tell the user.
- Use the exact folders below. The launcher script depends on them.
- Confirm each **Check** before moving on.

## Requirements

- 64-bit Windows
- The user's own Battlefield 2 CD key
- Plenty of free disk space: the game download alone is about 3.6 GB, before extraction, installation and mods
- Permission to create folders directly under `C:\`

## Final folder layout

| Item | Location |
|---|---|
| Battlefield 2 | `C:\Games\Battlefield 2` |
| AIX2 mod | A folder inside `C:\Games\Battlefield 2\mods` |
| OpenBF2 program | `C:\OpenBF2\openbf2-windows\x64\BF2.exe` |
| Launcher script | `C:\Games\Launch-BF2.cmd` |

## Step 1: Install Battlefield 2

1. Open <https://archive.org/details/battlefield-2_202509> and download `Battlefield 2.zip` (about 3.6 GB).
2. Extract it to a temporary folder and look at the contents. The archive page has no install instructions, so tell the user what is there before running anything.
3. Install the game to `C:\Games\Battlefield 2`. If an installer suggests another folder, change it. If the zip holds a ready-to-run game folder instead of an installer, copy it there.
4. When a CD key is requested, let the user type it.
5. Check the version of `C:\Games\Battlefield 2\BF2.exe`. OpenBF2 is based on Battlefield 2 version 1.50. If the game is older, stop and tell the user it needs the official 1.41 and 1.50 patches, in that order.

**Check:** `C:\Games\Battlefield 2\BF2.exe` and `C:\Games\Battlefield 2\mods\bf2` both exist, and the game is version 1.50.

## Step 2: Install OpenBF2

1. Open <https://github.com/kr4uzi/OpenBF2/releases> and find the newest release. It may be marked "Pre-release".
2. Download `openbf2-windows.zip` and its matching `.sha256` file.
3. Verify the zip against the `.sha256` file, for example with `Get-FileHash` in PowerShell. If they do not match, stop.
4. Extract the zip so that the program ends up at exactly `C:\OpenBF2\openbf2-windows\x64\BF2.exe`. Watch for an extra nested folder.
5. Read the README in the zip and follow any further Windows setup steps. If it conflicts with this guide, ask the user.

Windows SmartScreen may warn about OpenBF2 because its Windows builds are not code-signed. Let the user decide whether to continue.

**Check:** `C:\OpenBF2\openbf2-windows\x64\BF2.exe` exists.

## Step 3: Install the AIX2 mod

Download both parts, then install them in this order:

1. Core mod files: <https://www.moddb.com/mods/allied-intent-xtended/downloads/allied-intent-xtended-20-core-mod-files>
2. Core map files: <https://www.moddb.com/mods/allied-intent-xtended/downloads/aix-2-core-map-files>

If an installer asks for the Battlefield 2 folder, choose `C:\Games\Battlefield 2`, not the OpenBF2 folder.

**Check:** `C:\Games\Battlefield 2\mods` contains an AIX2 folder (normally `aix2`) with a `mod.desc` file and a `Levels` folder with maps in it.

## Step 4: Add the launcher script

1. Get the script from <https://github.com/jooiiee/massive-dangerzone/blob/master/bf2/Launch-BF2.cmd>. To download the script itself and not the web page, use the raw link: <https://raw.githubusercontent.com/jooiiee/massive-dangerzone/master/bf2/Launch-BF2.cmd>
2. Read the script before running it. It should only list the installed mods, remember the last choice in `bf2-last-mod.txt`, and start OpenBF2 with the chosen mod.
3. Save it as `C:\Games\Launch-BF2.cmd`. Make sure it is not saved as `Launch-BF2.cmd.txt`.

**Check:** The first line of the file is script code such as `@echo off`, not HTML.

## Step 5: Create the Start menu shortcut

Run this in PowerShell as the user:

```powershell
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Programs')) 'Battlefield 2.lnk'
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($shortcutPath)
$shortcut.TargetPath = 'C:\Games\Launch-BF2.cmd'
$shortcut.WorkingDirectory = 'C:\Games'
$shortcut.IconLocation = 'C:\Games\Battlefield 2\BF2.exe,0'
$shortcut.Save()
```

If a "Battlefield 2" shortcut already exists there, ask the user before replacing it.

**Check:** Searching for "Battlefield 2" in the Start menu shows the shortcut with the BF2 logo.

## Step 6: Test

1. Open the new Start menu shortcut. A window should list the installed mods, including `bf2` and AIX2.
2. Tell the user what was installed and where, and list anything that did not work.
3. Ask the user before deleting the downloaded files.

## Troubleshooting

| Problem | What to do |
|---|---|
| "No mods found" | Check that the mod folders are in `C:\Games\Battlefield 2\mods` and contain `mod.desc`. |
| The launcher cannot find `BF2.exe` | Check the exact path in Step 2, including nested folders. |
| `bf2` works but AIX2 crashes | AIX2 has known crashes with Battlefield 2 1.50, and an AIX developer made a hotfix. Look for "Fix Crashing Issues with AIX in Battlefield 2 1.5" at <https://www.moddb.com/mods/allied-intent-xtended/articles>. Ask the user before installing it. |
| Cannot join a PunkBuster server | The x64 OpenBF2 client does not support PunkBuster. The x86 client does, but the launcher script uses x64. |
