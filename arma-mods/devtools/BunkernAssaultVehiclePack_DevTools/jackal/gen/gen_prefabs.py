"""Writes the Jackal prefab/config templates into gen/templates from blender/jackal_info.json.
All positions live here (or in prep_jackal.py) so a placement tweak is: edit -> run this -> gen.py -> validate.

usage: python -I gen_prefabs.py   (then: python -I gen.py templates <addon> guids.tsv)

Pinned component ids of our own components follow {4A4B0000000000xx} ('JK').
Coordinates in the templates are Enfusion model space (x right, y up, z forward).
"""
import re, json, math, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
INFO = json.load(open(os.path.join(HERE, '..', 'blender', 'jackal_info.json')))
TPL = os.path.join(HERE, 'templates')
P = INFO['points']
C = INFO['config']

VEH = 'Prefabs/Vehicles/Wheeled/Jackal/'
ASSET = 'Assets/Vehicles/Wheeled/Jackal/'
US_RIFLEMAN = '{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et'

# ---------------------------------------------------------------- tunables (Enfusion coords)
# seat points for the generic UAZ seat poses: vanilla UAZ469 has its steering wheel 0.4955 m above and 0.3435 m ahead
# of driver_idle (probe); the Jackal wheel centre is (0.29, 1.64, 1.944) -> driver (0.29, 1.144, 1.60). The first
# build (cushion height 1.30) sat the driver too high and leaning back (dev server, 2026-10-10).
SEAT_DRIVER = [0.29, 1.144, 1.60]
# rear seats: same relation to the cushion as the corrected front seats (0.2 m below the cushion top, 0.1 m ahead of
# the cushion centre); rear cushions: top 1.348, centre z -0.855
SEAT_REAR_L = [-0.231, 1.348, -0.75]   # +0.2: the UAZ passenger poses sit 0.2 m higher than the front ones
SEAT_REAR_R = [0.3855, 1.348, -0.75]   # (UAZ passengerL_idle y 1.1 vs driver_idle 0.9; at 1.148 the eyes were at floor level)
RING = C['ring_pivot']
PINTLE = C['pintle_base']
MASS = 5200                        # Jackal 2 GVW ~6.6 t; lighter for game handling
# G7 (user DEV 2026-10-14: "Jackal needs more torque for climbing steep hills"): engine 150 kW / 600 Nm -> 220 kW / 1100 Nm
# (the real Jackal 2's Cummins 6.7 l: ~220 kW, ~1100 Nm), clutch 650 -> 1200 Nm so it does not slip (template below)
WHEEL_RADIUS = INFO['models']['wheel']['radius']
# trunk (user): plenty of ammo for the variant's gun + two wrenches. MultiSlots on the trunk storage; the vehicle
# InitialInventoryItems list spawns nothing (CLAUDE.md, tested on the S105)
TRUNK_COMMON = [('Wrench', 'Prefabs/Items/Equipment/Kits/RepairKit_01/RepairKit_01_wrench.et', 2),
                ('Bandages', 'Prefabs/Items/Medicine/FieldDressing_01/FieldDressing_US_01.et', 4)]
TRUNK_M249 = [('BoxesM249', 'Prefabs/Weapons/Magazines/Box_556x45_M249_200rnd_4Ball_1Tracer.et', 12)]  # 2400 rds
TRUNK_MK19 = [('BoxesMk19', 'Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et', 12)]                              # 384 grenades


def multislots(items):
    """MultiSlots block for SCR_UniversalInventoryStorageComponent: one configuration per item type."""
    out = ['   MultiSlots {']
    for i, (name, prefab, n) in enumerate(items):
        out += ['    MultiSlotConfiguration "{4A4B0000000010%02d}" {' % (i + 1),
                '     SlotTemplate InventoryStorageSlot %s {' % name,
                '      Prefab "{{ref:%s}}"' % prefab,
                '     }',
                '     NumSlots %d' % n,
                '    }']
    return '\n'.join(out + ['   }']) + '\n'


def v(p):
    return '%g %g %g' % tuple(p)


def add(p, d):
    return [round(a + b, 4) for a, b in zip(p, d)]


CATALOG_TPL = os.path.join(HERE, 'templates_catalog')   # pack: catalog overrides are merged by ../../pack/build.py


def write(rel, text):
    if rel.startswith('Configs/EntityCatalog/'):
        path = os.path.join(CATALOG_TPL, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, 'w', encoding='utf-8', newline='\n').write(text.lstrip('\n'))
        print('catalog part', rel)
        return
    path = os.path.join(TPL, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8', newline='\n').write(text.lstrip('\n'))
    print('template', rel)


# ---------------------------------------------------------------- simple slot visuals
for name, model in (('Jackal_Ring', 'Jackal_Ring'), ('Jackal_PintleYoke', 'Jackal_PintleYoke'),
                    ('Jackal_PintleSwivel', 'Jackal_PintleSwivel'), ('Jackal_CompassCard', 'Jackal_CompassCard')):
    write(VEH + 'VehParts/%s.et' % name, '''
GenericEntity {
 ID "{{{id}}}"
 components {
  MeshObject "{{{id}}}" {
   Object "{{ref:%s%s.xob}}"
  }
  Hierarchy "{{{id}}}" {
  }
 }
}
''' % (ASSET, model))

# ---------------------------------------------------------------- dash compass (copy of the A-29 standby compass)
# User 2026-10-12: compass on the bracket plate on the windscreen frame (centre line, in front of the driver; plate rear
# face at z 2.244, 4.5 x 16 cm, found with blender/find_parts.py + view_marker.py). Housing cup + lubber mark, card in a
# slot turned by JMK_CompassComponent (A-29 heading maths). Models: blender/make_compass.py; texture:
# tools/make_compass_texture.py (the A-29 card).
COMPASS_POS = [0.004, 1.89, 2.244 - 0.035]   # card centre; the cup back (0.035 behind the card) rests on the plate
COMPASS_YAW = -24                             # turned towards the driver (x 0.29, 0.64 m behind the plate)
# E11 (user DEV 2026-10-13): remove-casualty prompts - the vanilla seat configs carry an interior and an exterior
# SCR_RemoveCasualtyUserAction without contexts; like the UAZ, each seat points them at its own get-in contexts
write(VEH + 'VehParts/Jackal_Compass.et', """
GenericEntity {
 ID "{{{id}}}"
 components {
  MeshObject "{{{id}}}" {
   Object "{{ref:%(asset)sJackal_CompassHousing.xob}}"
  }
  Hierarchy "{{{id}}}" {
  }
  SlotManagerComponent "{4A4B000000000902}" {
   Slots {
    EntitySlotInfo Card {
     Prefab "{{ref:%(veh)sVehParts/Jackal_CompassCard.et}}"
    }
   }
  }
  JMK_CompassComponent "{4A4B000000000901}" {
  }
 }
}
""" % {'asset': ASSET, 'veh': VEH})

# ---------------------------------------------------------------- wheel (vanilla M998 wheel logic, our mesh)
write(VEH + 'VehParts/Jackal_Wheel.et', '''
GenericEntity : "{{ref:Prefabs/Vehicles/Wheeled/M998/VehParts/Wheels/M998_wheel_01.et}}" {
 ID "4B42E71698F5739C"
 components {
  MeshObject "{4B42E716914465B9}" {
   Object "{{ref:%sJackal_Wheel.xob}}"
  }
 }
}
''' % ASSET)

# ---------------------------------------------------------------- M249 for a vehicle pintle (vanilla MG_PKM_mounted pattern)
write('Prefabs/Weapons/MachineGuns/M249/JMK_MG_M249_Mounted.et', '''
GenericEntity : "{{ref:Prefabs/Weapons/MachineGuns/M249/MG_M249.et}}" {
 ID "CFBAA4B725411E45"
 components {
  WeaponComponent "{CFBAA4B706BA66E8}" {
   components {
    MuzzleComponent "{50F64C4591CD7AA6}" {
     WeaponAimModifiers {
      SCR_RecoilForceAimModifier "{4A4B000000000101}" : "{{ref:Prefabs/Weapons/Core/Configs/AimModifiers/RecoilForceAimModifier_MountedPKM.conf}}" {
      }
     }
     ReloadDuration 7.5
    }
   }
   WeaponSlotType "hmg"
  }
  RplComponent "{E052E71DCB007AF2}" {
   "Parent Node From Parent Entity" 1
  }
 }
}
''')

# ---------------------------------------------------------------- Mk19 for the UAZ-style pintle
# The mod's HGL_Mk19_launcher (Mk19 Vehicle Mounted on M1025 v1.0.2) adds its WeaponSoundComponent under a NEW id on top
# of the inherited M2 one: "WeaponSoundComponent cannot be combined with component WeaponSoundComponent", the weapon
# entity is not created and the pintle stays empty (dev server + local test 2026-10-10). This is the mod's prefab
# re-made on the vanilla M2 pintle with the sounds in the inherited component {5A8685198A9AEEDD}. The weapon keeps its
# own TurretComponent (with it disabled the Mk19 attached but did not fire, local test 2026-10-10).
# Turret sights: the mod adds a (disabled) SightsComponent to the weapon's TurretComponent (eye + 0.034, per-range
# WeaponPositions up to 0.5 m above the sight slider). The vehicle ADS camera takes the turret's sights first, so it ended
# inside the gun pointing up (black ADS view, 2026-10-11 tests). Removed: like the vanilla M2 on the M1025, the ADS
# camera now comes from the weapon's own sights + the (empty) CameraAdsAttachment. -> Still black (tests 2026-10-11,
# while the M249 on the 6T5 pintle - turret SightsComponent - aims fine with the same test). Now a plain, ENABLED
# turret SightsComponent (eye 0.2 behind the rear sight, no per-range WeaponPositions, no zeroing) like the 6T5 has.
# ROOT CAUSE (2026-10-11): the M2 parent's weapon animation graph (M2HB_tripod.agr) animates the M2 sight bones by name
# - the Mk19 model reuses w_sight / w_sight_slider, so they got flipped like the M2's leaf sight and every sight point
# hung on them (eye, rear) ended inside the gun pointing up. All sight points now hang on w_turret_vertical (pitch
# bone, not touched by the M2 graph) with the same model positions: eye (0 0.1172 -0.539), rear (0 0.1172 -0.339),
# front (0 0.118 0.1058) relative to w_turret_vertical; all raised 0.03 so the view clears the top cover (the M2 graph
# folds the Mk19's leaf sight, so there is no leaf to look through).
# Zeroing: the mod's FrontSightGLZeroingGenerator (marks 0.30 / 0.39 m above the rear-sight slider for 300 / 800 m)
# tilted the ADS camera ~60 deg up into the gun - black screen when aiming (user video, 2026-10-11). Removed: plain
# sight line like the first beta (no zeroing in the M2 parent chain). Proper range zeroing = FIXLIST item.
# Sights (user: the ADS view did not line up): the mod hangs the ADS camera on the rear-sight leaf (w_sight_slider) and
# puts the eye 4 cm above the rear->front sight line. Mk19.xob bones (model space, before the 1.3 scale): w_sight_slider
# (0, 0.366, -0.407), eye (0, 0.375, -0.593), barrel_chamber (0, 0.237, 0.070). Now like the vanilla M1025 M2: empty
# CameraAdsAttachment, eye on the sight line 0.2 behind the rear sight (vanilla M2: 0.25 behind w_sight).
# Fire mode: the mod's override of {B80A64F4A8EF8333} without the FireMode_Auto.conf parent showed as "Single" in the
# beta HUD; it now names the vanilla auto fire-mode config like the M2 pintle does (325 rounds/min).
# No "MuzzleType UGLMuzzle" (the mod sets it): that is the vanilla underbarrel muzzle, where the 1-round magazine IS the
# grenade; with the 32-round belt box the Mk19 never fired (dev server + local test 2026-10-10). The M2's box-fed muzzle
# type is kept.
# Model, ammo box, grenade and magazine well still come from the mod (dependency).
# A/B 2026-10-11 (Mk19 ADS black since our own box): True = the mod's Box_40x46 (cannot fire - ADS check only)
MK19_ADS_AB_MOD_BOX = False   # A/B result: black with the mod box too - not the cause
# D11 (DEV test 2026-10-12: the box did not move with the gun): the box hangs on w_turret_vertical (the gun's pitch bone,
# model (0.0008 0.2533 -0.0685) x weapon scale 1.3), offset = the old root offset (-0.3007 0.1174 0.0464) minus that
# bone's scaled position -> same spot at zero elevation; the vanilla M2 pintle hangs its box on slot_ammoBox likewise.
MK19_BOX_TPL = ('{680159A13194C1A5}Prefabs/Weapons/Magazines/Box_40x46.et' if MK19_ADS_AB_MOD_BOX
                else '{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}')
# E12 (user 2026-10-14: "use the 222 iron sight, single sight mode, borrow its sight model (copy), hide the leaf sight"):
# - the leaf sight's own material Mk_19_Sight -> Default_Transparent (MeshObject Materials below)
# - front sight post = copy of the Sd.Kfz. 222 one (jackal/blender/build_mk19_frontsight.py), a model prop in a slot on
#   w_turret_vertical, standing on the receiver front like the real Mk19's front sight
# - sight line eye -> post tip, zeroed 150 m (M430 table: 1.94 m drop at 148 m, bore 0.164 below the line -> 0.81 deg):
#   eye 0 0.150 -0.539, rear point 0 0.1472 -0.339, front point = post tip 0 0.1407 0.1185 (pivot space)
write('Prefabs/Weapons/HeavyWeapons/JMK_Mk19_FrontSight.et', """
GenericEntity {
 ID "{{{id}}}"
 components {
  MeshObject "{{{id}}}" {
   Object "{{ref:Assets/Weapons/JMK/JMK_Mk19_FrontSight.xob}}"
  }
  Hierarchy "{{{id}}}" {
  }
 }
}
""")

# E9 fold (user 2026-10-14: "fold the sight down, it's very far from correctly zeroed"): the Mk19 model's bind pose has the
# leaf sight UP and the M2 graph folded it only while it ran. A proc anim holds it folded on every gun, manned or not: an
# exact copy of the vanilla anims/proc/turret.pap (+ .siga, kept in ../proc) whose input signals are renamed to names nobody
# sets, so its default inputs act as constants: Traverse 0 (on w_sight_slider = identity), Elevation +90 (on w_sight =
# the leaf turned back flat, the same rotation the M2 graph's folded pose gave: bone y -> -z). The graph's own sight pose
# stays unbound (SightElevation -> unused signal) so the two do not add up.
LEAF_SIGA = 'Assets/Weapons/JMK/JMK_Mk19_LeafFold.siga'
LEAF_PAP = 'Assets/Weapons/JMK/JMK_Mk19_LeafFold.pap'
_siga = open(os.path.join(HERE, '..', 'proc', 'vanilla_turret.siga'), encoding='utf-8').read()
_siga = _siga.replace('"AimTurnTurret"', '"JMK_Mk19LeafFoldTraverse"').replace('"AimElevationTurret"', '"JMK_Mk19LeafFoldElevation"')
assert 'JMK_Mk19LeafFoldElevation' in _siga
write(LEAF_SIGA, _siga)
_pap = open(os.path.join(HERE, '..', 'proc', 'vanilla_turret.pap'), encoding='utf-8').read()
_pap = _pap.replace('res "{8A2A79C52997F54F}anims/proc/turret.siga"', 'res "{{ref:%s}}"' % LEAF_SIGA)
_pap = re.sub(r'inputvalues \{\s*0 0\s*\}', 'inputvalues {\n    0 90\n   }', _pap)
_pap = re.sub(r'inputvaluesmin \{\s*-180 -45\s*\}', 'inputvaluesmin {\n    -180 -180\n   }', _pap)
_pap = re.sub(r'inputvaluesmax \{\s*180 45\s*\}', 'inputvaluesmax {\n    180 180\n   }', _pap)
assert '0 90' in _pap and '{{ref:' in _pap and '-180 -180' in _pap
write(LEAF_PAP, _pap)

# E3 (user DEV 2026-10-13/14): the closed can sat ~6.5 cm low, 2 cm forward and 2 cm outward in the gun's can cradle
# (close-ups -favtest=mk19can) -> MagazinePosition offset moved (old: -0.3017 -0.2119 0.1355).
# E9 (user: an occasional 'ranging sight'): the Mk19 model's folding leaf sight hangs on the M2's w_sight/w_sight_slider
# bones and the inherited M2 graph unfolds it when SightElevation >= 0.1 (seen raised on an unmanned gun). SightElevation
# is bound to a signal nobody sets, so it stays 0 = folded.
write('Prefabs/Weapons/HeavyWeapons/JMK_HGL_Mk19_Pintle.et', r'''
GenericEntity : "{9CF19D872D4D1C00}Prefabs/Weapons/HeavyWeapons/HMG_M2HB_pintle.et" {
 ID "476AE74DE20E1061"
 components {
  WeaponSoundComponent "{5A8685198A9AEEDD}" {
   Filenames {
    "{1A619AD876DD71BE}Sounds/Weapons/Attachments/Underbarrel/M203/Weapons_Attch_Underbarrel_M203_Shot.acp" "{6616B1A0537FC180}Sounds/Vehicles/Wheeled/M151A2/Vehicles_M151A2_Turret.acp" "{EC7E8631CBC17F15}Sounds/Weapons/HeavyWeapons/M2/Weapons_HeavyWeapons_M2_Handling.acp"
   }
  }
  MeshObject "{CFBAA4B701F95D69}" {
   Object "{A6505AB7C1F5B78A}Assets/Models/Mk19.xob"
   Materials {
    MaterialAssignClass "{4A4B000000000740}" {
     SourceMaterial "Mk_19_Sight"
     AssignedMaterial "{8FBC3A6E946F056E}Common/Materials/Default_Transparent.emat"
    }
   }
  }
  SlotManagerComponent "{4A4B000000000741}" {
   Slots {
    EntitySlotInfo FrontSight {
     PivotID "w_turret_vertical"
     Prefab "{{ref:Prefabs/Weapons/HeavyWeapons/JMK_Mk19_FrontSight.et}}"
    }
   }
  }
  SCR_WeaponAttachmentsStorageComponent "{51F080D5CE45A1A2}" {
   Attributes SCR_ItemAttributeCollection "{51F080D5C64F12C5}" {
    ItemDisplayName WeaponUIInfo "{5222CB07E1D123E9}" {
     Name "Mk19"
     Description "Mk19 Automatic Grenade Launcher"
    }
   }
  }
  TurretComponent "{6D6D283BE816D8C3}" {
   components {
    SightsComponent "{4A4B000000000711}" {
     SightsPosition PointInfo "{4A4B000000000712}" {
      PivotID "w_turret_vertical"
      Offset 0 0.150 -0.539
     }
     SightsRanges {
      SightRangeInfo "{4A4B000000000713}" {
       Range 0.5 800
      }
     }
     SightsPointFront PointInfo "{4A4B000000000714}" {
      PivotID "w_turret_vertical"
      Offset 0 0.1407 0.1185
     }
     SightsPointRear PointInfo "{4A4B000000000715}" {
      PivotID "w_turret_vertical"
      Offset 0 0.1472 -0.339
     }
     ADSTime 0.4
    }
   }
   CameraAdsAttachment PointInfo "{56B4E2BA9BEFA450}" {
   }
  }
  ProcAnimComponent "{506CDB95EAFBAE76}" {
   Parameters {
    ProcAnimParams "{506CDB95E8872FA5}" {
     ResourceName "{F41BA441BB78161D}anims/proc/turret.pap"
     BoneNames {
      "w_root" "w_turret_vertical"
     }
     SimulationDistance 1000
     AlwaysSimulateOwner 1
    }
    ProcAnimParams "{4A4B000000000730}" {
     ResourceName "{{ref:Assets/Weapons/JMK/JMK_Mk19_LeafFold.pap}}"
     BoneNames {
      "w_sight_slider" "w_sight"
     }
     SimulationDistance 1000
     AlwaysSimulateOwner 1
    }
   }
  }
  WeaponComponent "{CFBAA4B706BA66E8}" {
   components {
    SightsComponent "{BB23A637957CFFF8}" {
     Enabled 1
     SightsPosition PointInfo "{BB23A63796688E69}" {
      PivotID "w_turret_vertical"
      Offset 0 0.150 -0.539
     }
     SightsRanges {
      SightRangeInfo "{61C4D9FE143B3B55}" {
       Range 0.5 800
      }
     }
     SightsPointFront PointInfo "{61C4D9F6C6D9F543}" {
      PivotID "w_turret_vertical"
      Offset 0 0.1407 0.1185
     }
     SightsPointRear PointInfo "{61C4D9F6AB70DAAD}" {
      PivotID "w_turret_vertical"
      Offset 0 0.1472 -0.339
     }
    }
    WeaponAnimationComponent "{60B4EA76EB15F6E0}" {
     AnimVariables {
      AnimationVariable "{6538B75BD5FA5D2C}" {
       VariableName "AimX"
       SignalName "AimTurnTurret"
      }
      AnimationVariable "{6538B75BD49BD2C4}" {
       VariableName "AimY"
       SignalName "AimElevationTurret"
      }
      AnimationVariable "{4A4B000000000720}" {
       VariableName "SightElevation"
       SignalName "JMK_Mk19LeafSightFolded"
      }
     }
    }
    MuzzleComponent "{50F64C4591CD7AA6}" {
     components {
      CaseEjectingEffectComponent "{5122AAD190FCA21D}" {
       ParticleEffect "{CF2C245B4373FD86}Particles/Weapon/Casing_GrenadeLauncher.ptc"
      }
      CaseEjectingEffectComponent "{52D4A6D19FE1F420}" {
       ParticleEffect "{2062FCAF09834699}Particles/Weapon/Smoke_M203.ptc"
      }
      CaseEjectingEffectComponent "{56D2FD459B34A0B8}" {
       ParticleEffect "{CF2C245B4373FD86}Particles/Weapon/Casing_GrenadeLauncher.ptc"
      }
      SCR_MuzzleEffectComponent "{C9B3271BB22CDB68}" {
       ParticleEffect "{2062FCAF09834699}Particles/Weapon/Smoke_M203.ptc"
      }
     }
     FireModes {
      BaseFireMode "{B80A64F4A8EF8333}" : "{A512F292D96BCB9F}Prefabs/Weapons/Core/Configs/FireModes/FireMode_Auto.conf" {
       RoundsPerMinute 325
      }
     }
     MagazineWell JMK_MagazineWellMk19 "{476AE746AB0E8948}" {
     }
     UIInfo MuzzleUIInfo "{2FBBA72C906C627E}" {
      m_sCaliber "40mm HE"
     }
     OutOfADSWhileReloading 1
     MagazinePosition InventoryStorageSlot "{B80A64F4C834E9CB}" {
      PivotID "w_turret_vertical"
      Offset -0.2817 -0.1469 0.1155
      Angles 0 0 17.9
     }
     MagazineTemplate "%(mk19_box_tpl)s"
    }
   }
   WeaponType GrenadeLauncher
   UIInfo WeaponUIInfo "{CC3BA6A2C42F09F4}" {
    Name "MK19"
    Description "MK19 Automatic Grenade Launcher"
   }
  }
 }
 scale 1.3
}
'''.replace('%(mk19_box_tpl)s', MK19_BOX_TPL))

# ---------------------------------------------------------------- Mk19 ammunition (own, replaces the mod's box + grenade)
# Beta log 2026-10-10: "Can't spawn the projectile 'Ammo_Grenade_HEDP_M433NRPL.et' because it is replicated" x50 when
# the Mk19 was fired - the mod's grenade inherits Ammo_GrenadeLauncher_Base (a UGL grenade = inventory item with an
# RplComponent), which a box-fed gun may not spawn. Our grenade is a plain projectile like the vanilla 25 mm HEIT
# (Ammo_Bullet_Base + CollisionTriggerComponent) with the M433 warhead/explosion; M430 HEDP is 40x53 mm, 241 m/s.
# The mod's box also swaps the base InventoryMagazineComponent for an InventoryItemComponent (same id) and keeps the
# M2 box belt animation on its own mesh; ours inherits the vanilla M2 box base directly, mod mesh, no belt animation.
# Own magazine well JMK_MagazineWellMk19 (Scripts/Game/JMK): the mod's boxes (broken grenade) no longer fit.
# Flight model (fitted to the vanilla M433 AI table: drag acceleration = AirDrag / Mass * v^2): AirDrag 0.00016 with
# Mass 0.34 gives ~2200 m maximum range at 241 m/s like the real M430. The AI aiming table is generated for exactly
# these values by tools/gen_aibt.py (the M433 table is for a 77 m/s grenade: AI gunners would aim far off).
MK19_SPEED, MK19_DRAG, MK19_MASS = 241, 0.00016, 0.34
subprocess.run([sys.executable, '-I', os.path.join(HERE, '..', 'tools', 'gen_aibt.py'),
                os.path.join(TPL, 'Configs', 'Weapons', 'AIBallisticTables', 'JMK_AIBT_Grenade_40x53_M430.conf'),
                str(MK19_SPEED), str(MK19_DRAG), str(MK19_MASS)], check=True)
write('Prefabs/Weapons/Ammo/JMK_Ammo_Grenade_40x53_HEDP_M430.et', """
Projectile : "{{ref:Prefabs/Weapons/Core/Ammo_Bullet_Base.et}}" {
 ID "DA5C6308000CDEF2"
 components {
  CollisionTriggerComponent "{4A4B000000000501}" {
   PROJECTILE_EFFECTS {
    ExplosionEffect "{4A4B000000000502}" {
     EffectPrefab "{{ref:Prefabs/Weapons/Warheads/Warhead_Grenade_HEDP_M433.et}}"
     ParticleEffect "{{ref:Particles/Weapon/Explosion_VOG25.ptc}}"
     SoundEvent "SOUND_EXPLOSION"
    }
    AIExplosionEffect "{4A4B000000000503}" {
    }
    SCR_ExplosionAmmoEffect "{4A4B000000000504}" {
    }
   }
   "Trigger Offset" 0 0 -0.05
   SafetyDistance 15
  }
  ShellMoveComponent "{851AA4A2AE0A5691}" {
   InitSpeed %(speed)g
   InitSpeedVariation 1
   Mass %(mass)g
   BallisticTableConfig "{{ref:Configs/Weapons/AIBallisticTables/JMK_AIBT_Grenade_40x53_M430.conf}}"
   AirDrag %(drag)g
   Diameter 40
   Length 112
  }
 }
 ProjectileModel "{{ref:Assets/Weapons/Ammo/Grenades/M433/M433_projectile.xob}}"
 CartridgeModel "{{ref:Assets/Weapons/Ammo/Grenades/M433/M433.xob}}"
}
""" % {'drag': MK19_DRAG, 'speed': MK19_SPEED, 'mass': MK19_MASS})

write('Configs/Weapons/Ammo/JMK_Ammo_40x53_Mk19.conf', """
MagazineConfig {
 AmmoResourceArray {
  "{{ref:Prefabs/Weapons/Ammo/JMK_Ammo_Grenade_40x53_HEDP_M430.et}}"
 }
}
""")

# Box model (user 2026-10-11: "use the vanilla ammo box"): the inherited vanilla M2 ammo can - it has collision, the
# mod's 40mmbox.xob had none (dropped boxes fell through the ground). Former: '{A0FB81D84C2F1FA0}Assets/Models/40mmbox.xob'
# User 2026-10-12: the open M2 can shows 12.7 mm cartridges on the Mk19 - try the CLOSED can (the vanilla box's inventory /
# ground model Magazine_100rnd_M2_Item.xob), no belt.
MK19_BOX_MESH = '{{ref:Assets/Weapons/Magazines/M2/Magazine_100rnd_M2_Item.xob}}'
write('Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et', """
GenericEntity : "{{ref:Prefabs/Weapons/Magazines/Box_127x99_M2_100rnd_Base.et}}" {
 ID "476AE746F954DD20"
 components {
  InventoryMagazineComponent "{51EED12B803954CC}" {
   Attributes SCR_ItemAttributeCollection "{51EED12B86960275}" {
    ItemDisplayName UIInfo "{51FEE38527BFEA5B}" {
     Name "Mk19 belt box (32x 40mm HEDP)"
     Description "32 linked 40x53 mm M430 HEDP grenades for the Mk19"
    }
    ItemPhysAttributes ItemPhysicalAttributes PhysicalAttributes {
     Weight 3
     ItemVolume 8000
    }
   }
   WeightPerAmmo 0.34
  }
  MagazineComponent "{CA6BE4D6B4DAFD69}" {
   MagazineWell JMK_MagazineWellMk19 "{476AE746EC5FBEE9}" {
   }
   UIInfo MagazineUIInfo "{57126733AA401586}" {
    Name "Mk19 belt box"
    m_sAmmoCaliber "40x53mm"
    m_sAmmoType "M430 HEDP"
    m_bShowAmmoTypeText 1
    m_eAmmoTypeFlags 24
   }
   MaxAmmo 32
   AmmoConfig "{{ref:Configs/Weapons/Ammo/JMK_Ammo_40x53_Mk19.conf}}"
   AmmoMapping {
    0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
   }
  }
  MeshObject "{CA6BE4D6A23F8EF0}" {
   Object "%(mesh)s"
  }
  MagazineAnimationComponent "{6538B77C8B474700}" {
   Enabled 0
  }
 }
}
""" % {'mesh': MK19_BOX_MESH})


# Rearm at vanilla support stations / ammo trucks only works for items in the faction's ITEM catalog (CLAUDE.md):
# add the Mk19 box to the US "Ammunition" list like the vanilla M2 box (MACHINE_GUN / AMMUNITION). Cost: M433 = 5 per
# grenade, M249 box = 7; 32 grenades -> 40 (to tune). Conf overrides are diffs, so this stacks with other mods' entries.
write('Configs/EntityCatalog/US/!InventoryItems_EntityCatalog_US.conf', """
SCR_EntityCatalogMultiList {
 m_aMultiLists {
  SCR_EntityCatalogMultiListEntry "{5C68AD59AA6FA1B8}" {
   m_aEntities {
    SCR_EntityCatalogInventoryItem "{4A4B000000000601}" {
     m_sEntityPrefab "{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}"
     m_aEntityDataList {
      SCR_ArsenalItem "{4A4B000000000602}" {
       m_eItemType MACHINE_GUN
       m_eItemMode AMMUNITION
       m_iSupplyCost 40
      }
     }
    }
   }
  }
 }
}
""")


# ---------------------------------------------------------------- front-left pintle, UH-1H door-gunner pose
# History (user, 2026-10-10): the seated car pose did not hold the M249; the standing UAZ PKM pose held it but put the
# body outside the car; now the SEATED vanilla UH-1H M60D door-gunner pose (user: "try the UH-1H pose").
# UH-1H (UH1H_M60D_gunner_base.et + UH1H_M23_Mount.xob bones via tools/xob_bones.py): gunner root = mount Scene_Root,
# ADS eye at pitch + local (0.0001 0.4891 0.1722) with the pitch bone turned (local y = back, z = up) = (0.003 0.928
# -0.377) from the root; spade grips ~(0 0.82 -0.48). Placed so his eye is the M249 sight eye (head behind the
# sight, the hand IK reaches 0.13 m up/forward to the M249 grips):
# Jackal_Pintle.xob v_mount_pitch = (0 0.181 0) from the turret origin (tools/xob_bones.py; the first beta wrongly added
# the yaw bone's 0.1345 on top -> gunner 0.13 m too high), M249 eye = pitch + (0 0.1285 -0.479).
# Left graph (2026-10-11 test): the outboard boot pokes out through the left door panel (helicopter door-gunner legs);
# trying the mirrored right-side graph.
UH1_SIDE = 'Right'
UH1_EYE_FROM_ROOT = [0.003, 0.928, -0.377]
M249_EYE = [0, 0.181 + 0.1285, -0.479]
# User 2026-10-11 (screenshot: left leg outside the car): sit him further toward the middle and at an angle. The body is
# behind the root (eye 0.377 behind it), so turning him toward the centre swings the torso outboard: the root moves
# inboard by that swing plus PINTLE_GUNNER_IN, so his eye ends PINTLE_GUNNER_IN inboard of the gun's sight eye.
PINTLE_GUNNER_YAW = 20.0     # degrees, positive = facing toward the vehicle centre (+x)
PINTLE_GUNNER_IN = 0.10      # eye this far inboard (+x) of the M249 sight eye
_t = math.radians(PINTLE_GUNNER_YAW)
_ex, _ey, _ez = UH1_EYE_FROM_ROOT
_eye_rot = [_ex * math.cos(_t) + _ez * math.sin(_t), _ey, -_ex * math.sin(_t) + _ez * math.cos(_t)]
PINTLE_GUNNER = [round(M249_EYE[0] + PINTLE_GUNNER_IN - _eye_rot[0], 4), round(M249_EYE[1] - _eye_rot[1], 4),
                 round(M249_EYE[2] - _eye_rot[2], 4)]
SEAT_FRONT_L = [-0.31, 1.144, 1.60]                                  # seat point, mirror of the driver
PINTLE_SEAT = [round(a - b, 4) for a, b in zip(SEAT_FRONT_L, PINTLE)]  # relative to the pintle slot (turret origin)

write(VEH + 'VehParts/Jackal_Pintle_base.et', """
Turret : "{{ref:Prefabs/Vehicles/Wheeled/UAZ469/VehParts/WeapMounts/UAZ469_weapon_mount_6T5_base.et}}" {
 ID "51ACD0965653D003"
 components {
  MeshObject "{51ACD09C4E0B7D16}" {
   Object "{{ref:%(asset)sJackal_Pintle.xob}}"
  }
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   DoorInfoList {
    CompartmentDoorReference "{647098CB38083D01}" {
     AnimDoorIndex 1
    }
    CompartmentDoorReference "{647098CEE152C0D4}" {
     AnimDoorIndex 1
    }
   }
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     CompartmentAction SCR_GetInUserAction "{5086CC2CFDD3A05A}" {
      ParentContextList {
       "door_l01" "pintle_gunner" "default"
      }
     }
     GetOutAction SCR_GetOutAction "{509D56664FF79DDB}" {
      ParentContextList {
       "exit_l01"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D59F48D7BD2}" {
       ParentContextList {
        "door_l01" "pintle_gunner"
       }
      }
      SCR_RemoveCasualtyUserAction "{5D56867A46DBE769}" {
       ParentContextList {
        "pintle_gunner"
       }
      }
     }
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID ""
      Offset %(gunner)s
      Angles 0 %(gunner_yaw)g 0
     }
     SkipCharacterDoorAnimationsFromSeat 0
     CharactersCanFallOutOnFlip 1
     DoorInfoList {
      0
     }
     m_DefaultOccupantData SCR_DefaultOccupantData "{5EA68282D1F94D39}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsHoriz -100 45
   LimitsVert -15 30
  }
  CompartmentAnimationComponent "{5242E42C7B4B2CEE}" {
   AnimGraph "{{ref:anims/workspaces/generic/tripods/tripods.agr}}"
   AnimInstance "{{ref:anims/workspaces/generic/tripods/tripods.asi}}"
   StartNode "aim_sleep_out"
   AnimVariables {
    AnimationVariable "{4A4B000000000321}" {
     VariableName "Yaw"
     SignalName "AimTurnTurret"
    }
    AnimationVariable "{4A4B000000000322}" {
     VariableName "Pitch"
     SignalName "AimElevationTurret"
    }
   }
   AnimInjection AnimationAttachmentInfo "{5242E42C74AC2BF7}" {
    AnimGraph "{{ref:Assets/Weapons/MachineGuns/workspaces/M60D_UH1_%(uh1side)s.agr}}"
    AnimInstance "{{ref:Assets/Weapons/MachineGuns/workspaces/M60D_player_UH1_%(uh1side)s.asi}}"
   }
   AutoCommandBind 1
   AutoVariablesBind 1
  }
  SlotManagerComponent "{4A4B000000000301}" {
   Slots {
    EntitySlotInfo Yoke {
     PivotID "v_mount_pitch"
     Prefab "{{ref:%(veh)sVehParts/Jackal_PintleYoke.et}}"
    }
    EntitySlotInfo Swivel {
     PivotID "v_mount_jaw"
     Prefab "{{ref:%(veh)sVehParts/Jackal_PintleSwivel.et}}"
    }
   }
  }
 }
}
""" % {'asset': ASSET, 'veh': VEH, 'rifleman': US_RIFLEMAN, 'gunner': v(PINTLE_GUNNER), 'gunner_yaw': PINTLE_GUNNER_YAW, 'uh1side': UH1_SIDE})

# M249: weapon root on snap_weapon, hands on the vanilla PKM points (M249 grips match the PKM's within 2 cm).
# Sight eye: 0.1285 above v_mount_pitch, user-confirmed on the same 6T5-style mount in the S105 (front hood centred in the rear aperture)
write(VEH + 'VehParts/Jackal_Pintle_M249.et', """
Turret : "{{ref:%(veh)sVehParts/Jackal_Pintle_base.et}}" {
 ID "51ACD0965653D003"
 components {
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     UIInfo SCR_ActionUIInfo "{4A4B000000000311}" {
      Name "M249"
     }
    }
   }
  }
  TurretComponent "{609096442AD20C22}" {
   components {
    SightsComponent "{609A9358BB1FBBF7}" {
     SightsPosition PointInfo "{609A9358BA451E13}" {
      PivotID "v_mount_pitch"
      Offset 0 0.1285 -0.479
     }
    }
   }
   ikTargets {
    AnimationIKTargetInfo "{609096442AD20C24}" {
     PositionInfo PointInfo "{609096442AD20C5B}" {
      PivotID "snap_hand_left"
     }
    }
    AnimationIKTargetInfo "{609096442AD20C59}" {
     PositionInfo PointInfo "{609096442AD26F85}" {
      PivotID "snap_hand_right"
     }
    }
   }
  }
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    PivotID "snap_weapon"
    Offset 0 0 0
   }
   WeaponTemplate "{{ref:Prefabs/Weapons/MachineGuns/M249/JMK_MG_M249_Mounted.et}}"
  }
 }
}
""" % {'veh': VEH})

# ---------------------------------------------------------------- top gunner: Mk19 on the roof ring
# Turret logic of the vanilla M1025 ring (via the mod's M1025_gun_mount_Mk19_fixed): own skeleton named like the vanilla
# turret (v_turret_01 / v_gun_possition / gunner_idle, prep_jackal.py), the ring mesh in a slot on v_turret_01, the
# standing M2/Mk19 gunner pose of the mount. Weapon = JMK_HGL_Mk19_Pintle (the mod's own launcher is not created).
# Vanilla M1025: gunner 0.879 m behind the pintle; the Jackal's cradle is 0.592 ahead of the ring axis.
RING_GUNNER_BACK = -0.287
# The vanilla M1025 mount has a KINEMATIC rigid body and sits at the vehicle origin in the Humvee; in our offset slot
# the whole turret stayed at the vehicle origin (gunner and Mk19 under the car, the Mk19 in the ground stopped the car;
# 2026-10-10). Static 0 / Kinematic 0 as in vanilla M1025_gun_mount_M2HB and Zagoria's UAZ M2 mount. Compartment points
# are plain offsets from the turret origin (ring pivot); the gunner's feet are 0.931 below it as in the vanilla M1025.
# The gunner himself sits on gunner_idle (on the ring axis, 0.931 below the pivot), which the inherited TurretHUMVEE.pap
# turns together with v_turret_01 - with PivotID "" he stayed put while the ring turned (dev server beta, 2026-10-10).
RING_FEET = -0.931
# A/B test 2026-10-11: on gunner_idle the gunner turns with the ring, but the Mk19 ADS view went black; the first beta
# (gunner on the turret origin, PivotID "") had working ADS. Switch to compare.
RING_GUNNER_ON_BONE = True   # A/B result: ADS was black either way - not the cause
write(VEH + 'VehParts/Jackal_RingMount_MK19.et', """
Turret : "{{ref:Prefabs/Vehicles/Wheeled/M998/M1025_gun_mount_Mk19_fixed.et}}" {
 ID "51ACD0965653D003"
 components {
  MeshObject "{51ACD09C4E0B7D16}" {
   Object "{{ref:%(asset)sJackal_RingTurret.xob}}"
  }
  RigidBody "{51ACD09C423F175F}" {
   Static 0
   Kinematic 0
  }
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   DoorInfoList {
    CompartmentDoorInfo "{60F6E79ABD1B5BFD}" {
     EntryPositionInfo PointInfo "{62A0B694F034D697}" {
      PivotID ""
      Offset 0 %(feet)g %(back)g
     }
     ExitPositionInfo PointInfo "{60F6E79A42A5EE0A}" {
      PivotID ""
      Offset 0 %(feet1)g %(back)g
     }
     ExitTeleportPositionInfo PointInfo "{671EA6C41A759478}" {
      PivotID ""
      Offset -1.45 %(ground)g 0
      Angles 0 -90 0
     }
     GetInTeleport 1
     GetOutTeleport 1
    }
   }
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     GetOutAction SCR_GetOutAction "{509D56664FF79DDB}" {
      ParentContextList {
       "exit_l02" "exit_r02"
      }
     }
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID %(ring_pivot)s
      Offset 0 %(ring_feet)g %(back)g
     }
     UIInfo SCR_ActionUIInfo "{4A4B000000000411}" {
      Name "Mk19"
     }
     m_DefaultOccupantData SCR_DefaultOccupantData "{59C895971731BBD2}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
   }
  }
  UniversalInventoryStorageComponent "{54C8A16E6F5ADEDE}" {
   InitialStorageSlots {
    InventoryStorageSlot Magazine1 {
     Prefab "{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}"
    }
    InventoryStorageSlot Magazine2 {
     Prefab "{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}"
    }
    InventoryStorageSlot Magazine3 {
     Prefab "{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}"
    }
    InventoryStorageSlot Magazine4 {
     Prefab "{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}"
    }
    InventoryStorageSlot Magazine5 {
     Prefab "{{ref:Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et}}"
    }
   }
  }
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   WeaponTemplate "{{ref:Prefabs/Weapons/HeavyWeapons/JMK_HGL_Mk19_Pintle.et}}"
  }
  ActionsManagerComponent "{51ACD09C7181BA0B}" {
   ActionContexts {
    UserActionContext "{51ACFBB064390C6E}" {
     Position PointInfo "{51ACFBB061993925}" {
      PivotID ""
      Offset 0 -0.45 %(back)g
     }
    }
    UserActionContext "{5556DCEB8FAC3FB9}" {
     Position PointInfo "{5556DCEB8C455280}" {
      PivotID ""
      Offset 0 0.2 0
     }
    }
   }
  }
  SlotManagerComponent "{4A4B000000000401}" {
   Slots {
    EntitySlotInfo RingVisual {
     PivotID "v_turret_01"
     Prefab "{{ref:%(veh)sVehParts/Jackal_Ring.et}}"
    }
   }
  }
 }
}
""" % {'asset': ASSET, 'veh': VEH, 'back': RING_GUNNER_BACK, 'rifleman': US_RIFLEMAN,
       'feet': RING_FEET, 'feet1': RING_FEET + 1.0, 'ground': -RING[1],
       'ring_pivot': '"gunner_idle"' if RING_GUNNER_ON_BONE else '""', 'ring_feet': 0 if RING_GUNNER_ON_BONE else RING_FEET})


# ---------------------------------------------------------------- vehicle
def door(idx, ctx, entry, exit_angle):
    return '''    CompartmentDoorInfo "{4A4B0000000005%02d}" {
     AnimDoorIndex %d
     ContextName "%s"
     EntryPositionInfo PointInfo "{4A4B0000000006%02d}" {
      Offset %s
     }
     ExitPositionInfo PointInfo "{4A4B0000000007%02d}" {
      Offset %s
     }
     ExitTeleportPositionInfo PointInfo "{4A4B0000000008%02d}" {
      Offset %s
      Angles 0 %g 0
     }
     GetInTeleport 1
     GetOutTeleport 1
     FakeDoor 1
    }
''' % (idx, idx, ctx, idx, v(entry), idx, v(entry), idx, v(entry), exit_angle)


GI = {k: P[k] for k in P if k.startswith('getin_')}
doors = (door(0, 'door_r01', GI['getin_driver'], 90) + door(1, 'door_l01', GI['getin_frontleft'], -90) +
         door(2, 'door_l02', GI['getin_ring_l'], -90) + door(3, 'door_r02', GI['getin_ring_r'], 90) +
         door(4, 'door_l03', GI['getin_rear_l'], -90) + door(5, 'door_r03', GI['getin_rear_r'], 90))


def cargo(slot, ctx, seat, door_idx, seat_type, name, fall):
    # no "ForcedFreeLook 0": CargoCompartment_Base.conf has ForcedFreeLook 1, which is how passengers look around with
    # the mouse - overriding it to 0 left the rear passengers unable to look around (user, 2026-10-12)
    return '''    CargoCompartmentSlot %(slot)s : "{{ref:Prefabs/Vehicles/Core/Configs/CargoCompartment_Base.conf}}" {
     CompartmentAction SCR_GetInUserAction "{{{id}}}" {
      ParentContextList {
       "%(ctx)s" "door_%(side)s"
      }
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetInPassenger.conf}}" {
      }
      "Sort Priority" 9
     }
     GetOutAction SCR_GetOutAction "{{{id}}}" {
      ParentContextList {
       "exit_%(side)s"
      }
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetOut.conf}}" {
      }
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "{{{id}}}" {
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_Eject.conf}}" {
      }
      "Sort Priority" 12
     }
     SwitchSeatAction SCR_SwitchSeatAction "{{{id}}}" {
      ParentContextList {
       "%(ctx)s"
      }
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_SwitchSeatPassenger.conf}}" {
      }
      "Sort Priority" 9
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{{{id}}}" {
       ParentContextList {
        "%(ctx)s"
       }
       UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_RemoveCasulities.conf}}" {
       }
       "Sort Priority" 8
      }
     }
     PassengerPositionInfo EntitySlotInfo "{{{id}}}" {
      Offset %(seat)s
     }
     CharactersCanFallOutOnFlip 1
     CharactersFallOutVectorSeatSpace %(fall)g 1 0
     SeatType %(seat_type)d
     DoorInfoList {
      %(door)d
     }
     UIInfo UIInfo "{{{id}}}" {
      Name "%(name)s"
     }
     BaseCoverage 0.1
     ContextName "%(ctx)s"
     m_DefaultOccupantData SCR_DefaultOccupantData "{{{id}}}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
''' % {'slot': slot, 'ctx': ctx, 'seat': v(seat), 'door': door_idx, 'seat_type': seat_type, 'name': name,
       'fall': fall, 'rifleman': US_RIFLEMAN, 'side': 'l03' if fall < 0 else 'r03'}


def ctx(name, pos, radius=0.4, angles=None, omni=True, height=None):
    s = '''    UserActionContext "{{{id}}}" {
     UIInfo SCR_ActionContextUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/SCR_ActionContextUIInfo.conf}}" {
     }
     ContextName "%s"
     Position PointInfo "{{{id}}}" {
      Offset %s
''' % (name, v(pos))
    if angles:
        s += '      Angles %s\n' % v(angles)
    s += '     }\n     Radius %g\n' % radius
    if height is not None:
        s += '     Height %g\n' % height
    if not omni:
        s += '     Omnidirectional 0\n'
    return s + '    }\n'


W = {k: P['wheel_' + k] for k in ('L01', 'R01', 'L02', 'R02')}
SIDE = {'L01': -1, 'L02': -1, 'R01': 1, 'R02': 1}
EXIT_IN = 0.15      # get-out prompt this far inside the door (toward the vehicle centre)
EXIT_UP = 0.30      # D1 (DEV test 2026-10-12, user red mark): get-out prompts were at knee height -> this much higher
contexts = (
    ctx('driver', add(SEAT_DRIVER, [0, 0.35, 0]), 0.35) +
    ctx('passenger_l03', add(SEAT_REAR_L, [0, 0.35, 0]), 0.35) +
    ctx('passenger_r03', add(SEAT_REAR_R, [0, 0.35, 0]), 0.35) +
    ctx('door_r01', add(GI['getin_driver'], [-0.35, 1.25, 0]), 0.5) +
    ctx('door_l01', add(GI['getin_frontleft'], [0.35, 1.25, 0]), 0.5) +
    ctx('door_l02', add(GI['getin_ring_l'], [0.35, 1.35, 0]), 0.5) +
    ctx('door_r02', add(GI['getin_ring_r'], [-0.35, 1.35, 0]), 0.5) +
    ctx('door_l03', add(GI['getin_rear_l'], [0.35, 1.25, 0]), 0.5) +
    ctx('door_r03', add(GI['getin_rear_r'], [-0.35, 1.25, 0]), 0.5) +
    ctx('pintle_gunner', add(PINTLE, [0.2, -0.2, -0.6]), 0.45) +
    # get-out prompts (user 2026-10-12: "getting out is in the driver's lap" - put it where getting in is, a bit
    # toward the centre so it is just inside the door): door spot moved EXIT_IN toward the vehicle centre
    ctx('exit_r01', add(GI['getin_driver'], [-0.35 - EXIT_IN, 1.25 + EXIT_UP, 0]), 0.35) +
    ctx('exit_l01', add(GI['getin_frontleft'], [0.35 + EXIT_IN, 1.25 + EXIT_UP, 0]), 0.35) +
    ctx('exit_l02', add(GI['getin_ring_l'], [0.35 + EXIT_IN, 1.35 + EXIT_UP, 0]), 0.35) +
    ctx('exit_r02', add(GI['getin_ring_r'], [-0.35 - EXIT_IN, 1.35 + EXIT_UP, 0]), 0.35) +
    ctx('exit_l03', add(GI['getin_rear_l'], [0.35 + EXIT_IN, 1.25 + EXIT_UP, 0]), 0.35) +
    ctx('exit_r03', add(GI['getin_rear_r'], [-0.35 - EXIT_IN, 1.25 + EXIT_UP, 0]), 0.35) +
    ctx('fuel_cap', [0.95, 1.2, -1.3], 0.25, [0, 90, 0], False) +
    ctx('cargo', [0, 1.3, -2.6], 0.6, [0, 180, 0], False) +
    ctx('hood_repair', [0, 1.6, 2.6], 0.6) +
    ctx('push_front', [0, 1.0, 2.9], 0.6) +
    ctx('push_rear', [0, 1.0, -3.0], 0.6, [0, 180, 0], False) +
    ctx('handbrake', add(SEAT_DRIVER, [-0.25, 0.15, 0.25]), 0.15) +
    ctx('handbrake_openDoor', add(SEAT_DRIVER, [-0.25, 0.15, 0.25]), 0.25) +
    ctx('light_switch', add(P['steering_wheel'], [0.15, 0.05, 0.12]), 0.12) +
    ''.join(ctx('wheel_' + k.lower(), add(W[k], [0.25 * SIDE[k], 0, 0]), 0.45, [0, 90 * SIDE[k], 0], False) for k in W)
)

wheel_slots = ''.join('''    SCR_WheelSlotInfo Wheel_%(k)s {
     PivotID "jk_wheel_%(k)s"
%(ang)s     MergePhysics 1
     Prefab "{{ref:%(veh)sVehParts/Jackal_Wheel.et}}"
     RegisterDamage 1
     m_iWheelIndex %(i)d
    }
''' % {'k': k, 'i': i, 'veh': VEH, 'ang': '     Angles 0 180 0\n' if k.startswith('R') else ''}
                      for k, i in (('L01', 0), ('R01', 1), ('L02', 2), ('R02', 3)))

proc = ''.join('''    ProcAnimParams "{4A4B0000000009%02d}" {
     ResourceName "{{ref:anims/proc/wheel_suspension.pap}}"
     BoneNames {
      %s
     }
    }
''' % (i, ' '.join('"%s"' % b for b in (['jk_wheel_' + k, 'jk_susp_' + k] + (['jk_rot_' + k] if k.endswith('01') else []))))
               for i, k in enumerate(('L01', 'R01', 'L02', 'R02')))

HL_L, HL_R = [-0.70, 1.20, 2.72], [0.70, 1.20, 2.72]   # headlight clusters in the front guard
RL_L, RL_R = [-0.85, 1.10, -2.95], [0.85, 1.10, -2.95]


def light(id_, conf, pos, ang, prefab=None):
    s = '''    SCR_LightSlot "%s" : "{{ref:Prefabs/Vehicles/Core/Lights/%s}}" {
     LightPositionInfo EntitySlotInfo "{{{id}}}" {
      Offset %s
      Angles %s
     }
''' % (id_, conf, v(pos), v(ang))
    if prefab:
        s += '     LightPrefab "{{ref:%s}}"\n' % prefab
    return s + '    }\n'


lights = (light('{4A4B000000000A01}', 'Light_Head.conf', HL_L, [-12, -3, 0], 'Prefabs/Vehicles/Wheeled/M998/Lights/VehicleLight_Head_M998.et') +
          light('{4A4B000000000A02}', 'Light_Head.conf', HL_R, [-12, 3, 0], 'Prefabs/Vehicles/Wheeled/M998/Lights/VehicleLight_Head_M998.et') +
          light('{4A4B000000000A03}', 'Light_HiBeam.conf', HL_L, [-5, -2, 0], 'Prefabs/Vehicles/Wheeled/M998/Lights/VehicleLight_HiBeam_M998.et') +
          light('{4A4B000000000A04}', 'Light_HiBeam.conf', HL_R, [-5, 2, 0], 'Prefabs/Vehicles/Wheeled/M998/Lights/VehicleLight_HiBeam_M998.et') +
          light('{4A4B000000000A05}', 'Light_Rear.conf', RL_L, [0, 180, 0]) +
          light('{4A4B000000000A06}', 'Light_Rear.conf', RL_R, [0, 180, 0]) +
          light('{4A4B000000000A07}', 'Light_Brake.conf', RL_L, [0, 180, 0]) +
          light('{4A4B000000000A08}', 'Light_Brake.conf', RL_R, [0, 180, 0]))

# Support-station refuel/repair actions come from Vehicle_Base (ids 5B02B547EDCF6F99, 5B02B547E8F16AF2 ...) with their
# configs: adding them again under new ids without a config crashed SCR_RepairAtSupportStationAction.CanBeShownScript
# (NULL pointer VM exception, 2026-10-10).
base = '''
Vehicle : "{{ref:Prefabs/Vehicles/Core/Wheeled_Car_Base.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_VehicleSoundComponent "{55C2E66AD4EF2CA6}" {
   Filenames + {
    "{{ref:Sounds/Vehicles/Wheeled/M998/Vehicles_M998_Engine.acp}}" "{{ref:Sounds/Vehicles/Wheeled/M998/Vehicles_M998_Animations.acp}}" "{{ref:Sounds/Vehicles/Wheeled/M998/Vehicles_M998_Horn.acp}}" "{{ref:Sounds/Vehicles/_SharedData/Crashes/Cars/Vehicles_Crashes_Cars.acp}}"
   }
   SoundPoints {
    SoundPointInfo Engine {
     Offset 0 1.1 2.3
    }
    SoundPointInfo Supplies {
     Offset 0 1.3 -1.8
    }
    SoundPointInfo FuelTank {
     Offset 0.5 0.8 -1.7
    }
    SoundPointInfo Horn {
     Offset 0 1.0 2.7
    }
   }
   Wheels {
    VehicleWheelSound L_01 {
     Filename "{{ref:Sounds/Vehicles/_SharedData/Wheels/Vehicles_MilitaryCar_Wheel_l_1.acp}}"
     SoundPoint PointInfo "{{{id}}}" {
      PivotID "jk_wheel_L01"
     }
    }
    VehicleWheelSound R_01 {
     Filename "{{ref:Sounds/Vehicles/_SharedData/Wheels/Vehicles_MilitaryCar_Wheel_r_1.acp}}"
     SoundPoint PointInfo "{{{id}}}" {
      PivotID "jk_wheel_R01"
     }
    }
    VehicleWheelSound L_02 {
     Filename "{{ref:Sounds/Vehicles/_SharedData/Wheels/Vehicles_MilitaryCar_Wheel_l_2.acp}}"
     SoundPoint PointInfo "{{{id}}}" {
      PivotID "jk_wheel_L02"
     }
    }
    VehicleWheelSound R_02 {
     Filename "{{ref:Sounds/Vehicles/_SharedData/Wheels/Vehicles_MilitaryCar_Wheel_r_2.acp}}"
     SoundPoint PointInfo "{{{id}}}" {
      PivotID "jk_wheel_R02"
     }
    }
   }
  }
  BaseLightManagerComponent "{51E210F17D2534F7}" {
   LightSlots {
%(lights)s   }
   LightAction {
    SCR_LightsPresenceUserAction "{4A4B000000000B01}" : "{{ref:Prefabs/Vehicles/Core/Lights/UA_Lights.conf}}" {
     ParentContextList {
      "light_switch"
     }
    }
    SCR_LightsHiBeamsUserAction "{4A4B000000000B02}" : "{{ref:Prefabs/Vehicles/Core/Lights/UA_HiBeam.conf}}" {
     ParentContextList {
      "light_switch"
     }
    }
   }
  }
  MeshObject "{51DAA09FEFBFC0E7}" {
   Object "{{ref:%(asset)sJackal.xob}}"
  }
  RigidBody "{51DAA09FECF52BBF}" {
   Mass %(mass)d
   CenterOfMass 0 0.85 0.2
   LinearDamping 0.03
   LinearSleepingThreashold 0.4
   AngularSleepingThreashold 0.5
  }
  SCR_BaseCompartmentManagerComponent "{20FB66C5DCB8DF72}" {
   DoorInfoList {
%(doors)s   }
   CompartmentSlots {
    PilotCompartmentSlot PilotCompartment {
     CompartmentAction SCR_GetInUserAction "{5086DB209BDE8253}" {
      ParentContextList {
       "driver" "door_r01"
      }
      "Sort Priority" 1
     }
     GetOutAction SCR_GetOutAction "{{{id}}}" {
      ParentContextList {
       "exit_r01"
      }
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetOut.conf}}" {
      }
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "{{{id}}}" {
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_Eject.conf}}" {
      }
      "Sort Priority" 12
     }
     SwitchSeatAction SCR_SwitchSeatAction "{{{id}}}" {
      ParentContextList {
       "driver"
      }
      UIInfo SCR_ActionUIInfo "{{{id}}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_SwitchSeatPassenger.conf}}" {
      }
      "Sort Priority" 1
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{5D528254D8CE5491}" {
       ParentContextList {
        "driver"
       }
      }
      SCR_RemoveCasualtyUserAction "{61089D5E93B44D65}" {
       ParentContextList {
        "door_r01" "driver"
       }
      }
     }
     PassengerPositionInfo EntitySlotInfo "{A1CB25848A3D93A8}" {
      Offset %(driver)s
     }
     CharactersCanFallOutOnFlip 1
     CharactersFallOutVectorSeatSpace 1 1 0
     DoorInfoList {
      0
     }
     m_DefaultOccupantData SCR_DefaultOccupantData "{{{id}}}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
%(cargo)s   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "Jackal MWMIK"
    Description "Supacat Jackal mobility weapon-mounted installation kit: open 4x4 patrol vehicle with a ring mount and a front pintle."
    Icon "{{ref:UI/Textures/Editor/EditableEntities/Vehicles/EditableEntity_Vehicle_Offroad.edds}}"
    m_Image "{{ref:UI/Textures/EditorPreviews/Jackal_MWMIK_Preview_UI.edds}}"
    m_sFaction "US"
    m_aAuthoredLabels + {
     FACTION_US TRAIT_PASSENGERS_SMALL
    }
    m_aAutoLabels {
     FACTION_US SIZE_M VEHICLE_CAR
    }
    m_EntityBudgetCost {
     SCR_EntityBudgetValue "{{{id}}}" {
      m_BudgetType VEHICLES
      m_Value 1
     }
     SCR_EntityBudgetValue "{{{id}}}" {
      m_BudgetType CAMPAIGN
      m_Value 150
     }
    }
    m_aOccupantFillCompartmentTypes {
     PILOT CARGO
    }
    m_aCrewEntityBudgetCost {
     SCR_EntityBudgetValue "{{{id}}}" {
      m_BudgetType AI
      m_Value 1
     }
    }
    m_aPassengerEntityBudgetCost {
     SCR_EntityBudgetValue "{{{id}}}" {
      m_BudgetType AI
      m_Value 2
     }
    }
   }
  }
  SCR_FuelConsumptionComponent "{512CC5B0F07DA8F9}" {
   m_fFuelConsumption 30
   m_fFuelConsumptionIdle 1
  }
  SCR_FuelManagerComponent "{5622A70CD78A9E2C}" {
   FuelNodes {
    SCR_FuelNode "{{{id}}}" {
     FuelType Diesel
     MaxFuel 140
     FuelCapPosition EntitySlotInfo "{{{id}}}" {
      Offset 0.95 1.2 -1.3
      Angles 0 90 0
     }
     m_fInitialFuelTankState 140
    }
   }
  }
  SCR_MotorExhaustEffectGeneralComponent "{4A4B000000000C01}" {
   ParticleEffect "{{ref:Particles/Vehicle/Vehicle_smoke_car_exhaust_normal.ptc}}"
   RPMSignal "engineRPM"
   ThrustSignal "engineThrust"
   MaxRPM 3600
   EffectPosition EntitySlotInfo "{{{id}}}" {
    Offset %(exhaust)s
    Angles 0 90 0
   }
  }
  SCR_UniversalInventoryStorageComponent "{4A4B000000000D01}" : "{{ref:Prefabs/Vehicles/Core/Components/Vehicle_UniInvStorage_base.ct}}" {
   Attributes SCR_ItemAttributeCollection "{{{id}}}" {
    ItemDisplayName SCR_InventoryUIInfo "{{{id}}}" {
     Name "#AR-Inventory_Trunk"
    }
   }
   MaxCumulativeVolume 400000
   MaxItemSize 50 200 50
%(trunk)s   m_fMaxWeight 1500
  }
  SCR_VehicleCameraDataComponent "{216DA82C75CDD94B}" {
   m_fHeight 1.0
   m_fDist_Max 6.5
   m_fDist_Min 4
   m_fDist_Desired 5.5
  }
  SCR_VehicleFactionAffiliationComponent "{5882CBD9AC741CEC}" {
   "faction affiliation" "US"
  }
  SCR_WheeledDamageManagerComponent "{141326E9FD94FE40}" {
   "Additional hit zones" {
    SCR_FlammableHitZone Hull {
     ColliderNames {
      "UCX_hull_lower" "UCX_hull_front" "UCX_wall_l" "UCX_wall_r" "UCX_deck_rear"
     }
     MaxHealth 4500
     "Kinetic multiplier" 0.1
     "Explosive multiplier" 0.6
     m_vParticleOffset 0 1.2 1.6
    }
    SCR_EngineHitZone Engine_01 : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/Engine_Truck.conf}}" {
     ColliderNames {
      "UCX_FG_Engine"
     }
    }
    SCR_GearboxHitZone Gearbox_01 : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/Gearbox_Truck.conf}}" {
     ColliderNames {
      "UCX_FG_Gearbox"
     }
    }
    SCR_FuelHitZone FuelTank_01 : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/FuelTank_Truck.conf}}" {
     ColliderNames {
      "UCX_FG_Fueltank"
     }
     m_SecondaryExplosionPoint PointInfo "{{{id}}}" {
      Offset 0.5 0.8 -1.75
     }
    }
    SCR_BatteryHitZone Battery_01 : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/Battery_Truck.conf}}" {
     ColliderNames {
      "UCX_FG_Battery"
     }
    }
   }
   m_vFrontalImpact 0 1.0 2.8
   m_fVehicleDestroyDamage 12000
   m_fVehicleDamageSpeedThreshold 20
   m_fVehicleSpeedDestroy 100
  }
  VehicleWheeledSimulation "{731B26FCA2F19855}" {
   Simulation Wheeled "{4D8B26DEA5F25978}" {
    Engine Engine Engine : "{{ref:Prefabs/Vehicles/Core/Configs/Engines/Engine_GM62NA.conf}}" {
     MaxPower 220
     MaxTorque 1100
     Friction 25
     Output "Clutch"
    }
    Clutch Clutch Clutch {
     MaxClutchTorque 1200
    }
    Gearbox Gearbox Gearbox : "{{ref:Prefabs/Vehicles/Core/Configs/Transmissions/Transmission_4L80.conf}}" {
     Reverse 4.07
     Output "Diff_C"
    }
    Differentials {
     Differential Diff_C {
      Type Locked
      Output0 "Diff_01"
      Output1 "Diff_02"
     }
    }
    Axles {
     Axle "{4D8B26DF957A8E1C}" {
      TorqueShare 0.5
      Differential Differential Diff_01 : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationWheelDiff_M998.conf}}" {
       "Anti slip" 1000
       "Anti slip torque" 4000
       Output0 "Wheel_L01"
       Output1 "Wheel_R01"
      }
      Suspension Suspension "{4D8B26DFF8859A7B}" : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationSuspensionFront_M998.conf}}" {
       MaxTravelUp 0.2
       MaxTravelDown 0.15
      }
      Wheel Wheel "{4D8B26DFFE211745}" : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationWheelFront_M998.conf}}" {
       Radius %(radius)g
      }
      Tyre Tyre "{55A54B41A42B0F5D}" : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationTire_M998.conf}}" {
      }
      Swaybar Swaybar "{4A4B000000000E01}" {
       Stiffness 2500
      }
      WheelPositions {
       WheelPosition Wheel_L01 {
        PivotID "jk_wheel_L01"
       }
       WheelPosition Wheel_R01 {
        PivotID "jk_wheel_R01"
       }
      }
     }
     Axle "{4D8B26DF8CF2F3D8}" {
      TorqueShare 0.5
      Differential Differential Diff_02 : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationWheelDiff_M998.conf}}" {
       "Anti slip" 1000
       "Anti slip torque" 4000
       Output0 "Wheel_L02"
       Output1 "Wheel_R02"
      }
      Suspension Suspension "{4D8B26DF2B10AE05}" : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationSuspensionRear_M998.conf}}" {
       MaxTravelUp 0.2
       MaxTravelDown 0.15
      }
      Wheel Wheel "{4D8B26DF30A4E4D7}" : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationWheelRear_M998.conf}}" {
       Radius %(radius)g
      }
      Tyre Tyre "{55A54B41AE30A735}" : "{{ref:Prefabs/Vehicles/Wheeled/M998/Configs/VehicleSimulationTire_M998.conf}}" {
      }
      Swaybar Swaybar "{4A4B000000000E02}" {
       Stiffness 1200
      }
      WheelPositions {
       WheelPosition Wheel_L02 {
        PivotID "jk_wheel_L02"
       }
       WheelPosition Wheel_R02 {
        PivotID "jk_wheel_R02"
       }
      }
     }
    }
    InertiaOverrideEnabled 1
    InertiaOverride 9000 9800 3600
    Aerodynamics Aerodynamics "{5562A623B55A4C07}" {
     DragCoefficient 0.6
    }
    Pacejka Pacejka "{4A4B000000000E03}" : "{{ref:Prefabs/Vehicles/Core/Configs/PacejkaTire_Truck.conf}}" {
    }
   }
  }
  BaseVehicleNodeComponent "{20FB66C5B2237133}" {
   components {
    SCR_CarControllerComponent "{20FB66C5BC92275B}" {
     AirIntakes {
      PointInfo "{{{id}}}" {
       Offset 0.6 1.6 2.2
      }
     }
     TransmissionRND 1
     SteeringForwardSpeed {
      0 26 2 23 16 29 40 26 60 20 80 12 100 3
     }
     SteeringBackwardSpeed {
      0 26 2 23 16 38 40 45 60 43 80 38 100 28
     }
     SteeringCenterSpeed {
      2 0 16 14 40 25 60 28
     }
     ClutchCoupleTime 0.25
     UpShiftFactor 1.9
     UpShiftRpm 1350
     DownShiftFactor 1.4
     DownShiftRpm 1150
    }
   }
  }
  ChimeraAIVehicleControlComponent "{61C2E46781A66E82}" {
   components {
    AICarMovementComponent "{61C2E46796C28D80}" {
     FrictionCoefficient 0.12
     StopDistanceCoefficient 15
    }
   }
  }
  VehicleAnimationComponent "{50B803EAA459B0AF}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ_vehicle.asi}}"
   StartNode "VehicleMasterControl"
   AnimInjection AnimationAttachmentInfo "{50B803EA8AD25BC8}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ_player.asi}}"
   }
  }
  CarProcAnimComponent "{A201E6A6F82F2CDA}" {
   Parameters {
%(proc)s   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
%(wheels)s    RegisteringComponentSlotInfo RingTurret {
     Offset %(ring)s
     MergePhysics 1
     Enabled 0
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
    RegisteringComponentSlotInfo PintleTurret {
     Offset %(pintle)s
     MergePhysics 1
     Enabled 0
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
    EntitySlotInfo Compass {
     Offset %(compass)s
     Angles 0 %(compass_yaw)g 0
     Prefab "{{ref:%(veh)sVehParts/Jackal_Compass.et}}"
    }
   }
  }
  ActionsManagerComponent "{C97BE5489221AE18}" {
   ActionContexts {
%(contexts)s   }
   additionalActions {
    SCR_PushVehicleAction "{60DA85DB5FFC6E4F}" {
     ParentContextList {
      "push_front" "push_rear"
     }
    }
    SCR_ToggleHandbrakeAction "{60DC8885D52C4097}" {
     ParentContextList {
      "handbrake_openDoor"
     }
    }
    SCR_EngineAction "{4A4B000000000F03}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/EngineOnAction.conf}}" {
    }
    SCR_EngineAction "{4A4B000000000F04}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/EngineOffAction.conf}}" {
    }
    SCR_OpenVehicleStorageAction "{4A4B000000000F05}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/OpenVehicleStorageAction.conf}}" {
     ParentContextList {
      "cargo"
     }
    }
   }
  }
 }
}
''' % {'lights': lights, 'asset': ASSET, 'mass': MASS, 'doors': doors, 'driver': v(SEAT_DRIVER), 'rifleman': US_RIFLEMAN,
       'compass': v(COMPASS_POS), 'compass_yaw': COMPASS_YAW,
       'cargo': cargo('Passenger_l03', 'passenger_l03', SEAT_REAR_L, 4, 2, '#AR-VehiclePosition_Passenger', -1) +
                cargo('Passenger_r03', 'passenger_r03', SEAT_REAR_R, 5, 3, '#AR-VehiclePosition_Passenger', 1),
       'exhaust': v(P['exhaust']), 'radius': round(WHEEL_RADIUS, 3), 'proc': proc, 'wheels': wheel_slots,
       'ring': v(RING), 'pintle': v(PINTLE), 'veh': VEH, 'contexts': contexts, 'trunk': multislots(TRUNK_COMMON)}
write(VEH + 'Jackal_base.et', base)

# armed variant (user, 2026-10-10): M249 on the seated front-left pintle + Mk19 for the top gunner on the ring
write(VEH + 'Jackal_MK19_M249.et', """
Vehicle : "{{ref:%(veh)sJackal_base.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "Jackal MWMIK (Mk19 / M249)"
    m_aAuthoredLabels + {
     TRAIT_ARMED
    }
    m_aOccupantFillCompartmentTypes + {
     TURRET
    }
   }
  }
  SCR_UniversalInventoryStorageComponent "{4A4B000000000D01}" {
%(trunk)s  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo RingTurret {
     Enabled 1
     Prefab "{{ref:%(veh)sVehParts/Jackal_RingMount_MK19.et}}"
    }
    RegisteringComponentSlotInfo PintleTurret {
     Enabled 1
     Prefab "{{ref:%(veh)sVehParts/Jackal_Pintle_M249.et}}"
    }
   }
  }
 }
}
""" % {'veh': VEH, 'trunk': multislots(TRUNK_COMMON + TRUNK_M249 + TRUNK_MK19)})

# ---------------------------------------------------------------- paint variants (user 2026-10-12: green and black)
# The tan paint is baked into the Sketchfab albedo (a material Color does not tint a BCRMap), so each colour has its own
# recoloured BCR textures (tools/recolor.py: tan paint -> target colour, shading/wear kept, lamps/black parts untouched)
# and materials; the variant prefab swaps the body materials and points the coloured slot parts (wheels = Jackal_B,
# roof ring = Jackal_B, ring mount = Jackal_A) at coloured copies. Normal maps (NMO) are shared.
PAINTS = {'Green': ('green', (66, 77, 54)), 'Black': ('black', (34, 34, 34))}
for paint, (paint_name, _rgb) in PAINTS.items():
    for t in ('A', 'B'):
        write(ASSET + 'Data/Jackal_%s_%s.emat' % (t, paint), '''
MatPBRBasic {
 BCRMap "{{ref:%(a)sData/Jackal_%(t)s_%(p)s_BCR.edds}}"
 NMOMap "{{ref:%(a)sData/Jackal_%(t)s_NMO.edds}}"
}
''' % {'a': ASSET, 't': t, 'p': paint})

    def mats(*pairs):
        return ''.join('''    MaterialAssignClass "{{{id}}}" {
     SourceMaterial "%s"
     AssignedMaterial "{{ref:%sData/%s.emat}}"
    }
''' % (src, ASSET, dst) for src, dst in pairs)

    write(VEH + 'VehParts/Jackal_Wheel_%s.et' % paint, '''
GenericEntity : "{{ref:%(veh)sVehParts/Jackal_Wheel.et}}" {
 ID "4B42E71698F5739C"
 components {
  MeshObject "{4B42E716914465B9}" {
   Materials {
%(m)s   }
  }
 }
}
''' % {'veh': VEH, 'm': mats(('Jackal_B', 'Jackal_B_' + paint))})

    write(VEH + 'VehParts/Jackal_Ring_%s.et' % paint, '''
GenericEntity {
 ID "{{{id}}}"
 components {
  MeshObject "{{{id}}}" {
   Object "{{ref:%(a)sJackal_Ring.xob}}"
   Materials {
%(m)s   }
  }
  Hierarchy "{{{id}}}" {
  }
 }
}
''' % {'a': ASSET, 'm': mats(('Jackal_B', 'Jackal_B_' + paint))})

    write(VEH + 'VehParts/Jackal_RingMount_MK19_%s.et' % paint, '''
Turret : "{{ref:%(veh)sVehParts/Jackal_RingMount_MK19.et}}" {
 ID "51ACD0965653D003"
 components {
  MeshObject "{51ACD09C4E0B7D16}" {
   Materials {
%(m)s   }
  }
  SlotManagerComponent "{4A4B000000000401}" {
   Slots {
    EntitySlotInfo RingVisual {
     Prefab "{{ref:%(veh)sVehParts/Jackal_Ring_%(p)s.et}}"
    }
   }
  }
 }
}
''' % {'veh': VEH, 'p': paint, 'm': mats(('Jackal_A', 'Jackal_A_' + paint))})

    wheel_over = ''.join('''    SCR_WheelSlotInfo Wheel_%s {
     Prefab "{{ref:%sVehParts/Jackal_Wheel_%s.et}}"
    }
''' % (k, VEH, paint) for k in ('L01', 'R01', 'L02', 'R02'))
    write(VEH + 'Jackal_MK19_M249_%s.et' % paint, '''
Vehicle : "{{ref:%(veh)sJackal_MK19_M249.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
%(m)s   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "Jackal MWMIK (Mk19 / M249, %(pn)s)"
    m_Image "{{ref:UI/Textures/EditorPreviews/Jackal_MWMIK_%(p)s_Preview_UI.edds}}"
   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
%(wheels)s    RegisteringComponentSlotInfo RingTurret {
     Prefab "{{ref:%(veh)sVehParts/Jackal_RingMount_MK19_%(p)s.et}}"
    }
   }
  }
 }
}
''' % {'veh': VEH, 'p': paint, 'pn': paint_name, 'wheels': wheel_over,
       'm': mats(('Jackal_A', 'Jackal_A_' + paint), ('Jackal_B', 'Jackal_B_' + paint))})

# spawn menu / Game Master entry for the US faction
# list {60569780DE4EE17A} = vanilla US "Vehicles" ({60569780DC27DDBC} is "Helicopters" - used by mistake until
# 2026-10-11, reported by the Sd.Kfz. 222 session)
write('Configs/EntityCatalog/US/!Vehicles_EntityCatalog_US.conf', '''
SCR_EntityCatalogMultiList {
 m_aMultiLists {
  SCR_EntityCatalogMultiListEntry "{60569780DE4EE17A}" {
   m_aEntities {
%(entries)s   }
  }
 }
}
''' % {'veh': VEH, 'entries': ''.join('''    SCR_EntityCatalogEntry "{{{id}}}" {
     m_sEntityPrefab "{{ref:%sJackal_%s.et}}"
     m_aEntityDataList {
      SCR_EntityCatalogEditorData "{{{id}}}" {
      }
      SCR_EntityCatalogSpawnerData "{{{id}}}" {
       m_eSlotTypes VEHICLE_MEDIUM
      }
     }
    }
''' % (VEH, w) for w in ('MK19_M249', 'MK19_M249_Green', 'MK19_M249_Black'))})
