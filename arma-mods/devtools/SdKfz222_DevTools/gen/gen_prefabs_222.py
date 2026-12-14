"""Writes the Sd.Kfz. 222 prefab/config templates into gen/templates from blender/sk222_info.json.
All positions come from prep_222.py (info points/bones) or the tunables below, so a placement tweak is:
edit -> run this -> gen.py -> validate.

usage: python -I gen_prefabs_222.py   (then: python -I gen.py templates <addon> <guids.tsv>)

Base: vanilla BRDM-2 (BRDM2_base.et). BRDM parts the 222 does not have are disabled (slot/component 'Enabled 0') or,
for action contexts that cannot be removed, moved 6 m below the ground (unreachable). Crew: driver + gunner only
(user 2026-10-11); the inherited cargo seat 'Passenger' gets no reachable get-in action and is not filled by the GM.
Pinned ids of our own components/containers: {534B0000000000xx} ('SK'). Coordinates: Enfusion model space
(x right, y up, z forward).
"""
import json, os, re

HERE = os.path.dirname(os.path.abspath(__file__))
INFO = json.load(open(os.path.join(HERE, '..', 'blender', 'sk222_info.json')))
TPL = os.path.join(HERE, 'templates')
P = INFO['points']
BONES = INFO['bones']

VEH = 'Prefabs/Vehicles/Wheeled/SdKfz222/'
ASSET = 'Assets/Vehicles/Wheeled/SdKfz222/'
BRDM = 'Prefabs/Vehicles/Wheeled/BRDM2/'
GONE = '0 -6 0'               # offset that puts an unusable inherited action context underground

# ---------------------------------------------------------------- tunables
MASS = 4800                   # Sd.Kfz. 222 combat weight ~4.8 t
COM = [0, 0.85, -0.15]        # engine at the rear
WHEEL_RADIUS = INFO['wheel_radius']
# driving (user 2026-10-12: ~30% faster than the BRDM-2 and more manoeuvrable). BRDM-2 values: Engine_GAZ41 103 kW / 383 Nm,
# axle diff ratio 6.8 (wheel 0.52 m), front MaxSteeringAngle 28, tyre LateralFriction 2.45
# Measured 2026-10-12 (perf test, GM_Arland runway): BRDM-2 102.9 km/h, 0-40 5.2 s, turn radius 6.4 m at 14.5 km/h;
# 222 with BRDM values 92.4 km/h (gear-limited: smaller wheels), 4.8 s, 5.9 m. Target ~135 km/h (130 %).
ENGINE_POWER, ENGINE_TORQUE = 190, 560
AXLE_RATIO = 4.5                 # 135 km/h at ~3600 rpm in top gear with the 0.449 m wheels
STEER_ANGLE = 36
LATERAL_FRICTION = 2.8
DRAG_AREA = 1.5                  # BRDM-2 1.85 m2; the 222 is smaller
GUN_ELEVATION = [-12, 80]     # real KwK 30 mount -7..+80; user 2026-10-13: lower, down to the hull roof edge (barrel
                              # clears the roof 1.53 m, 0.6 m ahead of the trunnion, to ~-13 deg)
SIGHT = [0, 0.22, -0.30]       # 2.6x scope camera; 0.22 (was 0.20) keeps the iron sight's front ears below the scope view
# FIXLIST 4 (user 2026-10-12: rounds miss the crosshair, the MG badly). The sight was 0.18 m left of the KwK and the
# guns' lines ran parallel to it (measured in game, -skztest=sight: MG 0.50 m right / 0.11 m low at every range).
# Now: sight 0.20 m straight above the KwK bore (clear view, candidate C), and both guns zeroed to cross the sight
# line at ZERO_RANGE including drop (vanilla AI ballistic tables: KPVT ~0.12 m, PKT ~0.20 m at 150 m).
# Slot Angles = "pitch yaw roll"; POSITIVE pitch = muzzle up, negative yaw = muzzle left (both checked with -skztest=sight).
import math
# FIXLIST 9 (user 2026-10-13): instead of a 1x zoom step, an IRON SIGHT on top of the KwK like the Integrity SPG-9:
# first turret sight = plain 3D SightsComponent looking through the rear ring + front blade (built on the gun model in
# prep_222.py, sight line IRON[1] above the bore), "change sights" switches to the 4x20 scope (fixed 2.6x).
# (A 1x/2.6x zoom pair needs max 2.61: SCR_SightsZoomFOVInfo counts int((max - base) / step) and 1.6/1.6 rounds to 0.)
SIGHT_ZOOM = (2.6, 2.6)
SIGHT_ZOOM_MAX = 2.6
IRON = INFO.get('iron_sight', {'height': 0.10, 'rear': -0.30, 'front': 0.60})
IRON_EYE = [0, IRON['height'], IRON['rear'] - 0.20]       # camera 20 cm behind the 7 cm ring (ring ~20 deg wide)
ZERO_RANGE = 150.0
COAX_BORE = [0.321, -0.005]      # coax bore vs v_gun_01 (right, up), measured
DROP = {'kwk': 0.118, 'coax': 0.196}
KWK_ANGLES = [math.degrees(math.atan((SIGHT[1] + DROP['kwk']) / ZERO_RANGE)), 0, 0]
COAX_ANGLES = [math.degrees(math.atan((SIGHT[1] - COAX_BORE[1] + DROP['coax']) / ZERO_RANGE)),
               -math.degrees(math.atan((COAX_BORE[0] - SIGHT[0]) / ZERO_RANGE)), 0]
# reticle: vanilla 4x20 duplex crosshair - the PP-61 had Cyrillic KPVT/PKT text (user 2026-10-12: no text in the sight)  # raised/left: the barrel showed in the lower right of the reticle view  # gunner sight camera relative to v_gun_01 (left of the barrel)
LEFT_ENTRY = [-1.05, 1.20, 0.45]      # get-in prompt for the driver, outside the left hull side
RIGHT_ENTRY = [1.05, 1.35, -0.40]     # get-in prompt for the gunner, right side by the turret
DRIVER_EXIT_CTX = [P['driver'][0], P['driver'][1] + 0.55, P['driver'][2] + 0.05]   # get-out prompt at the head
# FIXLIST 5 (user 2026-10-12): the real first-person eye is 1.48 m (measured, -skztest=drivereye), level with the top
# of the visor opening -> the driver only saw the ground. User picked the view from 8 cm lower (eye ~1.40 m, horizon
# in the middle of the slot). The hull bottom (0.59 m) leaves no room to move the floor, so the seat position drops.
DRIVER_DROP = 0.08
# User 2026-10-14 (DEV screenshot): the driver's PASGT helmet stuck ~8 cm out of the roof (helmet top 1.61 m measured,
# 10 deg / 7.5 cm / 10 cm gave helmet top 1.540 (still 1.7 cm in the roof skin) -> 13 deg / 9 cm / 13 cm.
# roof underside 1.523). Head down ~10.5 cm without the feet going through the floor: lean the seat back 10 deg (lifts
# the feet ~8 cm), drop it 7.5 cm more and move it 10 cm forward so the eye stays near the visor slot (opening made
# taller at the bottom in prep_222.py, steering wheel 2 cm lower for the hands).
DRIVER_LEAN, DRIVER_DROP2, DRIVER_FWD = 13, 0.09, 0.13   # lean: positive pitch = forward axis up (as weapon slots)

# Exterior riders (user 2026-10-12: "like the Ferret", no dependency): four seats on the wheel fenders, facing
# outward, seat type 4 (BRDM-2 graph "UniqueSeat") with our own anim set SK222_player.asi (vanilla BRDM-2 player set,
# idle swapped to a seated pose). Fender tops from blender/riders_heightmap.py: front 1.08 m (x 0.5..1.0,
# z 1.2..1.7), rear 1.00 m (x 0.8..1.0, z -1.3..-1.7). Position = character root, just above the fender top.
# (key, label, seat position, yaw, door index); the BRDM-2's hidden "Passenger" slot becomes the front-left rider.
RIDERS = [
    ('fl', 'Front Left', [-0.85, 1.10, 1.45], -90, 4),
    ('fr', 'Front Right', [0.85, 1.10, 1.45], 90, 5),
    ('rl', 'Rear Left', [-0.88, 1.02, -1.45], -90, 6),
    ('rr', 'Rear Right', [0.88, 1.02, -1.45], 90, 7),
]
RIDER_IDLE = '{37361DB03C5C9D05}Assets/Vehicles/Helicopters/UH1H/anm/p_UH-1H_passenger_idle_02.anm'
RIDER_CTX_OUT = 0.20          # "Climb On" prompt: this far outside the seat, 0.15 m above it
RIDER_EXIT_X = 1.55           # get-out spot on the ground beside the wheel


def v(p):
    return '%g %g %g' % tuple(p)


def add(p, d):
    return [round(a + b, 4) for a, b in zip(p, d)]


def write(rel, text):
    path = os.path.join(TPL, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8', newline='\n').write(text.lstrip('\n'))
    print('template', rel)


# ---------------------------------------------------------------- simple slot visual: steering wheel
write(VEH + 'VehParts/SK222_SteeringWheel.et', '''
GenericEntity {
 ID "534B000000000101"
 components {
  MeshObject "{534B000000000102}" {
   Object "{{ref:%sSK222_SteeringWheel.xob}}"
  }
  Hierarchy "{534B000000000103}" {
  }
 }
}
''' % ASSET)

# ---------------------------------------------------------------- wheels: vanilla BRDM-2 wheel logic, our meshes
for k, parent in (('L01', 'BRDM2_wheel_L01'), ('R01', 'BRDM2_wheel_R01'), ('L02', 'BRDM2_wheel_L02'),
                  ('R02', 'BRDM2_wheel_R02')):
    write(VEH + 'VehParts/SK222_Wheel_%s.et' % k, '''
GenericEntity : "{{ref:%sVehParts/Wheels/%s.et}}" {
 ID "4B42E71698F5739C"
 components {
  MeshObject "{4B42E716914465B9}" {
   Object "{{ref:%sSK222_Wheel_%s.xob}}"
  }
 }
}
''' % (BRDM, parent, ASSET, k))

# ---------------------------------------------------------------- big ammo boxes (user 2026-10-13: "increase the ammo
# capacity in both guns ... max fun and chaos"): vanilla boxes with 3x the rounds, same magazine wells, so vanilla
# 50/250 boxes from resupply still fit. Guns start with them; the trunk (turret reload source) holds them.
KWK_ROUNDS, MG_ROUNDS = 150, 750
KWK_BOX = 'Prefabs/Weapons/Magazines/SKZ_Box_KwK30_%drnd.et' % KWK_ROUNDS
MG_BOX = 'Prefabs/Weapons/Magazines/SKZ_Box_MG34_%drnd.et' % MG_ROUNDS
for path, parent, rounds, pid in ((KWK_BOX, 'Prefabs/Weapons/Magazines/Box_145x114_KPVT_50rnd_4API_1APIT.et', KWK_ROUNDS,
                                   '573227434F7A9B86'),
                                  (MG_BOX, 'Prefabs/Weapons/Magazines/Box_762x54_PK_250rnd_4Ball_1Tracer.et', MG_ROUNDS,
                                   '527AEA6AB91238E7')):
    write(path, '''
GenericEntity : "{{ref:%s}}" {
 ID "%s"
 components {
  MagazineComponent "{CA6BE4D6B4DAFD69}" {
   MaxAmmo %d
  }
 }
}
''' % (parent, pid, rounds))

# ---------------------------------------------------------------- weapons: vanilla KPVT / PKT logic, our models
write('Prefabs/Weapons/HeavyWeapons/SKZ_KwK30_KPVT.et', '''
GenericEntity : "{{ref:Prefabs/Weapons/HeavyWeapons/HMG_KPVT.et}}" {
 ID "534B000000000201"
 components {
  MeshObject "{CFBAA4B701F95D69}" {
   Object "{{ref:%sSK222_Gun.xob}}"
  }
  WeaponComponent "{CFBAA4B706BA66E8}" {
   components {
    MuzzleComponent "{50F64C4591CD7AA6}" {
     MagazinePosition InventoryStorageSlot "{B80A64F4C834E9CB}" {
      PivotID "slot_magazine"
      Offset 0 0 0
     }
     MagazineTemplate "{{ref:%s}}"
    }
   }
  }
 }
}
''' % (ASSET, KWK_BOX))
write('Prefabs/Weapons/MachineGuns/SKZ_MG34_Coax_PKT.et', '''
GenericEntity : "{{ref:Prefabs/Weapons/MachineGuns/PKM/MG_PKMT.et}}" {
 ID "534B000000000202"
 components {
  MeshObject "{CFBAA4B701F95D69}" {
   Object "{{ref:%sSK222_Coax.xob}}"
  }
  WeaponComponent "{CFBAA4B706BA66E8}" {
   components {
    MuzzleComponent "{50F64C4591CD7AA6}" {
     MagazineTemplate "{{ref:%s}}"
    }
   }
  }
 }
}
''' % (ASSET, MG_BOX))

# ---------------------------------------------------------------- turret: BRDM-2 turret logic (gunner, sights, KPVT + PKT)
write(VEH + 'VehParts/SK222_Turret.et', '''
Turret : "{{ref:%(brdm)sVehParts/Turrets/BRDM2_turret.et}}" {
 ID "51ACD0965653D003"
 components {
  MeshObject "{51ACD09C4E0B7D16}" {
   Object "{{ref:%(asset)sSK222_Turret.xob}}"
  }
  TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsVert %(elev)s
  }
  SKZ_TurretIronSightDefaultComponent "{534B000000000A20}" {
  }
  TurretComponent "{1D3DA71B9107070D}" {
   components {
    SightsComponent "{534B000000000A01}" {
     SightsPosition PointInfo "{534B000000000A02}" {
      PivotID "v_gun_01"
      Offset %(iron_eye)s
     }
     SightsPointFront PointInfo "{534B000000000A05}" {
      PivotID "v_gun_01"
      Offset %(iron_front)s
     }
     SightsPointRear PointInfo "{534B000000000A06}" {
      PivotID "v_gun_01"
      Offset %(iron_rear)s
     }
     SightsRanges {
      SightRangeInfo "{534B000000000A03}" {
       Range 0 300
       WeaponPosition PointInfo "{534B000000000A04}" {
       }
      }
     }
     ADSTime 0.3
     m_bForceSimpleDOF 1
    }
    SCR_2DSightsComponent "{510B377BF6023291}" {
     Enabled 0
    }
    SCR_2DSightsComponent "{534B000000000A10}" {
     SightsPosition PointInfo "{534B000000000A11}" {
      PivotID "v_gun_01"
      Offset %(sight)s
     }
     SightsPointFront PointInfo "{534B000000000A12}" {
      PivotID "v_gun_01"
      Offset %(sight_f)s
     }
     SightsPointRear PointInfo "{534B000000000A13}" {
      PivotID "v_gun_01"
      Offset %(sight_r)s
     }
     SightsFOVInfo SCR_SightsZoomFOVInfo "{534B000000000A14}" {
      m_fBaseZoom %(zoom_base)g
      m_fZoomMax %(zoom_max)g
      m_fStepZoomSize %(zoom_step)g
      m_fInterpolationSpeed 25
     }
     ADSTime 0
     CameraRecoilAmount 0
     m_sReticleTexture "{{ref:UI/Textures/Sights/4x20/4x201024_UI.edds}}"
     m_sReticleGlowTexture "{{ref:UI/Textures/Sights/4x20/4x201024_UI.edds}}"
     m_bHasIllumination 0
     m_fReticleTextureGlowAlpha 0
     m_fVignetteScale 0.847
     m_bShouldHideParentObject 0
     m_iAnimationDeactivationDelay 0
     m_fRotationScale 0.3
     m_fMovementScale 0.4
     m_fVignetteMoveSpeed 5
     m_fMotionBlurScale 0
     m_fObjectiveFov 23
     m_fObjectiveScale 0.77
     m_fReticleAngularSize 10
     m_fReticlePortion 1
     m_fReticleBaseZoom 2.6
     m_fMagnification 2.6
    }
   }
  }
  WeaponSlotComponent "{0AACE747111B1282}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    PivotID "v_gun_01"
    Offset 0 -0.3 -0.25
    Angles %(coax_ang)s
   }
   WeaponTemplate "{{ref:Prefabs/Weapons/MachineGuns/SKZ_MG34_Coax_PKT.et}}"
  }
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    PivotID "v_gun_01"
    Offset 0 0 0
    Angles %(kwk_ang)s
   }
   WeaponTemplate "{{ref:Prefabs/Weapons/HeavyWeapons/SKZ_KwK30_KPVT.et}}"
  }
 }
}
''' % {'brdm': BRDM, 'asset': ASSET, 'elev': '%g %g' % tuple(GUN_ELEVATION), 'sight': v(SIGHT),
       'sight_f': v(add(SIGHT, [0, 0, 0.8])), 'sight_r': v(add(SIGHT, [0, 0, -0.1])),
       'coax_ang': '%.4f %.4f 0' % tuple(COAX_ANGLES[:2]), 'kwk_ang': '%.4f %.4f 0' % tuple(KWK_ANGLES[:2]),
       'zoom_base': SIGHT_ZOOM[0], 'zoom_max': SIGHT_ZOOM_MAX, 'zoom_step': 0.5,
       'iron_eye': v(IRON_EYE), 'iron_front': v([0, IRON['height'], IRON['front']]),
       'iron_rear': v([0, IRON['height'], IRON['rear']])})

# ---------------------------------------------------------------- ammo storage: vanilla KPVT + PKT box props, inside our hull
# (BRDM-2 VehPart_BRDM2_AmmoStorage_PKMT_KVPT re-made with 222 positions: 4 x 50 rnd KPVT, 4 x 250 rnd PKT)
FLOOR = INFO['floor_z']
YB = INFO['y_bulk']
kpvt = [[-0.47, FLOOR + 0.07, YB + 0.14], [-0.47, FLOOR + 0.21, YB + 0.14], [-0.18, FLOOR + 0.07, YB + 0.14],
        [-0.18, FLOOR + 0.21, YB + 0.14]]
pkt = [[0.17, FLOOR + 0.08, YB + 0.12], [0.33, FLOOR + 0.08, YB + 0.12], [0.49, FLOOR + 0.08, YB + 0.12],
       [0.33, FLOOR + 0.24, YB + 0.12]]
children_k = ''.join('''   {
    ID "534B0000000003%02d"
    coords %s
    angles 0 90 0
   }
''' % (i + 1, v(p)) for i, p in enumerate(kpvt))
children_p = ''.join('''   {
    ID "534B0000000003%02d"
    coords %s
    angles 0 0 90
   }
''' % (i + 11, v(p)) for i, p in enumerate(pkt))
write(VEH + 'VehParts/SK222_AmmoStorage.et', '''
GenericEntity {
 ID "534B000000000300"
 components {
  MeshObject "{534B000000000330}" {
   Object "{{ref:Assets/Weapons/Ammo/Bullets/145x114/Case_145x114.xob}}"
   Materials {
    MaterialAssignClass "{534B000000000331}" {
     SourceMaterial "14_5x114"
     AssignedMaterial "{{ref:Common/Materials/Default_Transparent.emat}}"
    }
   }
  }
  SCR_DamageManagerComponent "{534B000000000332}" {
   "Additional hit zones" {
    SCR_DestructibleHitzone AmmoStorage {
     HZDefault 1
     IgnoreExplosions 1
     BaseDamageMultiplier 0
     m_pDestructionHandler SCR_DestructionBaseHandler "{534B000000000333}" {
     }
    }
   }
  }
  RplComponent "{534B000000000334}" {
  }
  Hierarchy "{534B000000000335}" {
  }
 }
 Flags 0x2 0x1
 {
  $grp GenericEntity : "{{ref:Prefabs/Vehicles/Wheeled/BTR70/VehParts/Magazines/VehPart_Magazine_PKMT.et}}" {
%s  }
  $grp GenericEntity : "{{ref:Prefabs/Vehicles/Wheeled/BTR70/VehParts/Magazines/VehPart_Magazine_KVPT.et}}" {
%s  }
 }
}
''' % (children_p, children_k))


# ---------------------------------------------------------------- base vehicle
def ctx(id_, name=None, pivot=None, offset=None, radius=None):
    """Override of an inherited BRDM-2 action context (by id)."""
    s = '    UserActionContext "%s" {\n' % id_
    if name:
        s += '     ContextName "%s"\n' % name
    s += '     Position PointInfo "{%s}" {\n' % CTX_POS[id_]
    if pivot is not None:
        s += '      PivotID "%s"\n' % pivot
    if offset is not None:
        s += '      Offset %s\n' % (offset if isinstance(offset, str) else v(offset))
    s += '     }\n'
    if radius is not None:
        s += '     Radius %g\n' % radius
    return s + '    }\n'


# BRDM-2 context id -> its Position PointInfo id, read from the extracted BRDM2_base.et (ids must match exactly)
BRDM_BASE = open(os.path.join(HERE, '..', 'recon', 'x_vanilla', 'Prefabs', 'Vehicles', 'Wheeled', 'BRDM2',
                              'BRDM2_base.et'), encoding='utf-8').read()
CTX_POS = {}
for m in re.finditer(r'UserActionContext "(\{[0-9A-F]{16}\})" \{.*?Position PointInfo "\{([0-9A-F]{16})\}"', BRDM_BASE, re.S):
    CTX_POS[m.group(1)] = m.group(2)

T = P['turret_pivot']
UI_IMAGE = 'UI/Textures/EditorPreviews/SdKfz222_Preview_UI.edds'
contexts = (
    # driver: get in from the left side, get out from the seat
    ctx('{627CD0BD4151C718}', pivot='Scene_Root', offset=LEFT_ENTRY, radius=0.6) +          # hatch_driver_hole
    ctx('{6672B03550B48DEA}', pivot='Scene_Root', offset=DRIVER_EXIT_CTX, radius=0.25) +    # hatch_driver_getOut
    ctx('{58F8DC78283E1DDE}', pivot='Scene_Root', offset=DRIVER_EXIT_CTX, radius=0.25) +    # hatch_driver_int
    ctx('{58F8DC78283E1E7B}', pivot='Scene_Root', offset=GONE) +                            # hatch_driver (no hatch)
    # gunner: get in from the right side by the turret (the BRDM-2 turret seat lists the *_hole contexts)
    ctx('{627CD0BD208FB11C}', pivot='Scene_Root', offset=RIGHT_ENTRY, radius=0.6) +         # hatch_commander_hole
    ctx('{6672B0355D7E4960}', pivot='Scene_Root', offset=GONE) +                            # hatch_commander_getOut
    ctx('{58F8DC78283E1DDB}', pivot='Scene_Root', offset=GONE) +                            # hatch_commander_int
    ctx('{58F8DC78283E1E77}', pivot='Scene_Root', offset=GONE) +                            # hatch_commander
    ctx('{58F8DC78283E1E35}', pivot='Scene_Root', offset=GONE) +                            # commander
    ctx('{58F8DC78283E1E36}', pivot='Scene_Root', offset=GONE) +                            # passenger
    ctx('{58F8DC78283E1E3D}', pivot='Scene_Root', offset=GONE) +                            # windshield handles
    ctx('{58F8DC78283E1E3E}', pivot='Scene_Root', offset=GONE) +
    ctx('{58F8DC78283E1E0E}', pivot='Socket_turret', offset=[0, 0.25, 0]) +                 # turret_01
    ctx('{58F8DC78283E1E0B}', pivot='Scene_Root', offset=[-0.62, 1.05, -1.75]) +            # fuel_cap_l
    ctx('{58F8DC78283E1E07}', pivot='Scene_Root', offset=[0.62, 1.05, -1.75]) +             # fuel_cap_r
    ctx('{58F8DC78283E1E01}', pivot='Scene_Root', offset=[-0.80, 1.20, -1.70]) +            # engine_lid
    ''.join(ctx(i, pivot='sk_wheel_' + k, offset=[0.18 * (1 if k[0] == 'R' else -1), 0, 0])
            for i, k in (('{58F8DC78283E1E02}', 'L01'), ('{58F8DC78283E1E1F}', 'R01'),
                         ('{58F8DC78283E1E18}', 'L02'), ('{58F8DC78283E1E1A}', 'R02'))) +
    ctx('{629CB462EE9F2642}', pivot='Scene_Root', offset=[0, 0.62, 2.40]) +                 # bumper_Front
    ctx('{629EA75932BD61F5}', pivot='Scene_Root', offset=[0, 0.90, -2.45])                  # bumper_Rear
)


def sid(seat, n):
    """Pinned id for our rider containers: 534B (SK) + seat + item."""
    return '{534B0000000020%d%d}' % (seat, n) if n < 10 else '{534B000000002%d%02d}' % (seat, n)


def side(pos):
    return -1 if pos[0] < 0 else 1


for i, (key, label, pos, yaw, door) in enumerate(RIDERS):
    contexts += '''    UserActionContext "%s" {
     UIInfo SCR_ActionContextUIInfo "%s" : "{7CD00B230573CAC6}Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/SCR_ActionContextUIInfo.conf" {
     }
     ContextName "sk_rider_%s"
     Position PointInfo "%s" {
      Offset %s
     }
     Radius 0.5
     Omnidirectional 1
    }
''' % (sid(i, 0), sid(i, 1), key, sid(i, 2), v([pos[0] + side(pos) * RIDER_CTX_OUT, pos[1] + 0.15, pos[2]]))

# get-on / get-off spots: one teleport door per rider, on the ground beside its wheel (door indices 4..7: the BRDM-2
# has 4 doors, ours are appended)
rider_doors = ''.join('''    CompartmentDoorInfo "%(d0)s" {
     EntryPositionInfo PointInfo "%(d1)s" {
      Offset %(p)s
      Angles 0 %(face)d 0
     }
     ExitPositionInfo PointInfo "%(d2)s" {
      Offset %(p)s
     }
     ExitTeleportPositionInfo PointInfo "%(d3)s" {
      Offset %(p)s
     }
     GetInTeleport 1
     GetOutTeleport 1
     GetOutAligningTeleport 1
     AccessibilitySettings CompartmentAccessibilityContext "%(d4)s" {
      BBHalfExtents 0.4 0.9 0.3
      TraceOffset 0 0.9 0
     }
    }
''' % {'d0': sid(i, 3), 'd1': sid(i, 4), 'd2': sid(i, 5), 'd3': sid(i, 6), 'd4': sid(i, 7),
       'p': v([side(pos) * RIDER_EXIT_X, 0.05, pos[2]]), 'face': -90 * side(pos)}
    for i, (key, label, pos, yaw, door) in enumerate(RIDERS))

# BRDM-2 door open/close prompts: the 222 has no animated hatches, they did nothing (user 2026-10-12) -> no context
NO_DOOR_PROMPTS = {'{50B8D5DDA17EB35D}': ('SCR_CompartmentDoorInfo', '{613CDD1F868BF900}', '{613CDD1F8F7AEA35}'),
                   '{50B8D5DD7BC767A1}': ('CompartmentDoorInfo', '{61446BF3179BA145}', '{61446BF3199BCDC0}')}


def no_door_prompts(door_id):
    _, open_id, close_id = NO_DOOR_PROMPTS[door_id]
    return '''     OpenDoorAction SCR_OpenVehicleDoorUserAction "%s" {
      ParentContextList {
       "sk_no_context"
      }
     }
     CloseDoorAction SCR_CloseVehicleDoorUserAction "%s" {
      ParentContextList {
       "sk_no_context"
      }
     }
''' % (open_id, close_id)


def rider_common(i, key, label, pos, yaw, door):
    return '''     PassengerPositionInfo EntitySlotInfo "%(pp)s" {
      PivotID ""
      Offset %(pos)s
      Angles 0 %(yaw)d 0
     }
     ForcedFreeLook 1
     SkipCharacterDoorAnimationsFromSeat 1
     SeatType 4
     DoorInfoList {
      %(door)d
     }
     UIInfo SCR_ActionUIInfo "%(ui)s" {
      Name "Rider (%(label)s)"
      m_sIconName "passenger"
     }
     BaseCoverage 0
     ContextName "sk_rider_%(key)s"
''' % {'pp': '{A1CB25848A3D93A8}' if i == 0 else sid(i, 8), 'pos': v(pos), 'yaw': yaw, 'door': door,
       'ui': '{50870A1DC44BA836}' if i == 0 else sid(i, 9), 'label': label, 'key': key}


# front-left rider = the inherited BRDM-2 "Passenger" slot (ids from BRDM2_base.et), so GM counts exactly 4 passengers
key, label, pos, yaw, door = RIDERS[0]
rider_slots = '''    CargoCompartmentSlot Passenger {
     CompartmentAction SCR_GetInUserAction "{5086DB209BDE8253}" {
      ParentContextList {
       "sk_rider_%(key)s"
      }
      UIInfo SCR_ActionUIInfo "{6264A101D770A218}" {
       Name "Climb On"
      }
      VisibilityRange 2
     }
     GetOutAction SCR_GetOutAction "{509D56667AFC4BD5}" {
      ParentContextList {
       "sk_rider_%(key)s"
      }
     }
     SwitchSeatAction SCR_SwitchSeatAction "{509D56667885A8DC}" {
      ParentContextList {
       "sk_rider_%(key)s"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{5D528254D8CE5491}" {
       ParentContextList {
        "sk_no_context"
       }
      }
      SCR_RemoveCasualtyUserAction "{61089D5E93B44D65}" {
       ParentContextList {
        "sk_rider_%(key)s"
       }
      }
     }
%(common)s     m_bIsWaterTight 0
    }
''' % {'key': key, 'common': rider_common(0, *RIDERS[0])}

for i, (key, label, pos, yaw, door) in enumerate(RIDERS[1:], 1):
    rider_slots += '''    CargoCompartmentSlot Rider_%(key)s {
     CompartmentUniqueName "sk_rider_%(key)s"
     CompartmentAction SCR_GetInUserAction "%(a0)s" {
      ParentContextList {
       "sk_rider_%(key)s"
      }
      UIInfo SCR_ActionUIInfo "%(a1)s" {
       Name "Climb On"
       m_sIconName "passenger"
      }
      VisibilityRange 2
      "Sort Priority" 9
     }
     GetOutAction SCR_GetOutAction "%(a2)s" {
      ParentContextList {
       "sk_rider_%(key)s"
      }
      UIInfo SCR_ActionUIInfo "%(a3)s" : "{6B098766DC92FCA3}Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetOut.conf" {
      }
      VisibilityRange 2
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "%(a4)s" {
      UIInfo SCR_ActionUIInfo "%(a5)s" {
       Name "#AR-Keybind_Eject"
       m_sIconName "getOutCommand"
      }
      "Sort Priority" 12
     }
     SwitchSeatAction SCR_SwitchSeatAction "%(a6)s" {
      ParentContextList {
       "sk_rider_%(key)s"
      }
      UIInfo SCR_ActionUIInfo "%(a7)s" : "{DE16A921564FEEE1}Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/ActionUIInfo_GetInPassenger.conf" {
      }
      VisibilityRange 5
      Duration 0.5
      "Sort Priority" 12
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "%(a8)s" {
       ParentContextList {
        "sk_rider_%(key)s"
       }
       UIInfo SCR_ActionUIInfo "%(a9)s" {
        Name "#AR-UserAction_RemoveCasualty"
        m_sIconName "use"
       }
       VisibilityRange 2
       Duration 1
       "Sort Priority" 8
       m_bExteriorOnly 1
      }
     }
%(common)s    }
''' % dict({'a%d' % n: sid(i, 10 + n) for n in range(10)}, key=key, common=rider_common(i, key, label, pos, yaw, door))

# seat type 4 = "UniqueSeat" in the BRDM-2 graph: own copy of the vanilla player anim set with a seated idle
asi = open(os.path.join(HERE, '..', 'recon', 'x_anim', 'BRDM2_player.asi'), encoding='utf-8').read()
old_idle = '{D000BF47FFA2E6C2}Assets/Vehicles/Wheeled/BRDM2/anm/p_BRDM2_passenger_idle.anm'
assert asi.count(old_idle) == 1, 'UniqueSeat idle line not found'
write(ASSET + 'Anims/SK222_player.asi', asi.replace(old_idle, RIDER_IDLE))

wheel_slots = ''.join('''    SCR_WheelSlotInfo %(slot)s {
     PivotID "sk_wheel_%(k)s"
     Angles 0 0 0
     Prefab "{{ref:%(veh)sVehParts/SK222_Wheel_%(k)s.et}}"
    }
''' % {'slot': s, 'k': k, 'veh': VEH} for s, k in (('Wheel_Front_Left', 'L01'), ('Wheel_Front_Right', 'R01'),
                                                  ('Wheel_Rear_Left', 'L02'), ('Wheel_Rear_Right', 'R02')))

proc = ''.join('''    ProcAnimParams "{534B0000000009%02d}" {
     ResourceName "{{ref:anims/proc/wheel_suspension.pap}}"
     BoneNames {
      %s
     }
    }
''' % (i, ' '.join('"%s"' % b for b in (['sk_wheel_' + k, 'sk_susp_' + k] + (['sk_rot_' + k] if k.endswith('01') else []))))
               for i, k in enumerate(('L01', 'R01', 'L02', 'R02')))
# FIXLIST 6: steering wheel on our own bone, turned by the vanilla steering proc anim (about local Y, steer x 6)
proc += '''    ProcAnimParams "{534B000000000910}" {
     ResourceName "{{ref:anims/proc/steering_wheel_placeholder.pap}}"
     BoneNames {
      "sk_steering_wheel"
     }
    }
'''


def axle(id_, wheel_id, diff, keys, susp_id, tyre_id, steer):
    return '''     Axle "%s" {
      Differential Differential %s : "{{ref:%sConfigs/VehicleSimulationDiff_BRDM2.conf}}" {
       Ratio %g
      }
      Suspension Suspension "%s" : "{{ref:%sConfigs/VehicleSimulationSuspension_BRDM2.conf}}" {
%s      }
      Tyre Tyre "%s" : "{{ref:%sConfigs/VehicleSimulationTire_BRDM2.conf}}" {
       LateralFriction %g
      }
      Wheel Wheel "%s" : "{{ref:%sConfigs/VehicleSimulationWheel_BRDM2.conf}}" {
       Radius %g
      }
      WheelPositions {
       WheelPosition Wheel_%s {
        PivotID "sk_wheel_%s"
       }
       WheelPosition Wheel_%s {
        PivotID "sk_wheel_%s"
       }
      }
     }
''' % (id_, diff, BRDM, AXLE_RATIO, susp_id, BRDM, ('       MaxSteeringAngle %g\n' % steer) if steer else '', tyre_id, BRDM,
       LATERAL_FRICTION, wheel_id, BRDM, WHEEL_RADIUS, keys[0], keys[0], keys[1], keys[1])


# FIXLIST 7 (user 2026-10-12): no brake lights - the two inherited BRDM-2 Light_Brake slots get no light prefab
base = '''
Vehicle : "{{ref:%(brdm)sBRDM2_base.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_VehicleSoundComponent "{55C2E66AD4EF2CA6}" {
   SoundPoints {
    SoundPointInfo Engine {
     Offset 0 1.0 -1.7
    }
    SoundPointInfo Horn {
     Offset 0 1.0 2.2
    }
    SoundPointInfo FuelTank {
     Offset 0 0.9 -1.2
    }
    SoundPointInfo Supplies {
     Offset 0 1.1 -0.9
    }
   }
   Wheels {
    VehicleWheelSound L_01 {
     SoundPoint PointInfo "{58F8DC78283E1FE5}" {
      PivotID "sk_wheel_L01"
     }
    }
    VehicleWheelSound R_01 {
     SoundPoint PointInfo "{58F8DC78283E1FFD}" {
      PivotID "sk_wheel_R01"
     }
    }
    VehicleWheelSound L_03 {
     SoundPoint PointInfo "{58F8DC78283E1FFE}" {
      PivotID "sk_wheel_L02"
     }
    }
    VehicleWheelSound R_03 {
     SoundPoint PointInfo "{58F8DC78283E1FF9}" {
      PivotID "sk_wheel_R02"
     }
    }
   }
  }
  MeshObject "{51DAA09FEFBFC0E7}" {
   Object "{{ref:%(asset)sSK222.xob}}"
  }
  RigidBody "{51DAA09FECF52BBF}" {
   Mass %(mass)d
   CenterOfMass %(com)s
  }
  SCR_BaseCompartmentManagerComponent "{20FB66C5DCB8DF72}" {
   DoorInfoList {
    SCR_CompartmentDoorInfo "{50B8D5DDA17EB35D}" {
     AIEntryPositionInfo PointInfo "{62CCBA18C77F90AE}" {
      Offset %(l_ground)s
     }
     AIJumpTargetPositionInfo PointInfo "{62CCBA1647D6BA63}" {
      Offset %(l_ground)s
     }
     ExitTeleportPositionInfo PointInfo "{6718A6D2A22B081E}" {
      PivotID "driver_get_in"
      Offset 0 0 0
     }
     GetInTeleport 1
     GetOutTeleport 1
%(no_door0)s    }
    CompartmentDoorInfo "{50B8D5DD7BC767A1}" {
     EntryPositionInfo PointInfo "{50B8D5DD78963937}" {
      PivotID "codriver_getin"
     }
     AIEntryPositionInfo PointInfo "{62CCBA17C80279C0}" {
      Offset %(r_ground)s
     }
     AIJumpTargetPositionInfo PointInfo "{62CCBA17C74BF9E1}" {
      Offset %(r_ground)s
     }
     ExitPositionInfo PointInfo "{50CCBE05CC872053}" {
      PivotID "codriver_getin"
     }
     ExitTeleportPositionInfo PointInfo "{6718A6D2A5A2A9F9}" {
      PivotID "codriver_getin"
      Offset 0 0 0
     }
     GetInTeleport 1
     GetOutTeleport 1
%(no_door1)s    }
%(rider_doors)s   }
   CompartmentSlots {
    PilotCompartmentSlot PilotCompartment {
     PassengerPositionInfo EntitySlotInfo "{A1CB25848A3D93A8}" {
      PivotID "driver_idle"
      Offset %(driver_drop)s
      Angles %(driver_lean)s 0 0
     }
    }
%(rider_slots)s   }
  }
  VehicleAnimationComponent "{50B803EAA459B0AF}" {
   AnimInjection AnimationAttachmentInfo "{50B803EA8AD25BC8}" {
    AnimInstance "{{ref:%(asset)sAnims/SK222_player.asi}}"
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "Sd.Kfz. 222"
    Description "Leichter Panzerspaehwagen (2 cm). Light armoured scout car, crew of two."
    m_Image "{{ref:%(ui)s}}"
    m_aAuthoredLabels {
     ENTITYTYPE_VEHICLE TRAIT_ARMOR TRAIT_ARMED TRAIT_PASSENGERS_SMALL VEHICLE_APC
    }
    m_aOccupantFillCompartmentTypes {
     PILOT TURRET
    }
   }
  }
  SCR_MotorExhaustEffectGeneralComponent "{58F8DC78283E1EED}" {
   EffectPosition EntitySlotInfo "{54A2A290B157C017}" {
    PivotID "v_exhaust_L"
    Offset 0 0 0
   }
  }
  SCR_VehicleBuoyancyComponent "{5ECC936F0C77E390}" {
   Enabled 0
  }
  BaseLightManagerComponent "{51E210F17D2534F7}" {
   LightSlots {
    SCR_LightSlot "{51E210F3BEAB0401}" {
     LightPrefab ""
    }
    SCR_LightSlot "{51E210F3A1E9D264}" {
     LightPrefab ""
    }
   }
  }
  SCR_WheeledDamageManagerComponent "{141326E9FD94FE40}" {
   "Additional hit zones" {
    SCR_FlammableHitZone Hull {
     m_pDestructionHandler SCR_DestructionBaseHandler "{5584C42C773FDFBF}" {
      m_sWreckModel "{{ref:%(asset)sSK222.xob}}"
     }
     m_vParticleOffset 0 1 0
    }
   }
  }
  VehicleWheeledSimulation "{731B26FCA2F19855}" {
   Simulation Wheeled "{4D8B26DEA5F25978}" {
    Engine Engine Engine : "{{ref:Prefabs/Vehicles/Core/Configs/Engines/Engine_GAZ41.conf}}" {
     MaxPower %(power)g
     MaxTorque %(torque)g
    }
    Axles {
%(axles)s    }
    Aerodynamics Aerodynamics "{5562A82E3F4CE5C2}" {
     ReferenceArea %(drag)g
    }
   }
  }
  CarProcAnimComponent "{A201E6A6F82F2CDA}" {
   Parameters {
%(proc)s   }
  }
  BaseVehicleNodeComponent "{20FB66C5B2237133}" {
   components {
    SCR_CarControllerComponent "{20FB66C5BC92275B}" {
     AirIntakes {
      PointInfo "{58F8DC78283E1F6D}" {
       Offset 0 1.45 -1.84
      }
      PointInfo "{58F8DC78283E1F6F}" {
       Offset -0.5 1.45 -1.84
      }
      PointInfo "{58F8DC78283E1F6E}" {
       Offset 0.5 1.45 -1.84
      }
     }
    }
   }
  }
  SCR_VehiclePerceivableComponent "{566CD04B8A6107DD}" {
   "Additional aim points" {
    AimPoint "{5A448CE484C5A9D6}" {
     AimPointPosition AttachPoint "{5A449D943A64878C}" {
      Offset 0 1.0 0
     }
    }
   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo Turret {
     Prefab "{{ref:%(veh)sVehParts/SK222_Turret.et}}"
    }
    RegisteringComponentSlotInfo CommanderTurret {
     Enabled 0
    }
    SCR_WheelSlotInfo Wheel_small_1 {
     Enabled 0
    }
    SCR_WheelSlotInfo Wheel_small_2 {
     Enabled 0
    }
    SCR_WheelSlotInfo Wheel_small_3 {
     Enabled 0
    }
    SCR_WheelSlotInfo Wheel_small_4 {
     Enabled 0
    }
%(wheels)s    EntitySlotInfo ShadowAO {
     Enabled 0
    }
    RegisteringComponentSlotInfo AmmoStorage {
     Prefab "{{ref:%(veh)sVehParts/SK222_AmmoStorage.et}}"
    }
    EntitySlotInfo SteeringWheel {
     PivotID "sk_steering_wheel"
     Prefab "{{ref:%(veh)sVehParts/SK222_SteeringWheel.et}}"
    }
   }
  }
  ActionsManagerComponent "{C97BE5489221AE18}" {
   ActionContexts {
%(contexts)s   }
  }
 }
}
''' % {'brdm': BRDM, 'asset': ASSET, 'veh': VEH, 'mass': MASS, 'com': v(COM), 'ui': UI_IMAGE,
       'l_ground': v([LEFT_ENTRY[0] - 0.3, 0, LEFT_ENTRY[2]]), 'r_ground': v([RIGHT_ENTRY[0] + 0.3, 0, RIGHT_ENTRY[2]]),
       'axles': axle('{4D8B26DF957A8E1C}', '{4D8B26DFFE211745}', 'Diff_01', ('L01', 'R01'), '{4D8B26DFF8859A7B}',
                     '{55A54B49B3B43E77}', STEER_ANGLE) +
                axle('{4D8B26DF8CF2F3D8}', '{4D8B26DF30A4E4D7}', 'Diff_02', ('L02', 'R02'), '{4D8B26DF2B10AE05}',
                     '{55A54B49B6930E8E}', 0),
       'proc': proc, 'wheels': wheel_slots, 'contexts': contexts, 'power': ENGINE_POWER, 'torque': ENGINE_TORQUE, 'drag': DRAG_AREA,
       'no_door0': no_door_prompts('{50B8D5DDA17EB35D}'), 'no_door1': no_door_prompts('{50B8D5DD7BC767A1}'),
       'rider_doors': rider_doors, 'rider_slots': rider_slots, 'driver_drop': v([0, -DRIVER_DROP - DRIVER_DROP2, DRIVER_FWD]), 'driver_lean': DRIVER_LEAN}
write(VEH + 'SdKfz222_base.et', base)

# ---------------------------------------------------------------- faction variants (crew + Game Master / spawn data)
FACTIONS = {
    'US': ('Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et', 'FACTION_US'),
    'USSR': ('Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Crew.et', 'FACTION_USSR'),
    'FIA': ('Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_Crew.et', 'FACTION_FIA'),
}
for f, (crew, label) in FACTIONS.items():
    # the gunner's default occupant lives in the turret prefab: one turret per faction
    write(VEH + 'VehParts/SK222_Turret_%s.et' % f, '''
Turret : "{{ref:%(veh)sVehParts/SK222_Turret.et}}" {
 ID "51ACD0965653D003"
 components {
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     m_DefaultOccupantData SCR_DefaultOccupantData "{59BA9CCCB82D651B}" {
      m_sDefaultOccupantPrefab "{{ref:%(crew)s}}"
     }
    }
   }
  }
 }
}
''' % {'veh': VEH, 'crew': crew})
    write(VEH + 'SdKfz222_%s.et' % f, '''
Vehicle : "{{ref:%(veh)sSdKfz222_base.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_BaseCompartmentManagerComponent "{20FB66C5DCB8DF72}" {
   CompartmentSlots {
    PilotCompartmentSlot PilotCompartment {
     m_DefaultOccupantData SCR_DefaultOccupantData "{62F6EC99F0A046DC}" {
      m_sDefaultOccupantPrefab "{{ref:%(crew)s}}"
     }
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    IconSetName "%(f)s"
    m_sFaction "%(f)s"
    m_aAutoLabels {
     %(label)s SIZE_M
    }
   }
  }
  SCR_UniversalInventoryStorageComponent "{607E9AA3D83AA29D}" {
   MultiSlots {
    MultiSlotConfiguration "{534B000000001001}" {
     SlotTemplate InventoryStorageSlot kpvt {
      Prefab "{{ref:%(kwk_box)s}}"
     }
     NumSlots 4
    }
    MultiSlotConfiguration "{534B000000001002}" {
     SlotTemplate InventoryStorageSlot pkt {
      Prefab "{{ref:%(mg_box)s}}"
     }
     NumSlots 2
    }
   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo Turret {
     Prefab "{{ref:%(veh)sVehParts/SK222_Turret_%(f)s.et}}"
    }
   }
  }
  SCR_VehicleFactionAffiliationComponent "{5882CBD9AC741CEC}" {
   "faction affiliation" "%(f)s"
  }
 }
}
''' % {'veh': VEH, 'crew': crew, 'f': f, 'label': label, 'kwk_box': KWK_BOX, 'mg_box': MG_BOX})

# ---------------------------------------------------------------- entity catalogs (spawn menu + Game Master)
LISTS = {'US': '{60569780DE4EE17A}', 'USSR': '{605697836F02AFD9}', 'FIA': '{60569783D4C68630}'}
for f, list_id in LISTS.items():
    write('Configs/EntityCatalog/%s/!Vehicles_EntityCatalog_%s.conf' % (f, f), '''
SCR_EntityCatalogMultiList {
 m_aMultiLists {
  SCR_EntityCatalogMultiListEntry "%s" {
   m_aEntities {
    SCR_EntityCatalogEntry "{{{id}}}" {
     m_sEntityPrefab "{{ref:%sSdKfz222_%s.et}}"
     m_aEntityDataList {
      SCR_EntityCatalogEditorData "{{{id}}}" {
      }
      SCR_EntityCatalogSpawnerData "{{{id}}}" {
       m_eSlotTypes VEHICLE_MEDIUM
      }
     }
    }
   }
  }
 }
}
''' % (list_id, VEH, f))
