"""Create the Bunkern Combat-Ops scenario copies in the addon.

- copies the vanilla Combat Ops worlds (binary .ent, extracted to vanilla/worlds/MP) to worlds/BCO/ with new GUIDs
  (only when the copy does not exist yet - the copies are then edited by BCO_EditWorldsPlugin; --reset-worlds
  starts over from vanilla)
- writes the mission headers Missions/BCO_*.conf (always regenerated from the vanilla headers)
GUIDs are stable across runs (guid_registry.json).

usage: python make_scenarios.py [--reset=<Map>|--reset=all]   (reset = start the world copy over from vanilla)
"""
import json, os, re, secrets, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = os.path.join(os.path.dirname(HERE), 'addons', 'BunkernCombatOpsFixes')
VANILLA = os.path.join(HERE, 'vanilla')
REG = os.path.join(HERE, 'guid_registry.json')

PLATFORMS = ['XBOX_ONE', 'XBOX_SERIES', 'PS4', 'PS5', 'HEADLESS']


def meta(cls, guid, path):
    lines = ['MetaFileClass {', f' Name "{{{guid}}}{path}"', ' Configurations {', f'  {cls} PC {{', '  }']
    for p in PLATFORMS:
        lines += [f'  {cls} {p} : PC {{', '  }']
    lines += [' }', '}']
    return '\n'.join(lines) + '\n'


def write(rel, text):
    dst = os.path.join(ADDON, rel)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


reg = json.load(open(REG)) if os.path.exists(REG) else {}


def guid(path):
    if path not in reg:
        reg[path] = secrets.token_hex(8).upper()
    return reg[path]


# map key, vanilla world, vanilla header, title, aliases (alias -> faction key)
SCENARIOS = [
    dict(key='Arland', world='Coop_CombatOps_Arland.ent', header='24_CombatOps.conf',
         name='Bunkern Combat Ops: Arland', aliases=[('OPFOR', 'USSR'), ('PLAYERS', 'US')]),
    # Everon's scenario framework is keyed to FIA (the players' faction in vanilla): resolve FIA to US
    dict(key='Everon', world='Coop_CombatOps_Eden.ent', header='26_CombatOpsEveron.conf',
         name='Bunkern Combat Ops: Everon', aliases=[('OPFOR', 'USSR'), ('PLAYERS', 'US'), ('FIA', 'US')]),
    dict(key='Kolguyev', world='Coop_CombatOps_Cain.ent', header='CombatOpsCain.conf',
         name='Bunkern Combat Ops: Kolguyev', aliases=[('OPFOR', 'USSR'), ('PLAYERS', 'US')],
         # vanilla Kolguyev has FactionManager_USxUSSR: add FIA + CIV (as FactionManager_Editor has them)
         add_factions=[('FIA', '{8053DB656DD18B14}Configs/Factions/FIA.conf', ['m_bIsPlayable 0']),
                       ('CIV', '{3FA20B01D950D31F}Configs/Factions/CIV.conf', [])]),
]

reset = [a.split('=', 1)[1] for a in sys.argv if a.startswith('--reset=')]   # --reset=Everon / --reset=all
for s in SCENARIOS:
    wrel = f'worlds/BCO/BCO_CombatOps_{s["key"]}.ent'
    wguid = guid(wrel)
    dst = os.path.join(ADDON, wrel)
    wdir = os.path.dirname(dst)
    stem = f'BCO_CombatOps_{s["key"]}'
    layers_dir = os.path.join(wdir, stem + '_Layers')
    if 'all' in reset or s['key'] in reset or not os.path.exists(dst):
        os.makedirs(wdir, exist_ok=True)
        # Workbench saves the edited world as text (.ent + layer files) - drop those too
        for f in os.listdir(wdir):
            if f.startswith(stem + '_') and f.endswith('.layer'):
                os.remove(os.path.join(wdir, f))
                print('removed', f)
        if os.path.isdir(layers_dir):
            shutil.rmtree(layers_dir)
            print('removed', layers_dir)
        shutil.copyfile(os.path.join(VANILLA, 'worlds', 'MP', s['world']), dst)
        print('copied world', wrel)
    else:
        # Saving the copied (old binary) world writes the OLD text layout: "Layer default { Index 0 }" in the .ent and
        # <world>_default.layer beside it. Reopening that makes Workbench ask "File data structure of the world is
        # obsolete..." (modal - blocks command-line runs). Convert to the current layout: .ent = SubScene only,
        # entities in <world>_Layers/<layer>.layer.
        ent = open(dst, 'rb').read()
        if ent.startswith(b'SubScene') and b'\nLayer ' in ent:
            os.makedirs(layers_dir, exist_ok=True)
            for f in os.listdir(wdir):
                if f.startswith(stem + '_') and f.endswith('.layer'):
                    shutil.move(os.path.join(wdir, f), os.path.join(layers_dir, f[len(stem) + 1:]))
                    print('moved', f, '->', stem + '_Layers/' + f[len(stem) + 1:])
            text = ent.decode('utf-8')
            text = re.sub(r'\nLayer [^\n]*\{.*?\n\}', '', text, flags=re.S).rstrip() + '\n'
            with open(dst, 'w', encoding='utf-8', newline='\n') as f:
                f.write(text)
            print('converted', wrel, 'to the _Layers layout')

        # factions the faction manager lacks (Kolguyev: US + USSR only). The World Editor API cannot create an array
        # member that inherits a config, so they are added to the saved text layer here.
        layer = os.path.join(layers_dir, 'default.layer')
        if s.get('add_factions') and os.path.exists(layer):
            text = open(layer, encoding='utf-8').read()
            m = re.search(r'^SCR_FactionManager .*?^\}', text, flags=re.S | re.M)
            block = m.group(0)
            fm = block.index('\n Factions {\n')
            end = block.index('\n }\n', fm)          # closing brace of Factions (1-space indent)
            add = ''
            for key, conf, extra in s['add_factions']:
                if conf in block:
                    continue
                cid = guid(f'{wrel}#faction{key}')
                add += f'\n  SCR_Faction "{{{cid}}}" : "{conf}" {{' + ''.join('\n   ' + e for e in extra) + '\n  }'
                print('added faction', key, 'to', wrel)
            if add:
                block = block[:end] + add + block[end:]
                text = text[:m.start()] + block + text[m.end():]
                with open(layer, 'w', encoding='utf-8', newline='\n') as f:
                    f.write(text)
    write(wrel + '.meta', meta('ENTResourceClass', wguid, wrel))

    # mission header = vanilla header with our world, name, author and faction aliases
    mrel = f'Missions/BCO_CombatOps_{s["key"]}.conf'
    mguid = guid(mrel)
    text = open(os.path.join(VANILLA, 'Missions', s['header']), encoding='utf-8').read().replace('\r\n', '\n')
    text = re.sub(r' World "[^"]*"', f' World "{{{wguid}}}{wrel}"', text, count=1)
    text = re.sub(r' m_sName "[^"]*"', f' m_sName "{s["name"]}"', text, count=1)
    text = re.sub(r' m_sAuthor "[^"]*"', ' m_sAuthor "Bohemia Interactive (edited by Bunkern)"', text, count=1)
    text = re.sub(r'\n m_aFactionAliases \{.*?\n \}', '', text, flags=re.S)
    # time/weather = vanilla Kolguyev header (user 2026-10-11): no override flag, random daytime/weather/changes.
    # The start time comes from the world's time/weather component (random 06:00-18:00).
    text = re.sub(r'\n m_(bOverrideScenarioTimeAndWeather|iStartingHours|iStartingMinutes|bRandomStartingDaytime|'
                  r'bRandomStartingWeather|bRandomWeatherChanges) [^\n]*', '', text)
    text = re.sub(r'(\n m_eDefaultGameFlags [^\n]*)', r'\1\n m_bRandomStartingDaytime 1\n m_bRandomStartingWeather 1\n'
                  r' m_bRandomWeatherChanges 1', text, count=1)
    assert 'm_bRandomStartingWeather 1' in text
    block = [' m_aFactionAliases {']
    for a, k in s['aliases']:
        block += [f'  SCR_ScenarioFrameworkFactionAliasConfig "{{{guid(mrel + "#alias" + a)}}}" {{',
                  f'   m_sAlias "{a}"', f'   m_sFactionKey "{k}"', '  }']
    block.append(' }')
    text = text.rstrip()
    assert text.endswith('}')
    text = text[:-1].rstrip('\n') + '\n' + '\n'.join(block) + '\n}\n'
    write(mrel, text)
    write(mrel + '.meta', meta('CONFResourceClass', mguid, mrel))
    print('wrote', mrel, '->', wrel)

# our prefabs (component IDs must match the parents')
PREFABS = {
    # single crate with the full US arsenal (all item types/modes from the US faction catalog) - same setup as the
    # vanilla Kolguyev patrol-base crates; used in the Everon hideouts
    'Prefabs/BCO/BCO_ArsenalCrate_US.et': '''GenericEntity : "{377EB906F591E4BA}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Weapons_US.et" {
 ID "BC0A000000000001"
 components {
  SCR_ArsenalComponent "{589F01C9C8D4A475}" {
   m_eSupportedArsenalItemTypes 2097150
   m_eSupportedArsenalItemModes 254
  }
  UniversalInventoryStorageComponent "{58A17A341AB8F069}" {
   Attributes SCR_ItemAttributeCollection "{58A17A346E386320}" {
    ItemDisplayName SCR_InventoryUIInfo "{58A17A3474A3430E}" {
     Name "#AR-Arsenal_Name"
    }
   }
  }
 }
}
''',
    # deployable respawn tent whose spawn point belongs to US (vanilla only has an FIA one)
    'Prefabs/BCO/BCO_Tent_Deployable_US.et': '''GenericEntity : "{677DDAF7F9AE1765}Prefabs/Items/Equipment/Tents/Tent_Deployable_FIA.et" {
 ID "BC0A000000000002"
 components {
  SCR_RestrictedDeployableSpawnPointComponent "{5EA4A89F0D06E1A8}" {
   m_FactionKey "US"
  }
 }
}
''',
}
for rel, text in PREFABS.items():
    write(rel, text)
    write(rel + '.meta', meta('EntityTemplateResourceClass', guid(rel), rel))
    print('wrote', rel, '{' + guid(rel) + '}')

json.dump(reg, open(REG, 'w'), indent=1, sort_keys=True)
