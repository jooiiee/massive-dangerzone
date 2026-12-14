"""Writes the Chenowth FAV prefab/config templates into gen/templates from work/fav_info.json.
Structure copied from JackalMWMIK_DevTools/gen/gen_prefabs.py; physics from the vanilla M151A2 (closest light US car).
All positions live here (or in blender/prep_fav.py): edit -> run this -> gen.py -> validate.

usage: python -I gen_prefabs.py   (then: python -I gen.py templates <addon> guids.tsv)

Pinned ids of our own components: {46410000000000xx} ('FA'). Coordinates: Enfusion model space (x right, y up, z fwd).
Weapons (top Mk19 on the gun bar, M249 pintle at the front right) come later, from the Jackal's finished setup.
"""
import json, os

HERE = os.path.dirname(os.path.abspath(__file__))
INFO = json.load(open(os.path.join(HERE, '..', 'work', 'fav_info.json')))
TPL = os.path.join(HERE, 'templates')
P = INFO['points']

VEH = 'Prefabs/Vehicles/Wheeled/ChenowthFAV/'
ASSET = 'Assets/Vehicles/Wheeled/ChenowthFAV/'
US_RIFLEMAN = '{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et'
M151 = 'Prefabs/Vehicles/Wheeled/M151A2/'

MASS = 1020                        # S105 1018 kg (user: same handling as the S105 rally); real FAV 960 kg
# Drivetrain (user 2026-10-11: the M151 base was too slow; baseline = S105 Rally Rebel = WCS S105_rally_WCS: 130 kW /
# 170 Nm at 7800 / 5800 rpm, 6 gears 3.8..0.94, rear diff 3.7, wheel r 0.295). FAV: real 200 hp, heavier, bigger
# wheels -> final drive scaled by the wheel radius so road speed per rpm matches the rally car.
DRIVE = {'e_power': 130, 'e_torque': 170, 'e_rpm_power': 7800, 'e_rpm_torque': 5800, 'e_redline': 8800,
         'e_rpm_max': 9200, 'clutch': 200, 'gears': '3.8 2.12 1.571 1.261 1.08 0.94',
         'cl_uncouple': 3000, 'cl_couple': 4000, 'up_rpm': 3800, 'down_rpm': 3000}   # = WCS S105_rally_WCS
WHEEL_RADIUS = INFO['models']['wheel']['radius']
TRUNK = [('BoxesM249', 'Prefabs/Weapons/Magazines/Box_556x45_M249_200rnd_4Ball_1Tracer.et', 6),   # 1200 rds
         ('Wrench', 'Prefabs/Items/Equipment/Kits/RepairKit_01/RepairKit_01_wrench.et', 1),
         ('Bandages', 'Prefabs/Items/Medicine/FieldDressing_01/FieldDressing_US_01.et', 4)]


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


def multislots(items):
    out = ['   MultiSlots {']
    for i, (name, prefab, n) in enumerate(items):
        out += ['    MultiSlotConfiguration "{46410000000010%02d}" {' % (i + 1),
                '     SlotTemplate InventoryStorageSlot %s {' % name,
                '      Prefab "{{ref:%s}}"' % prefab, '     }', '     NumSlots %d' % n, '    }']
    return '\n'.join(out + ['   }']) + '\n'


# ---------------------------------------------------------------- wheel (vanilla M151A2 wheel logic, our mesh)
write(VEH + 'VehParts/ChenowthFAV_Wheel.et', '''
GenericEntity : "{{ref:%sVehParts/Wheels/M151A2_wheel_left_01.et}}" {
 ID "4B42E71698F5739C"
 components {
  MeshObject "{4B42E716914465B9}" {
   Object "{{ref:%sChenowthFAV_Wheel.xob}}"
  }
 }
}
''' % (M151, ASSET))


# ---------------------------------------------------------------- M249 pintle (front passenger) - from the Jackal
# Copied from JackalMWMIK_DevTools/gen/gen_prefabs.py (tested 2026-10-11): vanilla UAZ 6T5 pintle logic, the Jackal's
# pintle models (post/skeleton, swivel, yoke), SEATED UH-1H door-gunner pose, M249 on snap_weapon with the PKM hand points.
# Placement: same gunner-root-to-seat relation as on the Jackal (root 0.23 m outboard, 0.104 below, 0.64 ahead of the
# seat point) -> the pintle base sits on the right front hoop tube.
UH1_SIDE = 'Left'                          # pintle on the right: the left-hand graph keeps the legs inboard
UH1_EYE_FROM_ROOT = [0.003, 0.928, -0.377]
M249_EYE = [0, 0.181 + 0.1285, -0.479]
# Pintle base where the user marked it (2026-10-12, red dot on a GM screenshot): on the hood just in front of the cowl,
# passenger side. The strict UH-1H eye-to-sight relation would lift the gunner off his seat (test 16: hips 0.4 m above
# the cushion), so the gunner is anchored to the seat instead: hips on the passenger seat, slightly forward, arms reach
# the grips by IK. Hips-from-root of the seated UH-1H 'Left' pose measured in test 16: (-0.09 0.565 -0.626).
PINTLE = [0.48, 0.92, 0.70]
M249_SEAT = add(P['seat_passenger'], [0, 0.02, 0.12])   # seated car pose (hips 0.08 above), seat point +0.02 like SEAT_DROP, 0.12 forward
UH1_HIPS_FROM_ROOT = [-0.09, 0.565, -0.626]
PINTLE_GUNNER = [round(a - b, 4) for a, b in zip(M249_SEAT, PINTLE)]   # gunner position from the pintle origin

# P1 (pack, user 2026-10-12): the FAV uses the Jackal's weapons - JMK_MG_M249_Mounted, JMK_HGL_Mk19_Pintle, JMK box/ammo.
for name, model in (('FAV_PintleYoke', 'FAV_PintleYoke'), ('FAV_PintleSwivel', 'FAV_PintleSwivel')):
    write(VEH + 'VehParts/%s.et' % name, """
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
""" % (ASSET, model))

write(VEH + 'VehParts/FAV_Pintle_M249.et', """
Turret : "{{ref:Prefabs/Vehicles/Wheeled/UAZ469/VehParts/WeapMounts/UAZ469_weapon_mount_6T5_base.et}}" {
 ID "51ACD0965653D003"
 components {
  MeshObject "{51ACD09C4E0B7D16}" {
   Object "{{ref:%(asset)sFAV_Pintle.xob}}"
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
       "door_r01" "pintle_gunner" "default"
      }
     }
     GetOutAction SCR_GetOutAction "{509D56664FF79DDB}" {
      ParentContextList {
       "pintle_gunner"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D59F48D7BD2}" {
       ParentContextList {
        "door_r01" "pintle_gunner"
       }
      }
     }
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID ""
      Offset %(gunner)s
     }
     SeatType 1
     SkipCharacterDoorAnimationsFromSeat 0
     CharactersCanFallOutOnFlip 1
     DoorInfoList {
      0
     }
     UIInfo SCR_ActionUIInfo "{4641000000000311}" {
      Name "M249"
     }
     m_DefaultOccupantData SCR_DefaultOccupantData "{5EA68282D1F94D39}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsHoriz -70 100
   LimitsVert -15 30
  }
  CompartmentAnimationComponent "{5242E42C7B4B2CEE}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2_vehicle.asi}}"
   AnimInjection AnimationAttachmentInfo "{5242E42C74AC2BF7}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2_player.asi}}"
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
  SlotManagerComponent "{4641000000000301}" {
   Slots {
    EntitySlotInfo Yoke {
     PivotID "v_mount_pitch"
     Prefab "{{ref:%(veh)sVehParts/FAV_PintleYoke.et}}"
    }
    EntitySlotInfo Swivel {
     PivotID "v_mount_jaw"
     Prefab "{{ref:%(veh)sVehParts/FAV_PintleSwivel.et}}"
    }
   }
  }
 }
}
""" % {'asset': ASSET, 'veh': VEH, 'rifleman': US_RIFLEMAN, 'gunner': v(PINTLE_GUNNER), 'uh1side': UH1_SIDE})

# ---------------------------------------------------------------- Mk19 pintle (top gunner, option A)
# Same 6T5 pintle model + seated UH-1H pose as the M249. Weapon = JMK_HGL_Mk19_Pintle (the Jackal's - pack item P1, Mk19
# Vehicle Mounted on M1025 model, scale 1.3) attached at the Jackal pintle's Mk19 offset: v_mount_pitch + (0 -0.12 0.30);
# hands on the pintle's snap_hand_*_gl bones (vanilla M2 grips, placed for that offset). Sight eye = offset + 1.3 x Mk19
# eye (w_turret_vertical (0 0.2533 -0.0685) + (0 0.1472 -0.539)) = (0 0.40 -0.49) from v_mount_pitch.
MK19_ATTACH = [0, -0.12, 0.30]   # Jackal value: the pintle's snap_hand_*_gl bones match the grips at this offset
MK19_EYE = [0, 0.356, -0.328]   # sight offset NOT scaled by the weapon's 1.3 (only bones are): test 15 ADS was above/behind with 1.3x
MK19_EYE_FROM_ORIGIN = [0, 0.181 + MK19_EYE[1], MK19_EYE[2]]
# user 2026-10-12: the gunner's head must be below the roof bars -> anchored to the (lowered) seat like the M249 gunner,
# hips at (0 1.28 -1.0), arms reach the grips by IK. Hips-from-root of the seated UH-1H 'Right' pose (test 16):
# (0.104 0.563 -0.625).
MK19_SEAT = add(P['seat_gunner'], [0, 0.02, 0.02])     # seated car pose on the lowered top seat, head below the roof bars
UH1R_HIPS_FROM_ROOT = [0.104, 0.563, -0.625]
MK19_PINTLE = [0.0, 1.39, -0.247]        # user: Mk19 closer to the mount -> pintle 0.12 lower, plate between the gun bar crossbars
MK19_GUNNER = [round(a - b, 4) for a, b in zip(MK19_SEAT, MK19_PINTLE)]
TRUNK_MK19 = [('BoxesMk19', 'Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et', 6)]   # Jackal's box (P1)   # 192 grenades

write(VEH + 'VehParts/FAV_Pintle_Mk19.et', """
Turret : "{{ref:%(veh)sVehParts/FAV_Pintle_M249.et}}" {
 ID "51ACD0965653D003"
 components {
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   DoorInfoList {
    CompartmentDoorReference "{647098CB38083D01}" {
     AnimDoorIndex 2
    }
    CompartmentDoorReference "{647098CEE152C0D4}" {
     AnimDoorIndex 3
    }
   }
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     CompartmentAction SCR_GetInUserAction "{5086CC2CFDD3A05A}" {
      ParentContextList {
       "door_l02" "door_r02" "gunner" "default"
      }
     }
     GetOutAction SCR_GetOutAction "{509D56664FF79DDB}" {
      ParentContextList {
       "gunner"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D59F48D7BD2}" {
       ParentContextList {
        "door_l02" "door_r02" "gunner"
       }
      }
     }
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID ""
      Offset %(gunner)s
     }
     DoorInfoList {
      0 1
     }
     UIInfo SCR_ActionUIInfo "{4641000000000311}" {
      Name "Mk19"
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsHoriz -110 110
   LimitsVert -10 35
  }
  TurretComponent "{609096442AD20C22}" {
   components {
    SightsComponent "{609A9358BB1FBBF7}" {
     SightsPosition PointInfo "{609A9358BA451E13}" {
      PivotID "v_mount_pitch"
      Offset %(eye)s
     }
    }
   }
   ikTargets {
    AnimationIKTargetInfo "{609096442AD20C24}" {
     PositionInfo PointInfo "{609096442AD20C5B}" {
      PivotID "snap_hand_left_gl"
     }
    }
    AnimationIKTargetInfo "{609096442AD20C59}" {
     PositionInfo PointInfo "{609096442AD26F85}" {
      PivotID "snap_hand_right_gl"
     }
    }
   }
  }
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    PivotID "v_mount_pitch"
    Offset %(attach)s
   }
   WeaponTemplate "{{ref:Prefabs/Weapons/HeavyWeapons/JMK_HGL_Mk19_Pintle.et}}"
  }
 }
}
""" % {'veh': VEH, 'gunner': v(MK19_GUNNER), 'eye': v(MK19_EYE), 'attach': v(MK19_ATTACH)})

# ---------------------------------------------------------------- doors (open vehicle: fake doors = get-in points)
def door(idx, ctx, entry, exit_angle):
    return '''    CompartmentDoorInfo "{46410000000005%02d}" {
     AnimDoorIndex %d
     ContextName "%s"
     EntryPositionInfo PointInfo "{46410000000006%02d}" {
      Offset %s
     }
     ExitPositionInfo PointInfo "{46410000000007%02d}" {
      Offset %s
     }
     ExitTeleportPositionInfo PointInfo "{46410000000008%02d}" {
      Offset %s
      Angles 0 %g 0
     }
     GetInTeleport 1
     GetOutTeleport 1
     FakeDoor 1
    }
''' % (idx, idx, ctx, idx, v(entry), idx, v(entry), idx, v(entry), exit_angle)


doors = (door(0, 'door_l01', P['getin_driver'], -90) + door(1, 'door_r01', P['getin_passenger'], 90) +
         door(2, 'door_l02', P['getin_gunner_l'], -90) + door(3, 'door_r02', P['getin_gunner_r'], 90))


def cargo(slot, ctx, seat, door_list, seat_type, name, fall, doors_ctx):
    return '''    CargoCompartmentSlot %(slot)s : "{{ref:Prefabs/Vehicles/Core/Configs/CargoCompartment_Base.conf}}" {
     CompartmentAction SCR_GetInUserAction "{{id}}" {
      ParentContextList {
       "%(ctx)s" %(dctx)s
      }
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetInPassenger.conf}}" {
      }
      "Sort Priority" 9
     }
     GetOutAction SCR_GetOutAction "{{id}}" {
      ParentContextList {
       "%(ctx)s"
      }
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetOut.conf}}" {
      }
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "{{id}}" {
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_Eject.conf}}" {
      }
      "Sort Priority" 12
     }
     SwitchSeatAction SCR_SwitchSeatAction "{{id}}" {
      ParentContextList {
       "%(ctx)s"
      }
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_SwitchSeatPassenger.conf}}" {
      }
      "Sort Priority" 9
     }
     PassengerPositionInfo EntitySlotInfo "{{id}}" {
      Offset %(seat)s
     }
     ForcedFreeLook 0
     CharactersCanFallOutOnFlip 1
     CharactersFallOutVectorSeatSpace %(fall)g 1 0
     SeatType %(seat_type)d
     DoorInfoList {
      %(doors)s
     }
     UIInfo UIInfo "{{id}}" {
      Name "%(name)s"
     }
     BaseCoverage 0.05
     ContextName "%(ctx)s"
     m_DefaultOccupantData SCR_DefaultOccupantData "{{id}}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
''' % {'slot': slot, 'ctx': ctx, 'seat': v(seat), 'doors': door_list, 'seat_type': seat_type, 'name': name,
       'fall': fall, 'rifleman': US_RIFLEMAN, 'dctx': doors_ctx}


def ctx(name, pos, radius=0.4, angles=None, omni=True):
    s = '''    UserActionContext "{{id}}" {
     UIInfo SCR_ActionContextUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/SCR_ActionContextUIInfo.conf}}" {
     }
     ContextName "%s"
     Position PointInfo "{{id}}" {
      Offset %s
''' % (name, v(pos))
    if angles:
        s += '      Angles %s\n' % v(angles)
    s += '     }\n     Radius %g\n' % radius
    if not omni:
        s += '     Omnidirectional 0\n'
    return s + '    }\n'


# seat poses: M151A2 animation set (SeatType 0 driver, 1 co-driver). Calibrated with the test's crew bone log
# (2026-10-10): seated Hips = seat point + 0.08, feet 0.24 below it -> seat point just above the cushion top
SEAT_DROP = -0.02
SD, SP, SG = [add(P['seat_' + n], [0, -SEAT_DROP, 0]) for n in ('driver', 'passenger', 'gunner')]
print('pintle origin', PINTLE, 'gunner root offset', PINTLE_GUNNER)
W = {k: P['wheel_' + k] for k in ('L01', 'R01', 'L02', 'R02')}
SIDE = {'L01': -1, 'L02': -1, 'R01': 1, 'R02': 1}
contexts = (
    ctx('driver', add(SD, [0, 0.75, 0]), 0.35) +
    ctx('pintle_gunner', add(SP, [0, 0.75, 0]), 0.35) +
    ctx('gunner', add(SG, [0, 0.80, 0]), 0.35) +
    ctx('door_l01', [-0.78, 0.95, SD[2]], 0.5) +
    ctx('door_r01', [0.78, 0.95, SP[2]], 0.5) +
    ctx('door_l02', [-0.70, 1.20, SG[2]], 0.5) +
    ctx('door_r02', [0.70, 1.20, SG[2]], 0.5) +
    ctx('fuel_cap', [0.35, 1.0, -1.15], 0.25) +
    ctx('cargo', [0, 1.2, -1.95], 0.6, [0, 180, 0], False) +
    ctx('engine_repair', [0, 1.1, -1.9], 0.6, [0, 180, 0], False) +
    ctx('push_front', [0, 0.9, 1.95], 0.6) +
    ctx('push_rear', [0, 0.9, -2.1], 0.6, [0, 180, 0], False) +
    ctx('handbrake', add(SD, [0.22, 0.50, 0.20]), 0.15) +
    ctx('handbrake_openDoor', add(SD, [0.22, 0.50, 0.20]), 0.25) +
    ctx('light_switch', add(P['steering_wheel'], [0.15, -0.05, 0.10]), 0.12) +
    ''.join(ctx('wheel_' + k.lower(), add(W[k], [0.25 * SIDE[k], 0, 0]), 0.45, [0, 90 * SIDE[k], 0], False) for k in W)
)

wheel_slots = ''.join('''    SCR_WheelSlotInfo Wheel_%(k)s {
     PivotID "v_wheel_%(k)s"
%(ang)s     MergePhysics 1
     Prefab "{{ref:%(veh)sVehParts/ChenowthFAV_Wheel.et}}"
     RegisterDamage 1
     m_iWheelIndex %(i)d
    }
''' % {'k': k, 'i': i, 'veh': VEH, 'ang': '     Angles 0 180 0\n' if k.startswith('R') else ''}
                      for k, i in (('L01', 0), ('R01', 1), ('L02', 2), ('R02', 3)))

proc = ''.join('''    ProcAnimParams "{46410000000009%02d}" {
     ResourceName "{{ref:anims/proc/wheel_suspension.pap}}"
     BoneNames {
      %s
     }
    }
''' % (i, ' '.join('"%s"' % b for b in (['v_wheel_' + k, 'v_susp_' + k] + (['v_rot_' + k] if k.endswith('01') else []))))
               for i, k in enumerate(('L01', 'R01', 'L02', 'R02')))


def light(id_, conf, pos, ang, prefab=None):
    s = '''    SCR_LightSlot "%s" : "{{ref:Prefabs/Vehicles/Core/Lights/%s}}" {
     LightPositionInfo EntitySlotInfo "{{id}}" {
      Offset %s
      Angles %s
     }
''' % (id_, conf, v(pos), v(ang))
    if prefab:
        s += '     LightPrefab "{{ref:%s}}"\n' % prefab
    return s + '    }\n'


HEAD = 'Prefabs/Vehicles/Wheeled/M998/Lights/VehicleLight_Head_M998.et'
HIB = 'Prefabs/Vehicles/Wheeled/M998/Lights/VehicleLight_HiBeam_M998.et'
lights = (light('{4641000000000A01}', 'Light_Head.conf', P['lamp_l_in'], [-8, -2, 0], HEAD) +
          light('{4641000000000A02}', 'Light_Head.conf', P['lamp_r_in'], [-8, 2, 0], HEAD) +
          light('{4641000000000A03}', 'Light_HiBeam.conf', P['lamp_l_out'], [-3, -3, 0], HIB) +
          light('{4641000000000A04}', 'Light_HiBeam.conf', P['lamp_r_out'], [-3, 3, 0], HIB) +
          light('{4641000000000A05}', 'Light_Rear.conf', P['rear_l'], [0, 180, 0]) +
          light('{4641000000000A06}', 'Light_Rear.conf', P['rear_r'], [0, 180, 0]) +
          light('{4641000000000A07}', 'Light_Brake.conf', P['rear_l'], [0, 180, 0]) +
          light('{4641000000000A08}', 'Light_Brake.conf', P['rear_r'], [0, 180, 0]))

base = '''
Vehicle : "{{ref:Prefabs/Vehicles/Core/Wheeled_Car_Base.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_VehicleSoundComponent "{55C2E66AD4EF2CA6}" {
   Filenames + {
    "{{ref:Sounds/Vehicles/Wheeled/M151A2/Vehicles_M151A2_Engine.acp}}" "{{ref:Sounds/Vehicles/Wheeled/M151A2/Vehicles_M151A2_Animations.acp}}" "{{ref:Sounds/Vehicles/Wheeled/M151A2/Vehicles_M151A2_Horn.acp}}" "{{ref:Sounds/Vehicles/_SharedData/Crashes/Cars/Vehicles_Crashes_Cars.acp}}"
   }
   SoundPoints {
    SoundPointInfo Engine {
     Offset 0 0.8 -1.6
    }
    SoundPointInfo Supplies {
     Offset 0 1.0 -1.8
    }
    SoundPointInfo FuelTank {
     Offset 0 0.7 -1.1
    }
    SoundPointInfo Horn {
     Offset 0 0.8 1.8
    }
   }
   Wheels {
%(wheelsounds)s   }
  }
  BaseLightManagerComponent "{51E210F17D2534F7}" {
   LightSlots {
%(lights)s   }
   LightAction {
    SCR_LightsPresenceUserAction "{4641000000000B01}" : "{{ref:Prefabs/Vehicles/Core/Lights/UA_Lights.conf}}" {
     ParentContextList {
      "light_switch"
     }
    }
    SCR_LightsHiBeamsUserAction "{4641000000000B02}" : "{{ref:Prefabs/Vehicles/Core/Lights/UA_HiBeam.conf}}" {
     ParentContextList {
      "light_switch"
     }
    }
   }
  }
  MeshObject "{51DAA09FEFBFC0E7}" {
   Object "{{ref:%(asset)sChenowthFAV.xob}}"
  }
  RigidBody "{51DAA09FECF52BBF}" {
   Mass %(mass)d
   CenterOfMass 0 0.62 -0.35
   LinearDamping 0.03
   LinearSleepingThreashold 0.4
   AngularSleepingThreashold 0.5
  }
  VehicleAnimationComponent "{50B803EAA459B0AF}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2_vehicle.asi}}"
   StartNode "VehicleMasterControl"
   AnimInjection AnimationAttachmentInfo "{50B803EA8AD25BC8}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/M151A2/workspaces/M151A2_player.asi}}"
   }
  }
  SCR_BaseCompartmentManagerComponent "{20FB66C5DCB8DF72}" {
   DoorInfoList {
%(doors)s   }
   CompartmentSlots {
    PilotCompartmentSlot PilotCompartment {
     CompartmentAction SCR_GetInUserAction "{5086DB209BDE8253}" {
      ParentContextList {
       "driver" "door_l01"
      }
      "Sort Priority" 1
     }
     GetOutAction SCR_GetOutAction "{{id}}" {
      ParentContextList {
       "driver"
      }
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetOut.conf}}" {
      }
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "{{id}}" {
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_Eject.conf}}" {
      }
      "Sort Priority" 12
     }
     SwitchSeatAction SCR_SwitchSeatAction "{{id}}" {
      ParentContextList {
       "driver"
      }
      UIInfo SCR_ActionUIInfo "{{id}}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_SwitchSeatPassenger.conf}}" {
      }
      "Sort Priority" 1
     }
     PassengerPositionInfo EntitySlotInfo "{A1CB25848A3D93A8}" {
      Offset %(driver)s
     }
     CharactersCanFallOutOnFlip 1
     CharactersFallOutVectorSeatSpace -1 1 0
     DoorInfoList {
      0
     }
     m_DefaultOccupantData SCR_DefaultOccupantData "{{id}}" {
      m_sDefaultOccupantPrefab "%(rifleman)s"
     }
    }
%(cargo)s   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "Chenowth FAV"
    Description "Chenowth Fast Attack Vehicle / Desert Patrol Vehicle (Gulf War): three-seat tube-frame buggy for raids and reconnaissance."
    Icon "{{ref:UI/Textures/Editor/EditableEntities/Vehicles/EditableEntity_Vehicle_Offroad.edds}}"
    m_Image "{{ref:UI/Textures/EditorPreviews/ChenowthFAV_Preview_UI.edds}}"
    m_sFaction "US"
    m_aAuthoredLabels + {
     FACTION_US TRAIT_PASSENGERS_SMALL TRAIT_ARMED
    }
    m_aAutoLabels {
     FACTION_US SIZE_S VEHICLE_CAR
    }
    m_EntityBudgetCost {
     SCR_EntityBudgetValue "{{id}}" {
      m_BudgetType VEHICLES
      m_Value 1
     }
     SCR_EntityBudgetValue "{{id}}" {
      m_BudgetType CAMPAIGN
      m_Value 100
     }
    }
    m_aOccupantFillCompartmentTypes {
     PILOT CARGO TURRET
    }
    m_aCrewEntityBudgetCost {
     SCR_EntityBudgetValue "{{id}}" {
      m_BudgetType AI
      m_Value 1
     }
    }
    m_aPassengerEntityBudgetCost {
     SCR_EntityBudgetValue "{{id}}" {
      m_BudgetType AI
      m_Value 2
     }
    }
   }
  }
  SCR_FuelConsumptionComponent "{512CC5B0F07DA8F9}" {
   m_fFuelConsumption 25
   m_fFuelConsumptionIdle 0.6
  }
  SCR_FuelManagerComponent "{5622A70CD78A9E2C}" {
   FuelNodes {
    SCR_FuelNode "{{id}}" {
     MaxFuel 80
     FuelCapPosition EntitySlotInfo "{{id}}" {
      Offset 0.35 1.0 -1.15
     }
     m_fInitialFuelTankState 80
    }
   }
  }
  SCR_MotorExhaustEffectGeneralComponent "{4641000000000C01}" {
   ParticleEffect "{{ref:Particles/Vehicle/Vehicle_smoke_car_exhaust_normal.ptc}}"
   RPMSignal "engineRPM"
   ThrustSignal "engineThrust"
   MaxRPM 4500
   EffectPosition EntitySlotInfo "{{id}}" {
    Offset %(exhaust)s
    Angles 0 180 0
   }
  }
  SCR_UniversalInventoryStorageComponent "{4641000000000D01}" : "{{ref:Prefabs/Vehicles/Core/Components/Vehicle_UniInvStorage_base.ct}}" {
   Attributes SCR_ItemAttributeCollection "{{id}}" {
    ItemDisplayName SCR_InventoryUIInfo "{{id}}" {
     Name "#AR-Inventory_Trunk"
    }
   }
%(trunk)s   MaxCumulativeVolume 300000
   MaxItemSize 50 200 50
   m_fMaxWeight 600
  }
  SCR_VehicleCameraDataComponent "{216DA82C75CDD94B}" {
   m_fHeight 0.9
   m_fDist_Max 5.5
   m_fDist_Min 3.5
   m_fDist_Desired 4.5
  }
  SCR_VehicleFactionAffiliationComponent "{5882CBD9AC741CEC}" {
   "faction affiliation" "US"
  }
  SCR_WheeledDamageManagerComponent "{141326E9FD94FE40}" {
   "Additional hit zones" {
    SCR_FlammableHitZone Hull {
     ColliderNames {
      "UCX_floor" "UCX_side_l" "UCX_side_r" "UCX_nose" "UCX_bumper" "UCX_rear" "UCX_gunbar" "UCX_roof"
     }
     MaxHealth 2200
     "Kinetic multiplier" 0.15
     "Explosive multiplier" 0.8
     m_vParticleOffset 0 0.9 -1.6
    }
    SCR_EngineHitZone Engine_01 : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/Engine_Offroad.conf}}" {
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
     m_SecondaryExplosionPoint PointInfo "{{id}}" {
      Offset 0 0.7 -1.1
     }
    }
    SCR_BatteryHitZone Battery_01 : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/Battery_Truck.conf}}" {
     ColliderNames {
      "UCX_FG_Battery"
     }
    }
   }
   m_vFrontalImpact 0 0.8 1.95
   m_fVehicleDestroyDamage 6000
   m_fVehicleDamageSpeedThreshold 20
   m_fVehicleSpeedDestroy 110
  }
  VehicleWheeledSimulation "{731B26FCA2F19855}" {
   Simulation Wheeled "{4D8B26DEA5F25978}" {
    Engine Engine Engine : "{{ref:Prefabs/Vehicles/Core/Configs/Engines/Engine_S_742.10.conf}}" {
     MaxPower %(e_power)g
     MaxTorque %(e_torque)g
     RpmMaxPower %(e_rpm_power)g
     RpmMaxTorque %(e_rpm_torque)g
     Friction 38
     RpmRedline %(e_redline)g
     RpmMax %(e_rpm_max)g
     Output "Clutch"
    }
    Clutch Clutch Clutch {
     MaxClutchTorque %(clutch)g
    }
    Gearbox Gearbox Gearbox {
     Forward {
      %(gears)s
     }
     Reverse 3.27
     Output "Diff_02"
    }
    Axles {
     Axle "{4D8B26DF957A8E1C}" {
      Suspension Suspension "{4D8B26DFF8859A7B}" : "{{ref:Prefabs/Vehicles/Wheeled/S105/Configs/VehicleSimulationSuspensionFront_S105.conf}}" {
      }
      Wheel Wheel "{4D8B26DFFE211745}" : "{{ref:Prefabs/Vehicles/Wheeled/S105/Configs/VehicleSimulationWheelFront_S105.conf}}" {
       Radius %(radius)g
      }
      Tyre Tyre "{4641000000000E04}" : "{{ref:Configs/Vehicles/ChenowthFAV/FAV_Tire.conf}}" {
      }
      WheelPositions {
       WheelPosition Wheel_L01 {
        PivotID "v_wheel_L01"
       }
       WheelPosition Wheel_R01 {
        PivotID "v_wheel_R01"
       }
      }
     }
     Axle "{4D8B26DF8CF2F3D8}" {
      TorqueShare 1
      HasHandbrake 1
      Differential Differential Diff_02 {
       Ratio %(final)g
       Output0 "Wheel_L02"
       Output1 "Wheel_R02"
      }
      Suspension Suspension "{4D8B26DF2B10AE05}" : "{{ref:Prefabs/Vehicles/Wheeled/S105/Configs/VehicleSimulationSuspensionRear_S105.conf}}" {
      }
      Wheel Wheel "{4D8B26DF30A4E4D7}" : "{{ref:Prefabs/Vehicles/Wheeled/S105/Configs/VehicleSimulationWheelRear_S105.conf}}" {
       Radius %(radius)g
      }
      Tyre Tyre "{4641000000000E05}" : "{{ref:Configs/Vehicles/ChenowthFAV/FAV_Tire.conf}}" {
      }
      WheelPositions {
       WheelPosition Wheel_L02 {
        PivotID "v_wheel_L02"
       }
       WheelPosition Wheel_R02 {
        PivotID "v_wheel_R02"
       }
      }
     }
    }
    InertiaOverrideEnabled 1
    InertiaOverride 1800 2000 600
    Aerodynamics Aerodynamics "{5562A623B55A4C07}" {
     ReferenceArea 1.25
     DragCoefficient 0.24
    }
    Pacejka Pacejka "{4641000000000E03}" : "{{ref:Configs/Vehicles/ChenowthFAV/FAV_Pacejka.conf}}" {
    }
   }
  }
  BaseVehicleNodeComponent "{20FB66C5B2237133}" {
   components {
    SCR_CarControllerComponent "{20FB66C5BC92275B}" {
     ThrottleCurve {
      %(e_rpm_power)g 0.8 %(e_redline)g 0.5 %(e_rpm_max)g 0
     }
     ClutchUncoupleRpm %(cl_uncouple)g
     ClutchCoupleRpm %(cl_couple)g
     UpShiftRpm %(up_rpm)g
     DownShiftRpm %(down_rpm)g
     ClutchUncoupleTime 0.45
     ClutchCoupleTime 0.85
     ClutchFeedbackRpm 850
     ClutchMaximumPosition 0.3
     Latency 0.5
     UpShiftFactor 1.4
     DownShiftFactor 0.8
     TurboShiftFactor 1.2
    }
   }
  }
  CarProcAnimComponent "{A201E6A6F82F2CDA}" {
   Parameters {
%(proc)s   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
%(wheels)s    RegisteringComponentSlotInfo Mk19Turret {
     Offset %(mk19)s
     MergePhysics 1
     Prefab "{{ref:%(veh)sVehParts/FAV_Pintle_Mk19.et}}"
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
    RegisteringComponentSlotInfo PintleTurret {
     Offset %(pintle)s
     MergePhysics 1
     Prefab "{{ref:%(veh)sVehParts/FAV_Pintle_M249.et}}"
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
   }
  }
  ActionsManagerComponent "{C97BE5489221AE18}" {
   ActionContexts {
%(contexts)s   }
   additionalActions {
    SCR_RefuelAtSupportStationAction "{4641000000000F01}" {
    }
    SCR_RepairAtSupportStationAction "{4641000000000F02}" {
     ParentContextList {
      "engine_repair"
     }
    }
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
    SCR_EngineAction "{4641000000000F03}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/EngineOnAction.conf}}" {
    }
    SCR_EngineAction "{4641000000000F04}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/EngineOffAction.conf}}" {
    }
    SCR_OpenVehicleStorageAction "{4641000000000F05}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/OpenVehicleStorageAction.conf}}" {
     ParentContextList {
      "cargo"
     }
    }
   }
  }
 }
}
'''
wheelsounds = ''.join('''    VehicleWheelSound %s {
     Filename "{{ref:Sounds/Vehicles/_SharedData/Wheels/Vehicles_MilitaryCar_Wheel_%s.acp}}"
     SoundPoint PointInfo "{{id}}" {
      PivotID "v_wheel_%s"
     }
    }
''' % (n, f, b) for n, f, b in (('L_01', 'l_1', 'L01'), ('R_01', 'r_1', 'R01'), ('L_02', 'l_2', 'L02'), ('R_02', 'r_2', 'R02')))

write(VEH + 'ChenowthFAV_base.et', base % {
    'lights': lights, 'asset': ASSET, 'mass': MASS, 'doors': doors, 'driver': v(SD), 'rifleman': US_RIFLEMAN,
    'cargo': '',            # the raised rear seat is the Mk19 turret now
    'exhaust': v(P['exhaust']), 'radius': round(WHEEL_RADIUS, 3), 'proc': proc, 'wheels': wheel_slots,
    'contexts': contexts, 'trunk': multislots(TRUNK + TRUNK_MK19), 'm151': M151, 'wheelsounds': wheelsounds,
    'pintle': v(PINTLE), 'mk19': v(MK19_PINTLE), 'veh': VEH, 'final': round(3.7 * WHEEL_RADIUS / 0.295, 2), **DRIVE})

# tyre + Pacejka: copies of the WCS S105 rally values (no WCS dependency)
write('Configs/Vehicles/ChenowthFAV/FAV_Tire.conf', '''
Tyre : "{{ref:Prefabs/Vehicles/Core/Configs/VehicleSimulationTire_Racing.conf}}" {
 Roughness 0.18
 LongitudinalFriction 1.05
 LateralFriction 0.88
 RollingResistance 0.012
 Tread 0.5
}
''')
write('Configs/Vehicles/ChenowthFAV/FAV_Pacejka.conf', '''
Pacejka : "{{ref:Prefabs/Vehicles/Core/Configs/PacejkaTire_Base.conf}}" {
 Longitudinal PacejkaLongitudinal "{51DAB4E5E89185CD}" {
  b0 1.35
  b1 -22
  b2 1280
  b3 25
  b4 330
  b5 0.05
  b7 0.05
  b8 -0.025
  b9 0.015
  b10 0.3
 }
 Lateral PacejkaLateral "{51DAB4E5E89185F8}" {
  a0 1.28
  a1 -6
  a2 1220
  a3 1500
  a4 9
  a6 -0.18
  a7 0.1
  a11 0
 }
 Aligning PacejkaAligning "{51DAB4E5E89185FB}" {
  c0 2.15
  c1 -4
  c2 -4
  c3 -1.5
  c4 -7.5
  c5 0.02
  c7 0.025
  c12 -0.003
 }
}
''')

# spawn menu / Game Master entry for the US faction
write('Configs/EntityCatalog/US/!Vehicles_EntityCatalog_US.conf', '''
SCR_EntityCatalogMultiList {
 m_aMultiLists {
  SCR_EntityCatalogMultiListEntry "{60569780DE4EE17A}" {
   m_aEntities {
    SCR_EntityCatalogEntry "{{id}}" {
     m_sEntityPrefab "{{ref:%sChenowthFAV_base.et}}"
     m_aEntityDataList {
      SCR_EntityCatalogEditorData "{{id}}" {
      }
      SCR_EntityCatalogSpawnerData "{{id}}" {
       m_eSlotTypes VEHICLE_SMALL
      }
     }
    }
    SCR_EntityCatalogEntry "{{id}}" {
     m_sEntityPrefab "{{ref:%sChenowthFAV_Tan.et}}"
     m_aEntityDataList {
      SCR_EntityCatalogEditorData "{{id}}" {
      }
      SCR_EntityCatalogSpawnerData "{{id}}" {
       m_eSlotTypes VEHICLE_SMALL
      }
     }
    }
   }
  }
 }
}
''' % (VEH, VEH))

# ---------------------------------------------------------------- materials
# Procedural parts use vanilla 1 m tiling textures (box UVs in metres from prep_fav.py) tinted by Color, so a
# paint scheme is only a Color change. fal parts (engine, jerrycans, bag) have their own BCR maps.
DATA = ASSET + 'Data/'
SH = 'Assets/_SharedData/'
PAINT = (0.035, 0.037, 0.034)      # black / very dark grey paint (most photos), linear
TILED = {
    # name: (BCR, NMO, tint, roughness, metalness, tiling)
    'FAV_Frame': (SH + 'Metal/ST_MetalPaint_Mate_1m_BCR.edds', SH + 'Metal/ST_MetalPaint_Mate_1m_NMO.edds', PAINT, 0.9, 0.6, 1),
    'FAV_Body': (SH + 'Metal/ST_MetalPaint_Mate_1m_BCR.edds', SH + 'Metal/ST_MetalPaint_Mate_1m_NMO.edds', PAINT, 1.0, 0.4, 1),
    'FAV_Tyre': (SH + 'Plastic/ST_PlasticBase_03_BCR.edds', SH + 'Plastic/ST_PlasticBase_03_NMO.edds', (0.08, 0.08, 0.08), 1.3, 0.0, 2),
    'FAV_Seat': (SH + 'Fabric/ST_Fabric_RoughAligned01_25cm_BCR.edds', SH + 'Fabric/ST_Fabric_RoughAligned01_25cm_NMO.edds',
                 (0.42, 0.45, 0.28), 1.0, 0.0, 6),
}
TILED_EMAT = '''MatPBRBasic {
 Color %g %g %g 1
 RoughnessScale %g
 MetalnessScale %g
 BCRMap "{{ref:%s}}"
 NMOMap "{{ref:%s}}"
 GlobalMapsUVTransform MatUVTransform "{{{id}}}" {
  TilingU %g
  TilingV %g
 }
}
'''
# Painted parts: Color + vanilla NMO only. With the paint BCR map the Color tint did not darken it (test 7: the black
# FAV came out light grey), so the colour comes from Color alone and the NMO adds the surface detail.
PAINT_EMAT = '''MatPBRBasic {
 Color %g %g %g 1
 RoughnessScale %g
 MetalnessScale %g
 NMOMap "{{ref:%s}}"
 GlobalMapsUVTransform MatUVTransform "{{{id}}}" {
  TilingU %g
  TilingV %g
 }
}
'''
PAINTED = ('FAV_Frame', 'FAV_Body')
for name, (bcr, nmo, tint, rough, metal, tiling) in TILED.items():
    if name in PAINTED:
        write(DATA + name + '.emat', PAINT_EMAT % (*tint, rough, metal, nmo, tiling, tiling))
    else:
        write(DATA + name + '.emat', TILED_EMAT % (*tint, rough, metal, bcr, nmo, tiling, tiling))
# expanded-metal skirts: alpha-tested vanilla steel net, both sides visible
MESH_EMAT = '''MatPBRBasic {
 Color %g %g %g 1
 Cull none
 AlphaTest 0.5
 RoughnessScale 0.9
 MetalnessScale 0.5
 OpacityMap "{{ref:%sMetal/ST_Steel_Net_01_S_mips_A.edds}}"
 NMOMap "{{ref:%sMetal/ST_Steel_Net_01_S_NMO.edds}}"
 GlobalMapsUVTransform MatUVTransform "{{{id}}}" {
  TilingU 5
  TilingV 5
 }
}
'''
write(DATA + 'FAV_Mesh.emat', MESH_EMAT % (*PAINT, SH, SH))
# desert tan scheme (photo 8): same textures, tan tint; wheels and mounts stay black
TAN = (0.36, 0.28, 0.17)           # linear
for name in ('FAV_Frame', 'FAV_Body'):
    bcr, nmo, _, rough, metal, tiling = TILED[name]
    write(DATA + name + '_Tan.emat', PAINT_EMAT % (*TAN, rough, metal, nmo, tiling, tiling))
write(DATA + 'FAV_Mesh_Tan.emat', MESH_EMAT % (*TAN, SH, SH))
write(VEH + 'ChenowthFAV_Tan.et', '''
Vehicle : "{{ref:%sChenowthFAV_base.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
%s   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "Chenowth FAV (desert tan)"
    m_Image "{{ref:UI/Textures/EditorPreviews/ChenowthFAV_Tan_Preview_UI.edds}}"
   }
  }
 }
}
''' % (VEH, ''.join('''    MaterialAssignClass "{{id}}" {
     SourceMaterial "%s"
     AssignedMaterial "{{ref:%s%s_Tan.emat}}"
    }
''' % (m, DATA, m) for m in ('FAV_Frame', 'FAV_Body', 'FAV_Mesh'))))
write(DATA + 'FAV_Light.emat', 'MatPBRBasic {\n Color 0.8 0.8 0.75 1\n RoughnessScale 0.1\n MetalnessScale 0.2\n}\n')
# all textured fal parts share one atlas (tex_fav.py)
write(DATA + 'FAV_Props.emat', 'MatPBRBasic {\n BCRMap "{{ref:%sFAV_Props_BCR.edds}}"\n MetalnessScale 0.3\n}\n' % DATA)
