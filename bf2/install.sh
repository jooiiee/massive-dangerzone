#!/bin/bash
# Battlefield 2 1.5 dedicated Linux server + AIX 2.0 + BF2All64 + ESAI
# Takes the server files out of the published startersclan/docker-bf2 images on Docker Hub:
#   v1.5.3153.0-aix2 and v1.5.3153.0-bf2all64 (https://github.com/startersclan/docker-bf2)
# By installing this server you accept readmes/eula.txt and readmes/pb_eula.txt.
set -Eeuo pipefail

if [ -d /mnt/server ]; then
    TARGET=/mnt/server
elif [ -d /home/container ]; then
    TARGET=/home/container
else
    echo "ERROR: neither /mnt/server nor /home/container exists in the install container." >&2
    exit 1
fi

# Keep a log in the server's files so a failed install can be read in the file browser
exec > >(tee "$TARGET/install.log") 2>&1
trap 'echo "ERROR: install failed at line $LINENO: $BASH_COMMAND"' ERR
echo "Installing into $TARGET (running as uid $(id -u))"
df -h "$TARGET" || true

if ! command -v curl > /dev/null; then
    apt-get update -qq
    apt-get install -y -qq --no-install-recommends ca-certificates curl > /dev/null
fi

# Not /tmp: many daemons mount it as a small tmpfs
WORK="$TARGET/.bf2-install"
rm -rf "$WORK"
mkdir -p "$WORK/root"
trap 'cd /; rm -rf "$WORK"' EXIT
cd "$WORK"

REPO=startersclan/docker-bf2

layer() { # <description> <sha256 of the image layer> <path in the image>...
    local name=$1 sha=$2 try token code
    shift 2
    echo "Downloading $name ..."
    for try in 1 2 3 4 5 6; do # resume where a dropped connection left off
        token=$(curl -fsSL --connect-timeout 30 "https://auth.docker.io/token?service=registry.docker.io&scope=repository:$REPO:pull" \
            | sed -n 's/.*"token":"\([^"]*\)".*/\1/p') || token=""
        code=0
        curl -fsSL --connect-timeout 30 -C - -H "Authorization: Bearer $token" -o layer.tgz \
            "https://registry-1.docker.io/v2/$REPO/blobs/sha256:$sha" || code=$?
        [ "$code" = 0 ] && break
        if [ "$try" = 6 ]; then echo "ERROR: could not download $name from Docker Hub (curl error $code)"; return 1; fi
        echo "Download interrupted, retrying ($try/5) ..."
        sleep 5
    done
    echo "$sha  layer.tgz" | sha256sum -c -
    tar --no-same-owner --wildcards -xzf layer.tgz -C root "$@"
    rm -f layer.tgz
}

layer "Battlefield 2 server (320 MB)" 73534c99b89aafcb69e6be3ea5eb70e52fe810f0bd146c382b992986b1c95dce server/bf2
layer "AIX 2.0 (190 MB)" b51a3737b190b0bb2eb177c5be036e88b47c9d868543cbe39a2642741bca2696 server/bf2/mods/aix2
layer "ESAI bots" 413789108803fab73170370e855a39c09e4ec86f8f0796385cccdcc5b5cd4f30 server/bf2/mods
layer "BF2All64 (230 MB)" 564c3a9cb401a2bc0a91b8cb02868f5c1d102efbb1389eabc6ecfb65c55dfa0d server/bf2/mods/bf2all64
layer "ESAI bots for BF2All64" dc18d671b8da2df75c60a4db0841c40a6e3cc6f6776eef4b5a1c3d02f531d4f3 server/bf2/mods/bf2all64
# libncurses.so.5 and libtinfo.so.5 are needed by the server but missing from current runtime images
layer "system libraries (45 MB)" 58690f9b18fca6469a14da4e212c96849469f9b1be6661d2342a4bf01774aa50 'lib/x86_64-linux-gnu/libncurses.so.5*' 'lib/x86_64-linux-gnu/libtinfo.so.5*'

BF2="$WORK/root/server/bf2"
cp -a root/lib/x86_64-linux-gnu/lib*.so.5* "$BF2/bin/amd-64/"

# BF2All64 ships without server settings or a map list, and does not start without them.
# These are the ones from docker-bf2's bf2all64 example (coop maps).
cat > "$BF2/mods/bf2all64/settings/serversettings.con" << 'CONEOF'
sv.serverName "Default Server Name"
sv.password ""
sv.internet 0
sv.serverIP ""
sv.serverPort 16567
sv.welcomeMessage ""
sv.punkBuster 1
sv.allowFreeCam 1
sv.allowExternalViews 1
sv.allowNoseCam 1
sv.hitIndicator 1
sv.maxPlayers 64
sv.numPlayersNeededToStart 0
sv.notEnoughPlayersRestartDelay 15
sv.startDelay 15
sv.endDelay 15
sv.spawnTime 15
sv.manDownTime 15
sv.endOfRoundDelay 15
sv.ticketRatio 100
sv.roundsPerMap 3
sv.timeLimit 0
sv.scoreLimit 0
sv.soldierFriendlyFire 100
sv.vehicleFriendlyFire 100
sv.soldierSplashFriendlyFire 100
sv.vehicleSplashFriendlyFire 100
sv.tkPunishEnabled 1
sv.tkNumPunishToKick 3
sv.tkPunishByDefault 0
sv.votingEnabled 1
sv.voteTime 90
sv.minPlayersForVoting 2
sv.teamVoteOnly 1
sv.gameSpyPort 29900
sv.allowNATNegotiation 0
sv.interfaceIP ""
sv.autoRecord 0
sv.demoIndexURL http://
sv.demoDownloadURL http://
sv.autoDemoHook "adminutils/demo/rotate_demo.py"
sv.demoQuality 1
sv.adminScript "default"
sv.timeBeforeRestartMap 30
sv.autoBalanceTeam 0
sv.teamRatioPercent 100
sv.coopBotRatio 100
sv.coopBotCount	16
sv.coopBotDifficulty 50
sv.voipEnabled 1
sv.voipQuality 3
sv.voipServerRemote 0
sv.voipServerRemoteIP ""
sv.voipServerPort 55125
sv.voipBFClientPort 55123
sv.voipBFServerPort 55124
sv.voipSharedPassword ""
sv.useGlobalRank 1
sv.useGlobalUnlocks 1
sv.noVehicles 0
sv.sponsorText ""
sv.sponsorLogoURL "https://example.com/bf2logo.png"
sv.communityLogoURL "https://example.com/bf2logo.png"
sv.radioSpamInterval 6
sv.radioMaxSpamFlagCount 6
sv.radioBlockedDurationTime 30
sv.numReservedSlots 0
sv.friendlyFireWithMines 1
CONEOF
cat > "$BF2/mods/bf2all64/settings/maplist.con" << 'CONEOF'
; mods/bf2all64 coop
maplist.append dalian_plant gpm_coop 16
maplist.append dalian_plant gpm_coop 32
maplist.append dalian_plant gpm_coop 64
maplist.append daqing_oilfields gpm_coop 16
maplist.append daqing_oilfields gpm_coop 32
maplist.append daqing_oilfields gpm_coop 64
maplist.append dragon_valley gpm_coop 16
maplist.append dragon_valley gpm_coop 32
maplist.append dragon_valley gpm_coop 64
maplist.append fushe_pass gpm_coop 16
maplist.append fushe_pass gpm_coop 32
maplist.append fushe_pass gpm_coop 64
maplist.append greatwall gpm_coop 16
maplist.append gulf_of_oman gpm_coop 16
maplist.append gulf_of_oman gpm_coop 32
maplist.append gulf_of_oman gpm_coop 64
maplist.append highway_tampa gpm_coop 16
maplist.append highway_tampa gpm_coop 32
maplist.append highway_tampa gpm_coop 64
maplist.append kubra_dam gpm_coop 16
maplist.append kubra_dam gpm_coop 32
maplist.append kubra_dam gpm_coop 64
maplist.append mashtuur_city gpm_coop 16
maplist.append mashtuur_city gpm_coop 32
maplist.append mashtuur_city gpm_coop 64
maplist.append midnight_sun gpm_coop 16
maplist.append midnight_sun gpm_coop 32
maplist.append midnight_sun gpm_coop 64
maplist.append operation_clean_sweep gpm_coop 16
maplist.append operation_clean_sweep gpm_coop 32
maplist.append operation_clean_sweep gpm_coop 64
maplist.append operationharvest gpm_coop 16
maplist.append operationharvest gpm_coop 32
maplist.append operationharvest gpm_coop 64
maplist.append operationroadrage gpm_coop 16
maplist.append operationroadrage gpm_coop 32
maplist.append operationroadrage gpm_coop 64
maplist.append operationsmokescreen gpm_coop 16
maplist.append operationsmokescreen gpm_coop 32
maplist.append road_to_jalalabad gpm_coop 16
maplist.append road_to_jalalabad gpm_coop 32
maplist.append road_to_jalalabad gpm_coop 64
maplist.append sharqi_peninsula gpm_coop 16
maplist.append sharqi_peninsula gpm_coop 32
maplist.append sharqi_peninsula gpm_coop 64
maplist.append songhua_stalemate gpm_coop 16
maplist.append songhua_stalemate gpm_coop 32
maplist.append songhua_stalemate gpm_coop 64
maplist.append strike_at_karkand gpm_coop 16
maplist.append strike_at_karkand gpm_coop 32
maplist.append strike_at_karkand gpm_coop 64
maplist.append taraba_quarry gpm_coop 16
maplist.append taraba_quarry gpm_coop 32
maplist.append wake_island_2007 gpm_coop 16
maplist.append wake_island_2007 gpm_coop 32
maplist.append wake_island_2007 gpm_coop 64
maplist.append zatar_wetlands gpm_coop 16
maplist.append zatar_wetlands gpm_coop 32
maplist.append zatar_wetlands gpm_coop 64
CONEOF

# AIX2 ships with one Conquest map (no bots) and a fixed 32 bots. Use co-op on all of its maps,
# and take the number and skill of the bots from serversettings.con (COOP_BOT_* in the panel).
mkdir -p stock/settings stock/ai
cp "$BF2/mods/aix2/settings/maplist.con" stock/settings/
cp "$BF2/mods/aix2/ai/aidefault.ai" stock/ai/
cat > "$BF2/mods/aix2/settings/maplist.con" << 'CONEOF'
maplist.append zatar_wetlands_ii gpm_coop 64
maplist.append aix_archipelago gpm_coop 64
maplist.append aix_damocles gpm_coop 64
maplist.append aix_greasy_mullet gpm_coop 64
maplist.append aix_hammer_down gpm_coop 64
maplist.append aix_operation_static gpm_coop 32
maplist.append aix_refinery gpm_coop 64
maplist.append aix_runningman gpm_coop 64
maplist.append aix_trident gpm_coop 64
maplist.append aix_wake_island_2007 gpm_coop 64
maplist.append city_district gpm_coop 32
maplist.append dalian_plant gpm_coop 64
maplist.append daqing_dawn gpm_coop 64
maplist.append dragon_valley gpm_coop 64
maplist.append dragon_valley_moon gpm_coop 64
maplist.append falklands gpm_coop 64
maplist.append gulf_of_oman gpm_coop 64
maplist.append karkand_stormfront gpm_coop 64
maplist.append processing_plant gpm_coop 64
maplist.append sharqi_peninsula gpm_coop 64
maplist.append the_push_day gpm_coop 64
maplist.append urban_jungle gpm_coop 64
maplist.append wake_twilight gpm_coop 64
maplist.append zzz_easter_island gpm_coop 64
CONEOF
sed -i 's/^aiSettings.overrideMenuSettings 1/aiSettings.overrideMenuSettings 0/' "$BF2/mods/aix2/ai/aidefault.ai"

# AIX2 server hotfix 2.0c by Ti_GER arn354: stops server crashes with BF2 1.50 (ammo settings of
# nine guns on eight aircraft, mortar disabled). Unmodified files, embedded so nothing more is downloaded.
echo "Installing AIX2 hotfix 2.0c ..."
base64 -d > "$BF2/mods/aix2/python/game/__init__.py" << 'B64EOF'
aW1wb3J0IG9ianR3ZWFrZXIKCm9ianR3ZWFrZXIuaW5pdCgpCgo=
B64EOF
base64 -d > "$BF2/mods/aix2/python/game/objtweaker.pyc" << 'B64EOF'
O/INCqHVo0pjAAAAAAAAAAABAAAAQAAAAHM3AAAAZAAAWgAAZAEAawEAWgEAZAEAawIAWgIAZAIAhAAAWgMAZAMAhAAAWgQAZAQA
hAAAWgUAZAEAUygFAAAAc58BAAAKCU9iamVjdFR3ZWFrZXIKCT09PT09PT09PT09PT0KCQoJVGhpcyBweXRob24gc2NyaXB0IHR3
ZWFrcyBvYmplY3R0ZW1wbGF0ZXMgb24gdGhlIGZseS4KCgk9PT09PSBIaXN0b3J5ID09PT09IAoJdjEuMyAtIDA2LzA5LzIwMDk6
CglDb3JyZWN0ZWQgQUlYX1lhazM4LCBCbGl6emFyZCAoZmluYWxseSkKCQoJdjEuMiAtIDA2LzA5LzIwMDk6CglDb3JyZWN0ZWQg
QUlYX0FINjRndW5zaGlwCgkKCXYxLjEgLSAwNC8wOS8yMDA5OgoJQWRkZWQgZGlzYWJsaW5nIG9mIE1vcnRhcgoJQ29ycmVjdGVk
IEFJWF9ZYWszOCAmIEJsaXp6YXJkCgkKCXYxLjAgLSAyOS8wOC8yMDA5OgoJSW5pdGlhbCB2ZXJzaW9uCgoJQ29weXJpZ2h0IChj
KTIwMDkgaHR0cDovL3d3dy50aWdlcmNhZ2UuZGUKCUF1dGhvcjogYXJuMzU0QHRpZ2VyY2FnZS5kZQoJTmMAAAAAAAAAAAIAAABD
AAAAcxEAAAB0AABpAQB0AgCDAQABZAAAUygBAAAATigDAAAAcwQAAABob3N0cxkAAAByZWdpc3RlckdhbWVTdGF0dXNIYW5kbGVy
cxMAAABvbkdhbWVTdGF0dXNDaGFuZ2VkKAAAAAAoAAAAACgAAAAAcxkAAABDOlxfY29tcGlsZVxvYmp0d2Vha2VyLnB5cwQAAABp
bml0HQAAAHMCAAAAAAFjAQAAAAEAAAADAAAAQwAAAHM8AAAAfAAAR0h8AABkAQBqAgBwCgABfAAAZAIAagIAbxkAAXkLAHQBAIMA
AAFXcTgAAQEBcTgAWG4BAAFkAABTKAMAAABOaQAAAABpAQAAACgCAAAAcwYAAABzdGF0dXNzBwAAAHR3ZWFrZXIoAQAAAHMGAAAA
c3RhdHVzKAAAAAAoAAAAAHMZAAAAQzpcX2NvbXBpbGVcb2JqdHdlYWtlci5weXMTAAAAb25HYW1lU3RhdHVzQ2hhbmdlZCEAAABz
DAAAAAABBQEaAQMBCwEDAWMAAAAAAAAAAAIAAABDAAAAcxEAAAB0AABpAQBkAQCDAQABZAAAUygCAAAATnMbAwAACk9iamVjdFRl
bXBsYXRlLmFjdGl2ZSBBSVhfQTEwYl9DYW5ub25zCk9iamVjdFRlbXBsYXRlLmFtbW8ubWFnU2l6ZSAxMDAwCk9iamVjdFRlbXBs
YXRlLmFjdGl2ZSBBSVhfQTEwX0Nhbm5vbnMKT2JqZWN0VGVtcGxhdGUuYW1tby5tYWdTaXplIDEwMDAKT2JqZWN0VGVtcGxhdGUu
YWN0aXZlIEFIRV9BSDFYX0d1bgpPYmplY3RUZW1wbGF0ZS5hbW1vLm1hZ1NpemUgMTAwMApPYmplY3RUZW1wbGF0ZS5hY3RpdmUg
QUlYX0FINjRfQ2Fubm9uCk9iamVjdFRlbXBsYXRlLmFtbW8ubWFnU2l6ZSAxMDAwCk9iamVjdFRlbXBsYXRlLmFjdGl2ZSBBSVhf
QUg2NGd1bnNoaXBfUGlsb3RHdW4KT2JqZWN0VGVtcGxhdGUuYW1tby5tYWdTaXplIDEwMDAKT2JqZWN0VGVtcGxhdGUuYWN0aXZl
IEFJWF9BSDY0Z3Vuc2hpcF9DYW5ub24KT2JqZWN0VGVtcGxhdGUuYW1tby5tYWdTaXplIDEwMDAKT2JqZWN0VGVtcGxhdGUuYWN0
aXZlIEFJWF9Sb29pdmFsa19DYW5ub24KT2JqZWN0VGVtcGxhdGUuYW1tby5tYWdTaXplIDEwMDAKT2JqZWN0VGVtcGxhdGUuYWN0
aXZlIEFJWF9ZYWszOF9DYW5ub25zCk9iamVjdFRlbXBsYXRlLmFtbW8ubWFnU2l6ZSAxMDAwCk9iamVjdFRlbXBsYXRlLmFjdGl2
ZSBCbGl6emFyZF9DYW5ub25zCk9iamVjdFRlbXBsYXRlLmFtbW8ubWFnU2l6ZSAxMDAwCk9iamVjdFRlbXBsYXRlLmFjdGl2ZSBN
b3J0YXJfZGVwbG95YWJsZQpPYmplY3RUZW1wbGF0ZS5hbW1vLm5yT2ZNYWdzIDEKT2JqZWN0VGVtcGxhdGUuYW1tby5tYWdTaXpl
IDAKT2JqZWN0VGVtcGxhdGUuYW1tby5hdXRvUmVsb2FkIDAKKAIAAABzBAAAAGhvc3RzCwAAAHJjb25faW52b2tlKAAAAAAoAAAA
ACgAAAAAcxkAAABDOlxfY29tcGlsZVxvYmp0d2Vha2VyLnB5cwcAAAB0d2Vha2VyKgAAAHMCAAAAAAEoBgAAAHMHAAAAX19kb2Nf
X3MEAAAAaG9zdHMDAAAAYmYycwQAAABpbml0cxMAAABvbkdhbWVTdGF0dXNDaGFuZ2VkcwcAAAB0d2Vha2VyKAUAAABzEwAAAG9u
R2FtZVN0YXR1c0NoYW5nZWRzAwAAAGJmMnMEAAAAaG9zdHMEAAAAaW5pdHMHAAAAdHdlYWtlcigAAAAAKAAAAABzGQAAAEM6XF9j
b21waWxlXG9ianR3ZWFrZXIucHlzAQAAAD8YAAAAcwoAAAAGAgkBCQIJBAkJ
B64EOF
sha256sum -c - << SHAEOF
41d990012931082081d19ab9c7bc2011c2bebb40c93d468e918d2d047fd946dc  $BF2/mods/aix2/python/game/__init__.py
82de3571e1904dedbbe59d855d4189f4509aa80a3556588c915db766d4d1d30f  $BF2/mods/aix2/python/game/objtweaker.pyc
SHAEOF

# Do not write (possibly GB-sized) core dumps into the server's disk quota
sed -i 's/^ulimit -c unlimited/# ulimit -c unlimited/' "$BF2/start.sh"
chmod +x "$BF2/start.sh" "$BF2/bin/amd-64/bf2" "$BF2/bin/ia-32/bf2"

# Move into place, keeping the user's settings and any other mods on a reinstall
mkdir -p "$TARGET/mods"
for m in $(ls "$BF2/mods"); do
    for f in settings/serversettings.con settings/maplist.con settings/reservedslots.con ai/aidefault.ai; do
        # a stub the panel wrote after a failed install is not worth keeping
        min=1; [ "$f" = settings/serversettings.con ] && min=20
        # nor are AIX2's original files, which an earlier version of this egg installed
        if [ "$m" = aix2 ] && [ -f "stock/$f" ] && cmp -s "stock/$f" "$TARGET/mods/$m/$f"; then continue; fi
        if [ -f "$TARGET/mods/$m/$f" ] && [ "$(grep -c . "$TARGET/mods/$m/$f" || true)" -ge "$min" ]; then
            echo "Keeping existing mods/$m/$f"
            cp -f "$TARGET/mods/$m/$f" "$BF2/mods/$m/$f"
        fi
    done
    rm -rf "$TARGET/mods/$m"
    mv "$BF2/mods/$m" "$TARGET/mods/$m"
done
rmdir "$BF2/mods"
for p in "$BF2"/*; do
    rm -rf "$TARGET/$(basename "$p")"
    mv "$p" "$TARGET/"
done
rm -rf "$TARGET/pb" # link recreated by start.sh

echo "-----------------------------------------"
echo "Installation completed. Mods installed:"
ls "$TARGET/mods"
ls -la "$TARGET/start.sh"
echo "-----------------------------------------"
