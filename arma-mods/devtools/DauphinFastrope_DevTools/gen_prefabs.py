"""Writes the DauphinFastrope prefabs (rope props and the TDP_Dauphin_base override) from the positions below.

usage: python gen_prefabs.py <addon dir>

All positions are in helicopter space (x right, y up, z forward, metres from the Dauphin's origin).
"""
import os, sys

ADDON = sys.argv[1]

# rope anchors: under the outer tip of each roof-edge pylon (the two pylons are not exact mirror images)
PYLON = {'R': (1.342, 0.224, 2.05), 'L': (-1.344, 0.223, 2.053)}  # user-marked (2026-10-10, two views per side)
# Fastrope prompts: middle of each door opening, upper part - the doors' own Close / Get out points sit at handle
# height (y -0.45..-0.5) and win when the prompts are near them (user: no Fastrope prompt at the rear door)
FRONT_DOOR = (1.0, -0.1, 2.95)        # Fastrope prompt, front (sliding) cabin door
REAR_DOOR = (1.0, -0.1, 1.85)         # Fastrope prompt, rear cabin door
DEPLOY = (0.85, 0.05, 3.4)            # Deploy Ropes, forward top corner inside the front cabin door
FRIES = (-0.105, 0.165, 3.95)        # Prepare / Cut / Retract FRIES, on the overhead switch panel
ROPE_TOP = 4.1317                     # Fastroping's rope: top 4.13 m above the prop's origin

ROPE_PARENT = '{CCCEDBEC2D04349D}PrefabsEditable/Auto/Structures/Signs/Forest/FastropeItem.et'
ROPES = {  # side: (GUID, entity ID, rear context ID, rear point ID)
    'R': ('5D3A8E61C04F92B7', '6F2A1D0C5B3E4A71', '6F2A1D0C5B3E4A81', '6F2A1D0C5B3E4A82'),
    'L': ('5D3A8E61C04F92B8', '6F2A1D0C5B3E4A72', '6F2A1D0C5B3E4A83', '6F2A1D0C5B3E4A84'),
}


def fmt(v):
    return ' '.join('%g' % round(c, 4) for c in v)


def mirror(v, side):
    return (v[0] if side == 'R' else -v[0], v[1], v[2])


def rope_origin(side):
    p = PYLON[side]
    return (p[0], p[1] - ROPE_TOP, p[2])


def rel(point, side):
    o = rope_origin(side)
    p = mirror(point, side)
    return tuple(a - b for a, b in zip(p, o))


META = '''MetaFileClass {
 Name "{%s}%s"
 Configurations {
  EntityTemplateResourceClass PC {
  }
  EntityTemplateResourceClass XBOX_ONE : PC {
  }
  EntityTemplateResourceClass XBOX_SERIES : PC {
  }
  EntityTemplateResourceClass PS4 : PC {
  }
  EntityTemplateResourceClass PS5 : PC {
  }
  EntityTemplateResourceClass HEADLESS : PC {
  }
 }
}'''


def write(rel_path, text, guid=None):
    path = os.path.join(ADDON, rel_path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', newline='\n').write(text)
    if guid:
        open(path + '.meta', 'w', newline='\n').write(META % (guid, rel_path))
    print('wrote', rel_path)


def rope_path(side):
    return 'Prefabs/Props/TDPFR/TDPFR_Fastrope_Dauphin_%s.et' % side


for side, (guid, ent_id, ctx_id, pt_id) in ROPES.items():
    write(rope_path(side), f'''SCR_DestructibleEntity : "{ROPE_PARENT}" {{
 ID "{ent_id}"
 components {{
  ActionsManagerComponent "{{66903B1A1A924B7A}}" {{
   ActionContexts {{
    UserActionContext "{{66903B1A1B8F0F4C}}" {{
     Position PointInfo "{{66903B1A63A3985B}}" {{
      Offset {fmt(rel(FRONT_DOOR, side))}
     }}
    }}
    UserActionContext "{{{ctx_id}}}" {{
     UIInfo SCR_ActionUIInfo "{{{pt_id[:-1]}9}}" {{
      Name "Fastrope"
     }}
     ContextName "fastrope_rear"
     Position PointInfo "{{{pt_id}}}" {{
      Offset {fmt(rel(REAR_DOOR, side))}
     }}
     Radius 0.3
     FilterActionsUsingCache 1
     LineOfSightCheck 1
    }}
   }}
   additionalActions {{
    SCR_Fastrope "{{66903B1A11A3EC71}}" {{
     ParentContextList {{
      "fastrope" "fastrope_rear"
     }}
    }}
   }}
  }}
 }}
}}
''', guid)

write('Prefabs/Vehicles/Helicopters/TDP_Dauphin/TDP_Dauphin_base.et', f'''Vehicle : "{{D03C0F6044DB5208}}Prefabs/Vehicles/Helicopters/UH1H/UH1H_base.et" {{
 ID "6A897C001851F1AD"
 components {{
  TDPFR_GroundFixComponent "{{7D9F000000000001}}" {{
  }}
  SlotManagerComponent "{{55BCE45E438E4CFF}}" {{
   Slots {{
    RegisteringComponentSlotInfo fastropeR {{
     Offset {fmt(rope_origin('R'))}
     Prefab "{{{ROPES['R'][0]}}}{rope_path('R')}"
    }}
    RegisteringComponentSlotInfo fastropeL {{
     Offset {fmt(rope_origin('L'))}
     Prefab "{{{ROPES['L'][0]}}}{rope_path('L')}"
    }}
   }}
  }}
  ActionsManagerComponent "{{C97BE5489221AE18}}" {{
   ActionContexts {{
    UserActionContext "{{668D74EEABA86885}}" {{
     Position PointInfo "{{668D74EEA7197E31}}" {{
      Offset {fmt(mirror(DEPLOY, 'L'))}
     }}
    }}
    UserActionContext "{{668D74EE9416719B}}" {{
     Position PointInfo "{{668D74EE941671C1}}" {{
      Offset {fmt(DEPLOY)}
     }}
    }}
    UserActionContext "{{668F40346829E055}}" {{
     Position PointInfo "{{668F40346771DEC0}}" {{
      Offset {fmt(FRIES)}
     }}
    }}
   }}
   additionalActions {{
    ICR_DeployRopes "{{668F40347C0589BB}}" {{
     ParentContextList {{
      "fastropel" "fastroper"
     }}
    }}
   }}
  }}
 }}
}}
''')
