@echo off
setlocal EnableDelayedExpansion
title Battlefield 2 Launcher

set "GAME_DIR=C:\Games\Battlefield 2"
set "GAME_EXE=C:\OpenBF2\openbf2-windows\x64\BF2.exe"
set "GAME_ARGS=+fullscreen 1"
set "LAST_FILE=%~dp0bf2-last-mod.txt"

cd /d "%GAME_DIR%" || goto :fail
if not exist "%GAME_EXE%" (
    echo Game not found: "%GAME_EXE%"
    goto :fail
)

rem Read the mod used last time
set "LAST="
if exist "%LAST_FILE%" set /p "LAST=" < "%LAST_FILE%"

rem List every folder in mods that contains a mod.desc
set "COUNT=0"
set "DEFAULT=1"
for /d %%D in (mods\*) do if exist "%%D\mod.desc" (
    set /a COUNT+=1
    set "MOD!COUNT!=%%~nxD"
    if /i "%%~nxD"=="!LAST!" set "DEFAULT=!COUNT!"
)
if %COUNT%==0 (
    echo No mods found in "%GAME_DIR%\mods"
    goto :fail
)

echo.
echo  Battlefield 2 - select a mod
echo.
for /l %%I in (1,1,%COUNT%) do (
    if %%I==%DEFAULT% (echo  ^> %%I. !MOD%%I!) else (echo    %%I. !MOD%%I!)
)
echo.

:ask
set "CHOICE="
set /p "CHOICE=Number, or Enter for !MOD%DEFAULT%!: "
if not defined CHOICE set "CHOICE=%DEFAULT%"
set "MOD="
for /l %%I in (1,1,%COUNT%) do if "!CHOICE!"=="%%I" set "MOD=!MOD%%I!"
if not defined MOD (
    echo Please enter a number from 1 to %COUNT%.
    goto :ask
)

>"%LAST_FILE%" echo(!MOD!
echo Starting !MOD!...
start "" "%GAME_EXE%" +modPath "mods/!MOD!" %GAME_ARGS%
exit /b 0

:fail
echo.
pause
exit /b 1
