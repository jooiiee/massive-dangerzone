"""Writes the gen.py templates for the Rally Rebels (Bunkern Vehicles Mods), then renders them into the addon:
S105 Rally Rebel (WCS matte black), S105 Rally Rebel (Orange), S1203 Rally Rebel (orange), S1203 Rally Rebel (Black),
S1203 Rally Rebel No-Tail (orange / Black: cargo van, rear gunner on an ammo crate stack, liftgate removed, rally engine).

usage: python gen_prefabs.py          (run from anywhere; paths are fixed below)

All positions live here (vehicle space of the S105: x right, y up, z forward, metres).
Tweak -> rerun -> validate (wb.ps1 BVM_ValidatePlugin) -> game test (game_test.ps1 -Flag bvmtest).
"""
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TPL = os.path.join(HERE, 'templates')
MOD = r'C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\Bunkern Modded WZ Vehicles'
GEN = r'E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-import\scripts\gen.py'
TSV = os.path.join(HERE, 'guids_ref.tsv')

REBEL = 'Prefabs/Vehicles/Wheeled/S105/BVM_S105_rally_Rebel.et'
MOUNT = 'Prefabs/Vehicles/Wheeled/S105/VehParts/BVM_S105_MG_Mount_M249.et'
M249 = 'Prefabs/Weapons/MachineGuns/M249/BVM_MG_M249_Mounted.et'
MG_SLOT = 'BVM_GunnerMG'
NAME = 'S105 Rally Rebel'
REBEL_ORANGE = 'Prefabs/Vehicles/Wheeled/S105/BVM_S105_rally_Rebel_Orange.et'
NAME_ORANGE = 'S105 Rally Rebel (Orange)'
S1203_REBEL = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel.et'
S1203_NAME = 'S1203 Rally Rebel'
S1203_REBEL_BLACK = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_Black.et'
S1203_NAME_BLACK = 'S1203 Rally Rebel (Black)'
S1203_MOUNT = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_S1203_MG_Mount_M249.et'
SPOILER = 'Prefabs/Vehicles/Wheeled/S105/VehParts/S105_Spoiler.et'   # WCS rally wing
NOTAIL = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail.et'
NOTAIL_NAME = 'S1203 Rally Rebel No-Tail'
NOTAIL_BLACK = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail_Black.et'
NOTAIL_NAME_BLACK = 'S1203 Rally Rebel No-Tail (Black)'
NOTAIL_MK19 = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail_Mk19.et'
NOTAIL_MK19_NAME = 'S1203 Rally Rebel No-Tail Mk19'
NOTAIL_MK19_BLACK = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail_Mk19_Black.et'
NOTAIL_MK19_NAME_BLACK = 'S1203 Rally Rebel No-Tail Mk19 (Black)'
MK19_MOUNT = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_S1203_MG_Mount_Mk19.et'
# the Jackal's Mk19 from the Bunkern Assault Vehicle Pack (dependency 56E9F72098FEB393, user choice 2026-10-12): working
# fire (own non-replicated grenade), belt box, sights - used as-is so it behaves and aims like on the Jackal
MK19_WEAPON = 'Prefabs/Weapons/HeavyWeapons/JMK_HGL_Mk19_Pintle.et'
MK19_BOX = 'Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et'
REAR_MOUNT = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_S1203_RearMG_Mount_M249.et'
REAR_SLOT = 'BVM_RearMG'
PROP_CRATE = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Prop_AmmoCrate.et'     # vanilla wooden ammunition crate
PROP_AMMOBOX = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Prop_AmmoBox556.et'  # vanilla 5.56 ammo box
PROP_STOOL = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Prop_Stool.et'         # vanilla metal stool (no longer used)
PROP_CAN = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Prop_AmmoCan762.et'      # vanilla 7.62 ammo can (bench feet)
BENCH = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_S1203_RearBench.et'         # rear-facing bench, 2 seats
BENCH_SLOT = 'BVM_Bench'
COMPASS = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Compass.et'
COMPASS_CARD = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_CompassCard.et'
COMPASS_DIR = 'Assets/Vehicles/Wheeled/S1203/Compass/'
COMPASS_SLOT = 'BVM_Compass'
PROP_GUNPLATE = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Prop_GunPlate.et'   # vanilla M252 mortar baseplate (steel)
PROP_BRACE = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_Prop_SteelBrace.et'    # vanilla flat steel bar (debris)

# ---------------------------------------------------------------- GM spawn icons (1:1, from the photo test)
# Set ICON_DIST to the distance the user picked ('6m', '8m', '10m'): the 1:1 crops from DevTools/icons/1x1 are copied
# into the addon as *_UI.png, BVM_AssetImportPlugin builds them (wb.ps1 -Plugin BVM_AssetImportPlugin), and once their
# .edds metas exist the prefabs get m_Image.
ICON_DIST = '4m'   # user approved the 4 m villa photos (spot 2), 2026-10-12
ICON_DIR = 'UI/Textures/EditorPreviews/Vehicles/Wheeled/'

# ---------------------------------------------------------------- paint (MatPBRMulti tint layer 1 = car paint)
# orange: no vanilla 'orange' preset exists for the S105/S1203 (closest: their 'yellow'); user picks from screenshots
ORANGE = (0.22, 0.06, 0.008)
ORANGE_2 = (0.30, 0.09, 0.012)   # S1203 second paint layer (lighter faded panels)
# high gloss ("well polished"): low roughness, almost no orange-peel normal, no dirt/mud
GLOSS = dict(Roughness_1=0.04, DetNormal_1=0.05, DirtOpacity=0, MudOpacity=0)
# black = the WCS Rally 'matte black' (S105_Body_Black.emat): paint 0 0 0 with DirtOpacity 0.41
BLACK = (0, 0, 0)
BLACK_DIRT = 0.41

# ---------------------------------------------------------------- positions
# 6T5 cradle origin in the car: on the dash in front of the co-driver (gun grip ~0.47 m behind it)
MOUNT_POS = (0.34, 0.98, 0.95)
# where the gunner's character root goes = S105 bone codriver_idle (measured in game), SeatType 1 pose
GUNNER_SEAT = (0.341, 0.5067, 0.1954)
# aim camera (turret SightsComponent), from bone v_mount_pitch. The vanilla 6T5 value (0 0.132 -0.4175) is for the PKM
# and lands on the M249's rear sight drum. z = M249 eye bone; y chosen in game from 0.1270-0.1330 side by side
# (-bvmtest=sight, 2026-10-10): at 0.1285 the front hood sits concentric in the rear aperture (user confirmed)
SIGHT_POS = (0, 0.1285, -0.479)
# gun swing to the windshield pillars (user 2026-10-12; measured with -bvmtest=yaw, ADS screenshots every 2 deg):
# left = toward the driver (negative). S105: left pillar crosses the sight at -46; S1203: at -33.
# Right: the gunner sits beside the right pillar, the line of fire is clear to ~85 deg (barrel tip near the pillar)
TURRET_YAW = (-45, 80)
S1203_TURRET_YAW = (-32, 80)
TURRET_PITCH = (-8, 12)     # degrees down/up
# the old co-driver seat (Passenger_r01) becomes the rear middle seat: offset from the rear-left seat bone
MIDDLE_SEAT_PIVOT = 'passangerL_idle'
MIDDLE_SEAT_OFFSET = (0.3546, 0.0, 0.0)   # passangerL_idle is at x -0.3546 (measured)
MIDDLE_CONTEXT = (0.0, 0.55, -0.58)   # its interior interaction point (was 0.4 0.5173 0.2478)

# ---------------------------------------------------------------- S1203 positions (vehicle space of the S1203)
# gunner = S1203 bone codriver_idle; mount at the same offset from the seat as in the S105 (gun over the dash)
S1203_GUNNER_SEAT = (0.45, 0.90, 1.10)          # S1203 bone codriver_idle (probe 2026-10-11)
# same offset from the seated gunner as on the S105 (MOUNT_POS - GUNNER_SEAT), so pose and grip are identical
S1203_MOUNT_POS = tuple(round(a + b - c, 4) for a, b, c in zip(S1203_GUNNER_SEAT, MOUNT_POS, GUNNER_SEAT))
# the S1203's own co-driver seat is DROPPED (user 2026-10-11: no middle seat, the gunner takes the co-driver spot).
# An inherited compartment cannot be removed, so the Rebels use our copies of the vanilla S1203_base /
# S1203_transport_base without Passenger_r01 (sources in gen/vanilla_src; refresh them after a game update).
S1203_BASE = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_base.et'
S1203_TRANSPORT = 'Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_transport_base.et'
# WCS rally wing on the rear roof edge (S105 placement: 0 0.9166 -1.9009, 5.9474 deg on the trunk lid)
# roof profile (probe 2026-10-11): flat ~1.84-1.86 at x=0, ~1.78 at x=0.6; rear edge z ~-1.7, then the rear window.
# Wing foot (its origin) on the roof, slightly in from the edge; roof is level there, so no tilt.
S1203_SPOILER_POS = (0.0, 1.79, -1.55)
S1203_SPOILER_ANG = (0.0, 0.0, 0.0)

# ---------------------------------------------------------------- S1203 No-Tail (user 2026-10-12, photo of a van with a
# rear-facing MG): cargo van (no rear benches), one rear seat = the rear gunner's stool, second M249 on an ammo box
# facing rearwards, rear door removed, double trunk ammo, orange + black like the other vans, wing, rally performance.
# Base = our S1203_base copy (no co-driver seat; the vanilla cargo van's supply-crate visuals would fill the gun bay).
NOTAIL_FLOOR_Y = 0.53    # cargo floor: the vanilla cargo van's supply crates stand at v_body 0.1077 (v_body y 0.4206)
CRATE_H, AMMOBOX_H, STOOL_H = 0.333, 0.193, 0.509   # model heights (xob bounding boxes)
# gun stand (user 2026-10-13: rear gunner sat too high, no view): two wooden ammunition crates pushed back to 3 cm from the
# rear panel (inner face z -1.995 at y 0.9, trace 2026-10-12; sill top y 1.106), the 5.56 box on top removed, the gun
# cradle sunk into the top crate so its fixed base (the black part on the box top) is hidden
NOTAIL_REAR_WALL_Z = -1.995
CRATE_BACK, CRATE_HALF_W = 0.264, 0.417 # EquipmentBoxWooden_Ammunition_01.xob: z -0.264..0.274, x +-0.417
CRATE2_YAW = 1.5                        # the top crate sits a hair askew (4 deg left 6 cm between its corners)
# the rear panel leans in (rearshots traces 2026-10-13: inner face z -2.046 at y 0.58, -2.024 at 0.72, -2.003 at 0.85,
# -1.996 at 0.89, -1.975 at 1.02, sill lip -1.936 at 1.18): each crate's closest point is its top back edge
CRATE1_LIMIT, CRATE1_GAP = -2.003, 0.015    # panel at the bottom crate's top edge (y 0.863)
CRATE2_LIMIT, CRATE2_GAP = -1.932, 0.01     # sill lip at the top crate's top edge (y 1.196)
import math
_c2_back = CRATE_BACK * math.cos(math.radians(CRATE2_YAW)) + CRATE_HALF_W * math.sin(math.radians(CRATE2_YAW))
CRATE1_Z = round(CRATE1_LIMIT + CRATE1_GAP + CRATE_BACK, 4)
CRATE2_Z = round(CRATE2_LIMIT + CRATE2_GAP + _c2_back, 4)
NOTAIL_REAR_Z = CRATE2_Z
REAR_SINK = 0.04                        # cradle origin below the top crate's lid (6T5 base: y -0.027 .. ~0.04)
REAR_MOUNT_POS = (0.0, round(NOTAIL_FLOOR_Y + 2 * CRATE_H - REAR_SINK, 4), NOTAIL_REAR_Z)
# the rear gunner faces rearwards: same offset from his gun as the front gunners, turned 180 deg about the vertical
_g = [a - b for a, b in zip(GUNNER_SEAT, MOUNT_POS)]
REAR_GUNNER = (round(REAR_MOUNT_POS[0] - _g[0], 4), round(REAR_MOUNT_POS[1] + _g[1], 4), round(REAR_MOUNT_POS[2] - _g[2], 4))
# the rear gunner sits on the brown 5.56 ammo box (user 2026-10-13), top 2 cm above his seat position (box 2 cm into the
# floor; seated, the hips sit ~0.08 above the position)
REAR_SEATBOX_POS = (REAR_GUNNER[0], round(REAR_GUNNER[1] - AMMOBOX_H + 0.02, 4), round(REAR_GUNNER[2] + 0.05, 4))
# rear bench (user 2026-10-13, UAZ-452 transport style): against the front wall (behind the front seats), passengers facing
# rearwards, 2 seats. Model: vanilla M151A2 rear bench (m151a2_bench.xob: x +-0.531, y 0.639..1.291, z -1.657 (back)
# .. -1.049, bones passenger_01/02_idle at x -+0.31, y 0.8775, z -1.178), turned 180 deg, standing on two 7.62 ammo cans.
NOTAIL_FRONT_WALL_Z = 0.656             # front wall behind the front seats (rearshots traces: z 0.656-0.663 at y 0.65-1.1)
CAN_H = 0.103                           # AmmoBox_762x54_440rnd.xob height
BENCH_POS = (0.0, round(NOTAIL_FLOOR_Y + CAN_H - 0.639, 4), round(NOTAIL_FRONT_WALL_Z - 0.01 - 1.657, 4))
BENCH_MID_Z = round(BENCH_POS[2] + 1.353, 4)    # bench centre (local z -1.353) in vehicle space
# dash compass (user 2026-10-13, copy of the Jackal's). Placement picked by the user 2026-10-14 from in-game candidates
# (-bvmtest=compass): on the padded dash top above the gauges (trace: top y 1.3377 at x -0.327, z 1.70), face tilted back
# 50 deg (prefab Angles -50 0 0), housing back (local z +0.035) on that surface
S1203_COMPASS_POS = (-0.327, 1.3645, 1.6775)
S1203_COMPASS_ANG = (-50, 0, 0)
# roof seat (user 2026-10-14, relayed by the pack session): all S1203 Rally Rebel vans, a passenger sitting on the front of
# the roof, legs hanging down in front of the windscreen, between driver and gunner. Roof at x 0 (probe 2026-10-11):
# y 1.918 at z 0.6, 1.906 at 1.0, 1.870 at 1.4, front edge ~z 1.5 (y ~1.83), then the windscreen face slopes down/forward
# (y 1.707 at z 1.6, 1.583 at 1.7). Rear-passenger pose (SeatType 4): hips ~0.06 above the position, knees ~0.4 ahead,
# feet ~0.33 ahead and 0.30 below the hips -> hips 0.2 m behind the edge so the feet clear the windscreen face.
ROOF_SEAT = 'Prefabs/Vehicles/Wheeled/S1203/VehParts/BVM_S1203_RoofSeat.et'
ROOF_SLOT = 'BVM_RoofSeat'
ROOF_SEAT_POS = (0.0, 1.885, 1.28)      # passenger position (vehicle space; the part sits at the vehicle origin)
ROOF_SEAT_TYPE = 4
# get-in prompt on the front edge of the roof, where the rider sits (user 2026-10-14 marked it on a screenshot; first it
# was at the grille, y 1.0 z 2.35, with the engine's tiny default radius and could not be reached); vanilla doors: Radius 0.5
ROOF_DOOR = (0.0, 1.84, 1.52)
ROOF_PROMPT_RADIUS = 0.5
ROOF_EXIT = (0.0, 0.0, 3.1)             # get-in / get-out point on the ground in front of the van
REAR_ENTRY = (0.0, 0.0, -2.75)      # get-in / get-out point behind the van (vehicle space, on the ground)
REAR_TURRET_YAW = (-35, 35)         # through the rear opening (to be measured with a swing test)
REAR_TURRET_PITCH = (-8, 8)         # the roof is low over the gun
# S1203 graph seat pose of the rear gunner: 1 = co-driver (legs stretched: shins went into the bottom crate once the gun
# was lowered, 2026-10-13), 4 = rear middle passenger (feet ~0.2 m closer to the body)
REAR_SEAT_TYPE = 4
NOTAIL_HIDE_BONES = ['v_door_rear', 'v_rear_hinge_L', 'v_rear_hinge_R']   # liftgate + its gas struts
# rally drivetrain of ALL S1203 Rally Rebel vans (user 2026-10-12: same tuned performance for the Rebel, Black and the
# No-Tails; before that the Rebel vans had the vanilla S1203 figures 47 hp / 97 Nm, 4 gears, diff 6.125).
# WCS S105 rally recipe (rev-happy engine, 6 gears, WCS rally tyres) scaled to the heavier van.
NOTAIL_ENGINE = dict(Inertia=0.1, MaxPower=170, MaxTorque=250, RpmMaxPower=7500, RpmMaxTorque=5500, Steepness=4,
                     Friction=38, RpmRedline=8500, RpmMax=9000)
NOTAIL_GEARS = (3.8, 2.12, 1.571, 1.261, 1.08, 0.94)
NOTAIL_DIFF = 4.1
NOTAIL_CLUTCH = 450

# ---------------------------------------------------------------- trunk (user)
# first aid: the S105's own 'Bandages' slot (vanilla 2 x FieldDressing_USSR_01) raised to N_DRESSING (user 2026-10-11;
# the MedicalKit_01 boxes were the wrong item)
N_DRESSING, N_WRENCH, N_GRENADE, N_BOX = 5, 1, 15, 15
# vanilla way to pre-fill a vehicle (the S105's 2 bandages): MultiSlots on the trunk storage, one entry per item type.
# (InitialInventoryItems on the vehicle storage manager spawns nothing for vehicles - tested 2026-10-10.)
TRUNK = [('Wrench', 'Prefabs/Items/Equipment/Kits/RepairKit_01/RepairKit_01_wrench.et', N_WRENCH),
         ('GrenadesM67', 'Prefabs/Weapons/Grenades/Grenade_M67.et', N_GRENADE),
         ('BoxesM249', 'Prefabs/Weapons/Magazines/Box_556x45_M249_200rnd_4Ball_1Tracer.et', N_BOX)]   # 3000 rounds
TRUNK_VOLUME = 60000   # vanilla S105 50000; the load above is ~38500
N_BOX_NOTAIL = 2 * N_BOX   # No-Tail: double the M249 ammo (user 2026-10-12)
# No-Tail Mk19 (user 2026-10-12): front gunner gets the Mk19, M249 ammo back to 15 boxes (rear gun), plus 25 Mk19 boxes
N_BOX_MK19_VAN, N_MK19_BOX = N_BOX, 25
MK19_VOLUME = 330000       # 25 Mk19 boxes are 8000 each; vanilla S1203 trunk 250000
# Mk19 on the 6T5 dash cradle: weapon root on v_mount_pitch so it elevates with the cradle; placed so its spade grips
# (Mk19.xob v_hand targets: y 0.2533, z -0.6302, x1.3 entity scale) sit where the PKM/M249 grips are (6T5 snap_hand
# bones, mid (-0.02 0.082 -0.50) = (-0.02 -0.03 -0.459) from v_mount_pitch) - the seated gunner's hands go there
# (the weapon prefab's 'scale 1.3' is NOT applied to a slot-attached weapon - bounds in game = unscaled model)
# then pushed 24 cm back (user pick 2026-10-12, -bvmtest=mk19place): at the old spot the pintle base hung in front of the
# cab-over front panel; 24 cm puts it just inside the windshield bottom, grips just in front of the gunner's chest
MK19_SCALE = 1.3
MK19_PUSH_BACK = 0.16   # 0.24 first; user 2026-10-13: 8 cm forward again, its ammo box clipped the bodywork
# 12 cm up (user 2026-10-13: it clipped the dashboard) - the gun's pintle rod then stands on a welded steel plate
MK19_RAISE = 0.12
_MK19_FWD = round(-0.459 + 0.6302 * MK19_SCALE - MK19_PUSH_BACK, 4)   # pintle ahead of the 6T5 swivel (0.2003)
# swivel under the pintle (user 2026-10-13: pintle and plate socket did not align - the gun turned about the hidden
# cradle 20 cm behind the pintle): the mount moves forward by that much and the gun back on it, so the gun stays put
MK19_ON_PITCH = (0.0, round(-0.03 - 0.2533 * MK19_SCALE + MK19_RAISE, 4), 0.0)
MK19_MOUNT_POS = (S1203_MOUNT_POS[0], S1203_MOUNT_POS[1], round(S1203_MOUNT_POS[2] + _MK19_FWD, 4))
# the old 6T5 (PKM) cradle the Mk19 hangs on is hidden (user 2026-10-13: "old mounting bracket"): transparent material on
# all its slots (names from 6T5_vehicle.xob) - the mesh bones stay, they carry the swivel/elevation and the weapon slot
# Mk19 elevation (user 2026-10-13: must aim further down; the M249 mount's -8/+12 was inherited). With the swivel at the
# pintle the rear lifts when aiming down and drops toward the dash when aiming up - checked with -bvmtest=mk19shots
MK19_PITCH = (-30, 10)   # -20 first; user 2026-10-14 (via pack E8 probe): still not far enough down -> -30
MK19_HIDE_CRADLE = ['body_4DCA5160040E0F0D', 'welds_3093B434F2900050', 'Tripod_6T5', 'Color_palette_01_BF1BC94A0DE4398F']
# rod bottom (= Mk19 root) in vehicle space was y 1.126 before the raise; it sits 0.20 m ahead of the yaw bone (z 1.8136)
# and sweeps x 0.34..0.65, z 1.85..2.01 over the -32/+80 swing -> plate centred on that arc, its top at the rod bottom
MK19_ROD_Y = round(1.126 + MK19_RAISE, 4)
GUNPLATE_TOP = 0.019                       # M252_Baseplate.xob top above its origin (plate 0.50 x 0.50, 9 cm thick)
# the plate's socket (M252 base, at the model origin) right under the pintle = the swivel axis (6T5 jaw bone z -0.041)
GUNPLATE_POS = (MK19_MOUNT_POS[0], round(MK19_ROD_Y - GUNPLATE_TOP, 4), round(MK19_MOUNT_POS[2] - 0.041, 4))
BRACE_LEN = 0.39                           # FragmentMetal_dbr_03.xob flat bar, length along z



def v(p):
    return '%g %g %g' % tuple(round(a, 4) + 0.0 for a in p)   # +0.0: no '-0'


def sub(a, b):
    return [x - y for x, y in zip(a, b)]


def write(rel, text):
    path = os.path.join(TPL, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8', newline='\n').write(text.lstrip('\n'))


shutil.rmtree(TPL, ignore_errors=True)
trunk_refs = ''.join('''    MultiSlotConfiguration "{6A840E71000003%02d}" {
     SlotTemplate InventoryStorageSlot %s {
      Prefab "{{ref:%s}}"
     }
     NumSlots %d
    }
''' % (i + 11, name, prefab, n) for i, (name, prefab, n) in enumerate(TRUNK)).rstrip('\n')

# ---------------------------------------------------------------- mounted M249 (pintle weapon)
write(M249, '''
GenericEntity : "{{ref:Prefabs/Weapons/MachineGuns/M249/MG_M249.et}}" {
 ID "CFBAA4B725411E45"
 components {
  WeaponComponent "{CFBAA4B706BA66E8}" {
   components {
    MuzzleComponent "{50F64C4591CD7AA6}" {
     WeaponAimModifiers {
      SCR_RecoilForceAimModifier "{6A840E7100000101}" : "{{ref:Prefabs/Weapons/Core/Configs/AimModifiers/RecoilForceAimModifier_MountedPKM.conf}}" {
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

# ---------------------------------------------------------------- gunner pintle (vanilla UAZ 6T5, seated gunner)
gunner_offset = sub(GUNNER_SEAT, MOUNT_POS)
write(MOUNT, '''
Turret : "{{ref:Prefabs/Vehicles/Wheeled/UAZ469/VehParts/WeapMounts/UAZ469_weapon_mount_6T5_base.et}}" {
 ID "51ACD0965653D003"
 components {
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
       "door_r01" "default"
      }
     }
     GetOutAction SCR_GetOutAction "{509D56664FF79DDB}" {
      ParentContextList {
       "door_r01_int"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D59F48D7BD2}" {
       ParentContextList {
        "door_r01" "default"
       }
      }
     }
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID ""
      Offset %(gunner)s
     }
     SeatType 1
     SkipCharacterDoorAnimationsFromSeat 0
     CharactersCanFallOutOnFlip 0
     DoorInfoList {
      0
     }
     UIInfo SCR_ActionUIInfo "{6A840E7100000201}" {
      Name "M249"
     }
     m_DefaultOccupantData SCR_DefaultOccupantData "{5EA68282D1F94D39}" {
      m_sDefaultOccupantPrefab "{{ref:Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_Rifleman.et}}"
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsHoriz %(yaw)s
   LimitsVert %(pitch)s
  }
  TurretComponent "{609096442AD20C22}" {
   components {
    SightsComponent "{609A9358BB1FBBF7}" {
     SightsPosition PointInfo "{609A9358BA451E13}" {
      PivotID "v_mount_pitch"
      Offset %(sight)s
     }
    }
   }
  }
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    PivotID "snap_weapon"
   }
   WeaponTemplate "{{ref:%(m249)s}}"
  }
  CompartmentAnimationComponent "{5242E42C7B4B2CEE}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/S105/workspace/S105.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/S105/workspace/S105_vehicle.asi}}"
   AnimInjection AnimationAttachmentInfo "{5242E42C74AC2BF7}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/S105/workspace/S105.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/S105/workspace/S105_player.asi}}"
   }
  }
 }
}
''' % dict(gunner=v(gunner_offset), yaw='%g %g' % TURRET_YAW, pitch='%g %g' % TURRET_PITCH, m249=M249, sight=v(SIGHT_POS)))

# ---------------------------------------------------------------- TEST ONLY: sight height variants (-bvmtest=sight)
# free-standing copies of the mount with different aim-camera heights, compared side by side (empty list = none generated).
SIGHT_TEST_YS = []   # e.g. [0.1270, 0.1285, 0.1300, 0.1315, 0.1330]
SIGHT_TESTS = []
for i, y in enumerate(SIGHT_TEST_YS):
    rel = 'Prefabs/Test/BVM_SightTest_%d.et' % i
    SIGHT_TESTS.append(rel)
    write(rel, """
Turret : "{{ref:%s}}" {
 ID "51ACD0965653D003"
 components {
  TurretComponent "{609096442AD20C22}" {
   components {
    SightsComponent "{609A9358BB1FBBF7}" {
     SightsPosition PointInfo "{609A9358BA451E13}" {
      PivotID "v_mount_pitch"
      Offset %s
     }
    }
   }
  }
 }
}
""" % (MOUNT, v((SIGHT_POS[0], y, SIGHT_POS[2]))))

# ---------------------------------------------------------------- the car
write(REBEL, '''
Vehicle : "{{ref:Prefabs/Vehicles/Wheeled/S105/S105_rally_WCS.et}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_BaseCompartmentManagerComponent "{20FB66C5DCB8DF72}" {
   CompartmentSlots {
    CargoCompartmentSlot Passenger_r01 {
     CompartmentAction SCR_GetInUserAction "{5086CC2FCCAA457D}" {
      ParentContextList {
       "door_l02" "door_r02" "passenger_r01"
      }
     }
     GetOutAction SCR_GetOutAction "{509D56665A8C6923}" {
      ParentContextList {
       "door_l02_int" "door_r02_int"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D5E00C44348}" {
       ParentContextList {
        "door_l02" "door_r02" "passenger_r01"
       }
      }
     }
     PassengerPositionInfo EntitySlotInfo "{699366C6D607AD06}" {
      PivotID "%(mid_pivot)s"
      Offset %(mid_off)s
     }
     SeatType 2
     DoorInfoList {
      2 3
     }
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableEntityUIInfo "{5298E609432D192D}" {
    Name "%(name)s"
    m_aAuthoredLabels {
     ENTITYTYPE_VEHICLE FACTION_FIA TRAIT_PASSENGERS_SMALL VEHICLE_CAR TRAIT_ARMED
    }
   }
  }
  SCR_VehicleFactionAffiliationComponent "{5882CBD9AC741CEC}" {
   "faction affiliation" "FIA"
  }
  SCR_UniversalInventoryStorageComponent "{607097C4DCC32AFC}" {
   MaxCumulativeVolume %(volume)d
   MultiSlots {
    MultiSlotConfiguration "{6072948F3F668390}" {
     NumSlots %(dressings)d
    }
%(trunk)s
   }
  }
  ActionsManagerComponent "{C97BE5489221AE18}" {
   ActionContexts {
    UserActionContext "{5EFCE85339476923}" {
     Position PointInfo "{5EFCE85339476920}" {
      Offset %(mid_ctx)s
     }
    }
   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo window_front {
     Prefab ""
    }
    RegisteringComponentSlotInfo %(slot)s {
     Offset %(mount)s
     Prefab "{{ref:%(mount_et)s}}"
     DisablePhysicsInteraction 1
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
   }
  }
 }
}
''' % dict(mid_pivot=MIDDLE_SEAT_PIVOT, mid_off=v(MIDDLE_SEAT_OFFSET), name=NAME, volume=TRUNK_VOLUME, dressings=N_DRESSING,
           trunk=trunk_refs, mid_ctx=v(MIDDLE_CONTEXT), slot=MG_SLOT, mount=v(MOUNT_POS), mount_et=MOUNT))

# ---------------------------------------------------------------- paints (.emat; gen.py writes no .emat meta: see end)
EMATS = []


def emat(rel, text):
    EMATS.append(rel)
    write(rel, text)


def paint_lines(color, extra):
    lines = ['Color_1 %g %g %g 1' % color]
    lines += ['%s %g' % kv for kv in extra.items()]
    return '\n '.join(lines)


S105_ORANGE_EMAT = 'Assets/Vehicles/Wheeled/S105/Data/BVM_S105Body_Orange.emat'
S1203_ORANGE_EMAT = 'Assets/Vehicles/Wheeled/S1203/Data/BVM_S1203Body_Orange.emat'
S1203_BLACK_EMAT = 'Assets/Vehicles/Wheeled/S1203/Data/BVM_S1203Body_Black.emat'
emat(S105_ORANGE_EMAT, """
MatPBRMulti : "{{ref:Assets/Vehicles/Wheeled/S105/Data/S105Body_mat.emat}}" {
 %s
}
""" % paint_lines(ORANGE, GLOSS))
emat(S1203_ORANGE_EMAT, """
MatPBRMulti : "{{ref:Assets/Vehicles/Wheeled/S1203/Data/S1203_body.emat}}" {
 %s
 Color_2 %g %g %g 1
 Roughness_2 0.04
 Enabled_3 0
}
""" % ((paint_lines(ORANGE, GLOSS),) + ORANGE_2))
emat(S1203_BLACK_EMAT, """
MatPBRMulti : "{{ref:Assets/Vehicles/Wheeled/S1203/Data/S1203_body.emat}}" {
 Color_1 0 0 0 1
 Color_2 0 0 0 1
 DirtOpacity %g
}
""" % BLACK_DIRT)
# interior-side twins (body panels seen from inside), like the vanilla *_int materials
for base in (S105_ORANGE_EMAT, S1203_ORANGE_EMAT, S1203_BLACK_EMAT):
    emat(base.replace('.emat', '_int.emat'), """
MatPBRMulti : "{{ref:%s}}" {
 DisablePriorityProbes 0
}
""" % base)

# ---------------------------------------------------------------- S105 Rally Rebel (Orange)
write(REBEL_ORANGE, """
Vehicle : "{{ref:%s}}" {
 ID "BBCBA43A9778AE21"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
    MaterialAssignClass "{65173863D694D0EB}" {
     SourceMaterial "S105Body_mat"
     AssignedMaterial "{{ref:%s}}"
    }
    MaterialAssignClass "{6A840E7100000501}" {
     SourceMaterial "S105Body_mat_int_FC800CBC7671EDFD"
     AssignedMaterial "{{ref:%s}}"
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableEntityUIInfo "{5298E609432D192D}" {
    Name "%s"
   }
  }
 }
}
""" % (REBEL, S105_ORANGE_EMAT, S105_ORANGE_EMAT.replace('.emat', '_int.emat'), NAME_ORANGE))

# ---------------------------------------------------------------- S1203 base copies without the co-driver seat
def cut_block(text, start):
    """Remove the block that begins on the line containing `start` (brace matched, whole lines)."""
    i = text.index(start)
    line_start = text.rindex('\n', 0, i) + 1
    depth = 0
    quoted = False
    j = i
    while True:   # braces inside "..." (GUIDs like "{9BD4...}") do not count
        c = text[j]
        if c == '"':
            quoted = not quoted
        elif not quoted and c == '{':
            depth += 1
        elif not quoted and c == '}':
            depth -= 1
            if depth == 0:
                break
        j += 1
    line_end = text.index('\n', j) + 1
    return text[:line_start] + text[line_end:]


VSRC = os.path.join(HERE, 'vanilla_src')
base_src = open(os.path.join(VSRC, 'S1203_base.et'), encoding='utf-8').read()
base_src = cut_block(base_src, 'CargoCompartmentSlot Passenger_r01 ')
ctx = base_src.index('ContextName "passenger_r01"')
base_src = cut_block(base_src, base_src[base_src.rindex('UserActionContext "', 0, ctx):ctx])
assert 'passenger_r01' not in base_src.lower()
write(S1203_BASE, base_src)
tr_src = open(os.path.join(VSRC, 'S1203_transport_base.et'), encoding='utf-8').read()
tr_src = tr_src.replace('"{4AE9D080927D3CB9}Prefabs/Vehicles/Wheeled/S1203/S1203_base.et"', '"{{ref:%s}}"' % S1203_BASE, 1)
assert S1203_BASE in tr_src
write(S1203_TRANSPORT, tr_src)

# ---------------------------------------------------------------- S1203 gun mount (same M249 pintle, S1203 seat pose)
write(S1203_MOUNT, """
Turret : "{{ref:%s}}" {
 ID "51ACD0965653D003"
 components {
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID ""
      Offset %s
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsHoriz %s
  }
  CompartmentAnimationComponent "{5242E42C7B4B2CEE}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203_vehicle.asi}}"
   AnimInjection AnimationAttachmentInfo "{5242E42C74AC2BF7}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203_player.asi}}"
   }
  }
 }
}
""" % (MOUNT, v(sub(S1203_GUNNER_SEAT, S1203_MOUNT_POS)), '%g %g' % S1203_TURRET_YAW))

# ---------------------------------------------------------------- S1203 rally drivetrain (shared by all S1203 Rebels)
WCS_TYRE = 'Prefabs/Vehicles/Wheeled/S105/Configs/WCS_Armament_VehicleSimulationTire_S105_Rally.conf'
WCS_PACEJKA = 'Prefabs/Vehicles/Wheeled/S105/Configs/WCS_Armament_PacejkaTire_S105_Rally.conf'
RALLY_SIM = ("""  VehicleWheeledSimulation "{731B26FCA2F19855}" {
   Simulation Wheeled "{4D8B26DEA5F25978}" {
    Engine Engine Engine {
%(engine)s
    }
    Clutch Clutch Clutch {
     MaxClutchTorque %(clutch)d
    }
    Gearbox Gearbox Gearbox {
     Forward {
      %(gears)s
     }
    }
    Axles {
     Axle "{4D8B26DF957A8E1C}" {
      Tyre Tyre "{58DE8399ABE63447}" : "{{ref:%(tyre)s}}" {
      }
     }
     Axle "{4D8B26DF8CF2F3D8}" {
      Differential Differential Diff_02 {
       Ratio %(diff)g
      }
      Tyre Tyre "{5EEAF5D388BFCE67}" : "{{ref:%(tyre)s}}" {
      }
     }
    }
    Pacejka Pacejka "{5EEAF5D391C5C4FE}" : "{{ref:%(pacejka)s}}" {
    }
   }
  }
  BaseVehicleNodeComponent "{20FB66C5B2237133}" {
   components {
    SCR_CarControllerComponent "{20FB66C5BC92275B}" {
     ThrottleCurve {
      7500 0.8 8500 0.5 9000 0
     }
     ClutchUncoupleRpm 3000
     ClutchCoupleRpm 4000
     UpShiftRpm 3800
     DownShiftRpm 3000
    }
   }
  }
""" % dict(engine='\n'.join('     %s %g' % kv for kv in NOTAIL_ENGINE.items()), clutch=NOTAIL_CLUTCH,
                     gears=' '.join('%g' % g for g in NOTAIL_GEARS), tyre=WCS_TYRE, diff=NOTAIL_DIFF,
                     pacejka=WCS_PACEJKA)).rstrip('\n')

# ---------------------------------------------------------------- S1203 Rally Rebel (passenger van, all seats)
s1203_trunk = trunk_refs.replace('6A840E71000003', '6A840E71000006')
# ---------------------------------------------------------------- roof seat (cargo part with one compartment, no model)
# like the rear bench (Vehicle_Cargo_Base with its own compartment), placed at the vehicle origin so its local space is
# vehicle space; teleport get-in/out through a fake door in front of the van (like the No-Tail rear gunner)
write(ROOF_SEAT, """
GenericEntity : "{{ref:Prefabs/Vehicles/Core/Vehicle_Cargo_Base.et}}" {
 ID "4B42E71698F5739C"
 components {
  SCR_BaseCompartmentManagerComponent "{2CD4A765A7D52986}" {
   DoorInfoList {
    CompartmentDoorInfo "{6A840E7100000C01}" {
     ContextName "bvm_roof_door"
     EntryPositionInfo PointInfo "{6A840E7100000C02}" {
      Offset %(exit)s
     }
     ExitTeleportPositionInfo PointInfo "{6A840E7100000C03}" {
      Offset %(exit)s
     }
     FakeDoor 1
    }
   }
   CompartmentSlots {
    CargoCompartmentSlot BVM_Roof : "{{ref:Prefabs/Vehicles/Core/Configs/CargoCompartment_Base.conf}}" {
     CompartmentAction SCR_GetInUserAction "{5086CC2FCCAA457D}" {
      ParentContextList {
       "bvm_roof_door"
      }
      VisibilityRange 2
      "Sort Priority" 9
     }
     GetOutAction SCR_GetOutAction "{509D56665A8C6923}" {
      ParentContextList {
       "bvm_roof"
      }
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "{5D0B1D46E1FC958A}" {
      "Sort Priority" 12
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D5E00C44348}" {
       ParentContextList {
        "bvm_roof_door" "bvm_roof"
       }
       "Sort Priority" 10
      }
     }
     PassengerPositionInfo EntitySlotInfo "{699366C6D607AD06}" {
      PivotID ""
      Offset %(seat)s
     }
     SkipCharacterDoorAnimationsFromSeat 1
     SeatType %(seat_type)d
     DoorInfoList {
      0
     }
     UIInfo UIInfo "{50870A10CE897250}" {
      Name "Roof"
     }
     BaseCoverage 0.1
     ContextName "bvm_roof"
    }
   }
  }
  SCR_DamageManagerComponent "{3EBB276D48AFFF41}" {
   "Additional hit zones" {
    SCR_DestructibleHitzone Cargo {
     m_pDestructionHandler SCR_DestructionBaseHandler "{5576A64120B234D8}" {
      m_bDeleteAfterParentDestroyed 1
     }
    }
   }
  }
  SCR_UniversalInventoryStorageComponent "{5E58C207959A9200}" {
   Enabled 0
  }
  SCR_VehicleCameraDataComponent "{5E0BA784A744A7CE}" {
   m_fHeight 1
   m_fDist_Max 4.8
   m_fDist_Min 3.2
   m_fDist_Desired 4
  }
  ActionsManagerComponent "{2CD4A765B4482F53}" {
   AllowCrossHierarchy 1
  }
  VehicleAnimationComponent "{50B812962B17E60B}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203_vehicle.asi}}"
   StartNode "VehicleMasterControl"
   AnimInjection AnimationAttachmentInfo "{50B812961A339FD2}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203_player.asi}}"
   }
   AutoVariablesBind 1
   DeactivationDelay 2
  }
 }
}
""" % dict(exit=v(ROOF_EXIT), seat=v(ROOF_SEAT_POS), seat_type=ROOF_SEAT_TYPE))
# the roof prompts live on the VAN (user 2026-10-18: still no prompt in game with them on the roof part, which has no
# model/collider - the look-at system never found them; the working rear gunner / bench get-ins also use van contexts)
roof_contexts = """  ActionsManagerComponent "{C97BE5489221AE18}" {
   ActionContexts {
    UserActionContext "{6A840E7100000C11}" {
     UIInfo SCR_ActionContextUIInfo "{6A840E7100000C1A}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/SCR_ActionContextUIInfo.conf}}" {
     }
     ContextName "bvm_roof_door"
     Position PointInfo "{6A840E7100000C1B}" {
      Offset %(door)s
     }
     Radius %(radius)g
    }
    UserActionContext "{6A840E7100000C21}" {
     UIInfo SCR_ActionContextUIInfo "{6A840E7100000C2A}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/SCR_ActionContextUIInfo.conf}}" {
     }
     ContextName "bvm_roof"
     Position PointInfo "{6A840E7100000C2B}" {
      Offset %(seat)s
     }
     Radius %(radius)g
    }
   }
  }
""" % dict(door=v(ROOF_DOOR), seat=v(ROOF_SEAT_POS), radius=ROOF_PROMPT_RADIUS)
roof_slot = """    RegisteringComponentSlotInfo %s {
     Prefab "{{ref:%s}}"
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterCompartments 1
    }""" % (ROOF_SLOT, ROOF_SEAT)

write(S1203_REBEL, """
Vehicle : "{{ref:%(transport)s}}" {
 ID "0000000000000001"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
    MaterialAssignClass "{6A840E7100000601}" {
     SourceMaterial "S1203_body"
     AssignedMaterial "{{ref:%(body)s}}"
    }
    MaterialAssignClass "{6A840E7100000602}" {
     SourceMaterial "S1203_body_int_E3C99AF8C813F493"
     AssignedMaterial "{{ref:%(body_int)s}}"
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "%(name)s"
    m_aAuthoredLabels {
     ENTITYTYPE_VEHICLE FACTION_FIA VEHICLE_CAR TRAIT_PASSENGERS_SMALL TRAIT_ARMED
    }
   }
  }
  SCR_VehicleFactionAffiliationComponent "{5882CBD9AC741CEC}" {
   "faction affiliation" "FIA"
  }
  SCR_UniversalInventoryStorageComponent "{607097C321D5128E}" {
   MultiSlots {
    MultiSlotConfiguration "{6072948F4DEC1046}" {
     NumSlots %(dressings)d
    }
%(trunk)s
   }
  }
%(rally)s
%(roof_ctx)s  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo Window_front {
     Prefab ""
    }
    RegisteringComponentSlotInfo %(slot)s {
     Offset %(mount)s
     Prefab "{{ref:%(mount_et)s}}"
     DisablePhysicsInteraction 1
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
    EntitySlotInfo Spoiler {
     Offset %(spoiler)s
     Angles %(spoiler_ang)s
     Prefab "{{ref:%(spoiler_et)s}}"
     DisablePhysicsInteraction 1
    }
    EntitySlotInfo %(compass_slot)s {
     Offset %(compass_pos)s
     Angles %(compass_ang)s
     Prefab "{{ref:%(compass_et)s}}"
     DisablePhysicsInteraction 1
    }
%(roof)s
   }
  }
 }
}
""" % dict(roof=roof_slot, roof_ctx=roof_contexts, compass_slot=COMPASS_SLOT, compass_pos=v(S1203_COMPASS_POS), compass_ang=v(S1203_COMPASS_ANG), compass_et=COMPASS,
           body=S1203_ORANGE_EMAT, body_int=S1203_ORANGE_EMAT.replace('.emat', '_int.emat'),
           transport=S1203_TRANSPORT, name=S1203_NAME, dressings=N_DRESSING, trunk=s1203_trunk, rally=RALLY_SIM, slot=MG_SLOT, mount=v(S1203_MOUNT_POS), mount_et=S1203_MOUNT,
           spoiler=v(S1203_SPOILER_POS), spoiler_ang=v(S1203_SPOILER_ANG), spoiler_et=SPOILER))

# ---------------------------------------------------------------- S1203 Rally Rebel (Black)
write(S1203_REBEL_BLACK, """
Vehicle : "{{ref:%s}}" {
 ID "0000000000000001"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
    MaterialAssignClass "{6A840E7100000601}" {
     AssignedMaterial "{{ref:%s}}"
    }
    MaterialAssignClass "{6A840E7100000602}" {
     AssignedMaterial "{{ref:%s}}"
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "%s"
   }
  }
 }
}
""" % (S1203_REBEL, S1203_BLACK_EMAT, S1203_BLACK_EMAT.replace('.emat', '_int.emat'), S1203_NAME_BLACK))

# ---------------------------------------------------------------- S1203 Rally Rebel No-Tail: props, rear gun, van
for rel, xob in ((PROP_CRATE, 'Assets/Props/Military/AmmoBox/EquipmentBoxWooden_01/EquipmentBoxWooden_Ammunition_01.xob'),
                 (PROP_AMMOBOX, 'Assets/Props/Military/AmmoBox/AmmoBox_556x45_1680rnd/AmmoBox_556x45_1680rnd.xob'),
                 (PROP_STOOL, 'Assets/Props/Furniture/Stool_02/Stool_02.xob'),
                 (PROP_CAN, 'Assets/Props/Military/AmmoBox/AmmoBox_762x54_440rnd/AmmoBox_762x54_440rnd.xob'),
                 (PROP_GUNPLATE, 'Assets/Weapons/Mortars/M252/M252_Baseplate.xob'),
                 (PROP_BRACE, 'Assets/Props/Debris/Metal/FragmentMetal_dbr_03.xob')):
    write(rel, """
GenericEntity : "{{ref:Prefabs/Vehicles/Core/Vehicle_Part_Base.et}}" {
 ID "4B42E71698F5739C"
 components {
  MeshObject "{4B42E716914465B9}" {
   Object "{{ref:%s}}"
  }
  SCR_DamageManagerComponent "{3EBB276D48AFFF41}" {
   "Additional hit zones" {
    SCR_DestructibleHitzone Default : "{{ref:Prefabs/Vehicles/Core/Configs/HitZones/VehiclePart_HZ.conf}}" {
    }
   }
  }
 }
}
""" % xob)   # Vehicle_Part_Base's damage manager needs a hit zone or the entity fails to build (props were invisible,
             # test 2026-10-12: "HitZoneContainers require at least one hitzone"); same pattern as the WCS S105 wing


def to_turret(p, mount, yaw180=True):
    """Vehicle-space point -> local space of a turret at `mount` turned 180 deg."""
    return (-(p[0] - mount[0]), p[1] - mount[1], -(p[2] - mount[2]))


rear_entry = to_turret(REAR_ENTRY, REAR_MOUNT_POS)
write(REAR_MOUNT, """
Turret : "{{ref:%(mount)s}}" {
 ID "51ACD0965653D003"
 components {
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   DoorInfoList {
    CompartmentDoorInfo "{6A840E7100000801}" {
     ContextName "door_rear"
     EntryPositionInfo PointInfo "{6A840E7100000802}" {
      Offset %(entry)s
     }
     ExitTeleportPositionInfo PointInfo "{6A840E7100000803}" {
      Offset %(entry)s
     }
     FakeDoor 1
    }
   }
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     CompartmentAction SCR_GetInUserAction "{5086CC2CFDD3A05A}" {
      ParentContextList {
       "door_rear" "default"
      }
     }
     GetOutAction SCR_GetOutAction "{509D56664FF79DDB}" {
      ParentContextList {
       "door_rear_int"
      }
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{61089D59F48D7BD2}" {
       ParentContextList {
        "door_rear" "default"
       }
      }
     }
     SkipCharacterDoorAnimationsFromSeat 1
     SeatType %(seat_type)d
     DoorInfoList {
      2
     }
     UIInfo SCR_ActionUIInfo "{6A840E7100000201}" {
      Name "M249 (rear)"
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsHoriz %(yaw)s
   LimitsVert %(pitch)s
  }
 }
}
""" % dict(mount=S1203_MOUNT, entry=v(rear_entry), yaw='%g %g' % REAR_TURRET_YAW, pitch='%g %g' % REAR_TURRET_PITCH,
           seat_type=REAR_SEAT_TYPE))

notail_trunk = ''.join("""    MultiSlotConfiguration "{6A840E71000009%02d}" {
     SlotTemplate InventoryStorageSlot %s {
      Prefab "{{ref:%s}}"
     }
     NumSlots %d
    }
""" % (i + 11, name, prefab, N_BOX_NOTAIL if name == 'BoxesM249' else n) for i, (name, prefab, n) in enumerate(TRUNK)).rstrip('\n')



def prop_slot(name, prefab, pos, angles=(0, 0, 0)):
    return """    EntitySlotInfo %s {
     Offset %s
     Angles %s
     Prefab "{{ref:%s}}"
     DisablePhysicsInteraction 1
    }
""" % (name, v(pos), v(angles), prefab)


props = (prop_slot('BVM_Crate1', PROP_CRATE, (0, NOTAIL_FLOOR_Y, CRATE1_Z))
         + prop_slot('BVM_Crate2', PROP_CRATE, (0.02, NOTAIL_FLOOR_Y + CRATE_H, CRATE2_Z), (0, CRATE2_YAW, 0))
         + prop_slot('BVM_RearSeat', PROP_AMMOBOX, REAR_SEATBOX_POS, (0, 90, 0))
         + prop_slot('BVM_BenchFootL', PROP_CAN, (-0.38, NOTAIL_FLOOR_Y, BENCH_MID_Z))
         + prop_slot('BVM_BenchFootR', PROP_CAN, (0.38, NOTAIL_FLOOR_Y, BENCH_MID_Z))).rstrip('\n')

# ---------------------------------------------------------------- rear bench: cargo part with 2 rear-facing seats
# built like the vanilla S1203 minibus seats (S1203_rear_seats.et: Vehicle_Cargo_Base with its own compartments, entry
# through the sliding door = vehicle door 2); positions on the M151A2 bench's own bones, the slot turns it 180 deg


def bench_seat(name, ctx, bone, seat_type):
    return '''    CargoCompartmentSlot %(name)s : "{{ref:Prefabs/Vehicles/Core/Configs/CargoCompartment_Base.conf}}" {
     CompartmentAction SCR_GetInUserAction "{5086CC2FCCAA457D}" {
      ParentContextList {
       "door_r02" "%(ctx)s"
      }
      "Sort Priority" 9
     }
     GetOutAction SCR_GetOutAction "{509D56665A8C6923}" {
      ParentContextList {
       "door_r02_int"
      }
      "Sort Priority" 12
     }
     JumpOutAction SCR_JumpOutAction "{5D0B1D46E1FC958A}" {
      "Sort Priority" 12
     }
     SwitchSeatAction SCR_SwitchSeatAction "{509D56665850650D}" {
      ParentContextList {
       "%(ctx)s"
      }
      "Sort Priority" 9
     }
     AdditionalActions {
      SCR_RemoveCasualtyUserAction "{5D528255CC646B68}" {
       ParentContextList {
        "%(ctx)s"
       }
       VisibilityRange 1.8
       "Sort Priority" 10
      }
      SCR_RemoveCasualtyUserAction "{61089D5E00C44348}" {
       ParentContextList {
        "door_r02" "%(ctx)s"
       }
       "Sort Priority" 10
      }
     }
     PassengerPositionInfo EntitySlotInfo "{699366C6D607AD06}" {
      PivotID "%(bone)s"
     }
     SkipCharacterDoorAnimationsFromSeat 1
     SeatType %(seat_type)d
     DoorInfoList {
      0
     }
     UIInfo UIInfo "{50870A10CE897250}" {
      Name "Bench"
     }
     BaseCoverage 0.3
     ContextName "%(ctx)s"
    }
''' % dict(name=name, ctx=ctx, bone=bone, seat_type=seat_type)


def bench_ctx(cid, ctx, bone):
    return '''    UserActionContext "{%s}" {
     UIInfo SCR_ActionContextUIInfo "{%s}" : "{{ref:Prefabs/Vehicles/Core/Configs/Actions/ActionUIInfo/SCR_ActionContextUIInfo.conf}}" {
     }
     ContextName "%s"
     Position PointInfo "{%s}" {
      PivotID "%s"
     }
    }
''' % (cid, cid[:-1] + 'A', ctx, cid[:-1] + 'B', bone)


# vehicle-right end of the bench = local x -0.31 (passenger_01); the passenger faces rearwards, so that is his left
write(BENCH, '''
GenericEntity : "{{ref:Prefabs/Vehicles/Core/Vehicle_Cargo_Base.et}}" {
 ID "4B42E71698F5739C"
 components {
  MeshObject "{4B42E716914465B9}" {
   Object "{{ref:Assets/Vehicles/Wheeled/M151A2/m151a2_bench.xob}}"
  }
  SCR_BaseCompartmentManagerComponent "{2CD4A765A7D52986}" {
   DoorInfoList {
    CompartmentDoorReference "{50B8D5DD7BC767A1}" {
     AnimDoorIndex 2
    }
   }
   CompartmentSlots {
%s   }
  }
  SCR_DamageManagerComponent "{3EBB276D48AFFF41}" {
   "Additional hit zones" {
    SCR_DestructibleHitzone Cargo {
     m_pDestructionHandler SCR_DestructionBaseHandler "{5576A64120B234D8}" {
      m_bDeleteAfterParentDestroyed 1
     }
    }
   }
  }
  SCR_UniversalInventoryStorageComponent "{5E58C207959A9200}" {
   Enabled 0
  }
  SCR_VehicleCameraDataComponent "{5E0BA784A744A7CE}" {
   m_fHeight 1
   m_fDist_Max 4.8
   m_fDist_Min 3.2
   m_fDist_Desired 4
  }
  ActionsManagerComponent "{2CD4A765B4482F53}" {
   ActionContexts {
%s   }
   AllowCrossHierarchy 1
  }
  VehicleAnimationComponent "{50B812962B17E60B}" {
   AnimGraph "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203.agr}}"
   AnimInstance "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203_vehicle.asi}}"
   StartNode "VehicleMasterControl"
   AnimInjection AnimationAttachmentInfo "{50B812961A339FD2}" {
    AnimGraph "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203.agr}}"
    AnimInstance "{{ref:Assets/Vehicles/Wheeled/S1203/workspaces/S1203_player.asi}}"
   }
   AutoVariablesBind 1
   DeactivationDelay 2
  }
 }
}
''' % (bench_seat('BVM_Bench_R', 'bvm_bench_r', 'passenger_01_idle', 2)
       + bench_seat('BVM_Bench_L', 'bvm_bench_l', 'passenger_02_idle', 3),
       bench_ctx('6A840E7100000A11', 'bvm_bench_r', 'passenger_01_idle')
       + bench_ctx('6A840E7100000A21', 'bvm_bench_l', 'passenger_02_idle')))

bench_slot = '''    RegisteringComponentSlotInfo %s {
     Offset %s
     Angles 0 180 0
     MergePhysics 1
     Prefab "{{ref:%s}}"
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterCompartments 1
    }''' % (BENCH_SLOT, v(BENCH_POS), BENCH)
compass_slot = '''    EntitySlotInfo %s {
     Offset %s
     Angles %s
     Prefab "{{ref:%s}}"
     DisablePhysicsInteraction 1
    }''' % (COMPASS_SLOT, v(S1203_COMPASS_POS), v(S1203_COMPASS_ANG), COMPASS)

write(NOTAIL, """
Vehicle : "{{ref:%(base)s}}" {
 ID "BBCBA43A9778AE21"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
    MaterialAssignClass "{6A840E7100000601}" {
     SourceMaterial "S1203_body"
     AssignedMaterial "{{ref:%(body)s}}"
    }
    MaterialAssignClass "{6A840E7100000602}" {
     SourceMaterial "S1203_body_int_E3C99AF8C813F493"
     AssignedMaterial "{{ref:%(body_int)s}}"
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "%(name)s"
    m_aAuthoredLabels {
     ENTITYTYPE_VEHICLE FACTION_FIA VEHICLE_CAR TRAIT_PASSENGERS_SMALL TRAIT_ARMED
    }
   }
  }
  SCR_VehicleFactionAffiliationComponent "{5882CBD9AC741CEC}" {
   "faction affiliation" "FIA"
  }
  SCR_UniversalInventoryStorageComponent "{607097C321D5128E}" {
   MultiSlots {
    MultiSlotConfiguration "{6072948F4DEC1046}" {
     NumSlots %(dressings)d
    }
%(trunk)s
   }
  }
%(rally)s%(roof_ctx)s  BVM_HiddenBonesComponent "{6A840E7100000901}" {
   m_aBones {
    %(bones)s
   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo Window_front {
     Prefab ""
    }
    RegisteringComponentSlotInfo Window_rear {
     Prefab ""
    }
    RegisteringComponentSlotInfo %(slot)s {
     Offset %(mount)s
     Prefab "{{ref:%(mount_et)s}}"
     DisablePhysicsInteraction 1
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
    RegisteringComponentSlotInfo %(rear_slot)s {
     Offset %(rear_mount)s
     Angles 0 180 0
     Prefab "{{ref:%(rear_mount_et)s}}"
     DisablePhysicsInteraction 1
     RegisterActions 1
     RegisterDamage 1
     RegisterControllers 1
     RegisterWeapons 1
     RegisterCompartments 1
    }
    EntitySlotInfo Spoiler {
     Offset %(spoiler)s
     Angles %(spoiler_ang)s
     Prefab "{{ref:%(spoiler_et)s}}"
     DisablePhysicsInteraction 1
    }
%(bench)s
%(compass)s
%(roof)s
%(props)s
   }
  }
 }
}
""" % dict(base=S1203_BASE, body=S1203_ORANGE_EMAT, body_int=S1203_ORANGE_EMAT.replace('.emat', '_int.emat'), name=NOTAIL_NAME,
           dressings=N_DRESSING, trunk=notail_trunk, rally=RALLY_SIM,
           bones=' '.join('"%s"' % b for b in NOTAIL_HIDE_BONES), slot=MG_SLOT, mount=v(S1203_MOUNT_POS),
           mount_et=S1203_MOUNT, rear_slot=REAR_SLOT, rear_mount=v(REAR_MOUNT_POS), rear_mount_et=REAR_MOUNT,
           spoiler=v(S1203_SPOILER_POS), spoiler_ang=v(S1203_SPOILER_ANG), spoiler_et=SPOILER, props=props,
           bench=bench_slot, compass=compass_slot, roof=roof_slot, roof_ctx=roof_contexts))

write(NOTAIL_BLACK, """
Vehicle : "{{ref:%s}}" {
 ID "BBCBA43A9778AE21"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
    MaterialAssignClass "{6A840E7100000601}" {
     AssignedMaterial "{{ref:%s}}"
    }
    MaterialAssignClass "{6A840E7100000602}" {
     AssignedMaterial "{{ref:%s}}"
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "%s"
   }
  }
 }
}
""" % (NOTAIL, S1203_BLACK_EMAT, S1203_BLACK_EMAT.replace('.emat', '_int.emat'), NOTAIL_NAME_BLACK))

# ---------------------------------------------------------------- S1203 Rally Rebel No-Tail Mk19 (both colours)
write(MK19_MOUNT, """
Turret : "{{ref:%s}}" {
 ID "51ACD0965653D003"
 components {
  MeshObject "{51ACD09C4E0B7D16}" {
   Materials {
%s
   }
  }
  SCR_BaseCompartmentManagerComponent "{51ACFBB07A14CFA6}" {
   CompartmentSlots {
    TurretCompartmentSlot TurretCompartment {
     PassengerPositionInfo EntitySlotInfo "{B1CB25848A3D93A8}" {
      PivotID ""
      Offset %s
     }
     UIInfo SCR_ActionUIInfo "{6A840E7100000201}" {
      Name "Mk19"
     }
    }
   }
  }
  SCR_TurretControllerComponent "{51ACD09C61C183E4}" {
   LimitsVert %s
  }
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    PivotID "v_mount_pitch"
    Offset %s
   }
   WeaponTemplate "{{ref:%s}}"
  }
 }
}
""" % (S1203_MOUNT, ''.join('''    MaterialAssignClass "{6A840E7100000E%02d}" {
     SourceMaterial "%s"
     AssignedMaterial "{{ref:Common/Materials/Default_Transparent.emat}}"
    }
''' % (i, m) for i, m in enumerate(MK19_HIDE_CRADLE)).rstrip('\n'), v(sub(S1203_GUNNER_SEAT, MK19_MOUNT_POS)),
       '%g %g' % MK19_PITCH, v(MK19_ON_PITCH), MK19_WEAPON))

write(NOTAIL_MK19, """
Vehicle : "{{ref:%s}}" {
 ID "BBCBA43A9778AE21"
 components {
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "%s"
   }
  }
  SCR_UniversalInventoryStorageComponent "{607097C321D5128E}" {
   MaxCumulativeVolume %d
   MultiSlots {
    MultiSlotConfiguration "{6A840E7100000913}" {
     NumSlots %d
    }
    MultiSlotConfiguration "{6A840E7100000921}" {
     SlotTemplate InventoryStorageSlot BoxesMk19 {
      Prefab "{{ref:%s}}"
     }
     NumSlots %d
    }
   }
  }
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo %s {
     Offset %s
     Prefab "{{ref:%s}}"
    }
%s
   }
  }
 }
}
""" % (NOTAIL, NOTAIL_MK19_NAME, MK19_VOLUME, N_BOX_MK19_VAN, MK19_BOX, N_MK19_BOX, MG_SLOT, v(MK19_MOUNT_POS), MK19_MOUNT,
       prop_slot('BVM_GunPlate', PROP_GUNPLATE, GUNPLATE_POS).rstrip('\n')))   # braces removed (user 2026-10-13)

# TEST ONLY (-bvmtest=mk19place): the Mk19 pushed back on the cradle by these distances (m), one test van each, to pick
# how far back it can sit (user 2026-10-12: "mounted very far forward, the pintle hangs in the air"). Empty = none.
MK19_PLACE_DZ = []   # was [0.0, 0.12, 0.24, 0.36]; user picked 0.24 (MK19_PUSH_BACK)
MK19_PLACE_VANS = []
for i, dz in enumerate(MK19_PLACE_DZ):
    mount_rel = 'Prefabs/Test/BVM_Mk19Mount_dz%d.et' % i
    van_rel = 'Prefabs/Test/BVM_Mk19Van_dz%d.et' % i
    MK19_PLACE_VANS.append(van_rel)
    write(mount_rel, """
Turret : "{{ref:%s}}" {
 ID "51ACD0965653D003"
 components {
  WeaponSlotComponent "{51ACD09C6BFEEE6A}" {
   AttachType InventoryStorageSlot "{0AACE7470E421D82}" {
    Offset %s
   }
  }
 }
}
""" % (MK19_MOUNT, v((MK19_ON_PITCH[0], MK19_ON_PITCH[1], MK19_ON_PITCH[2] - dz))))
    write(van_rel, """
Vehicle : "{{ref:%s}}" {
 ID "BBCBA43A9778AE21"
 components {
  SlotManagerComponent "{55BCE45E438E4CFF}" {
   Slots {
    RegisteringComponentSlotInfo %s {
     Prefab "{{ref:%s}}"
    }
   }
  }
 }
}
""" % (NOTAIL_MK19, MG_SLOT, mount_rel))

write(NOTAIL_MK19_BLACK, """
Vehicle : "{{ref:%s}}" {
 ID "BBCBA43A9778AE21"
 components {
  MeshObject "{51DAA09FEFBFC0E7}" {
   Materials {
    MaterialAssignClass "{6A840E7100000601}" {
     AssignedMaterial "{{ref:%s}}"
    }
    MaterialAssignClass "{6A840E7100000602}" {
     AssignedMaterial "{{ref:%s}}"
    }
   }
  }
  SCR_EditableVehicleComponent "{50DEB7C26B5EB312}" {
   m_UIInfo SCR_EditableVehicleUIInfo "{5298E609432D192D}" {
    Name "%s"
   }
  }
 }
}
""" % (NOTAIL_MK19, S1203_BLACK_EMAT, S1203_BLACK_EMAT.replace('.emat', '_int.emat'), NOTAIL_MK19_NAME_BLACK))

# ---------------------------------------------------------------- Integrity - Coyota Offroad (68F0286BB2B783E4) fix
# (handoff Handoffs/CoyotaOffroad_1.8_fix, user 2026-10-12). Coyota 0.2.8 is built for game 1.6: every SR5 axle tyre
# inherits {3ADBD25950B59FE8}Prefabs/Vehicles/Wheeled/S1203/VehicleSimulationTire_S1203.conf, which game 1.8 moved
# to .../S1203/Configs/ with a new GUID. Shim = a config at the OLD path with the OLD GUID ('!' keeps the GUID from
# guids_ref.tsv) that inherits the new vanilla file. Nothing in 1.8 lives at that path. Remove once Integrity updates.
write('Prefabs/Vehicles/Wheeled/S1203/!VehicleSimulationTire_S1203.conf', """
Tyre : "{{ref:Prefabs/Vehicles/Wheeled/S1203/Configs/VehicleSimulationTire_S1203.conf}}" {
}
""")
# GM list = ONE random-colour truck per weapon + the civilian one (user 2026-10-12: "only add a random colour truck for
# each weapon" / "add random civilian truck as well"). Every Randomized truck is already listed by its own mod
# (civilian, PKM, M2HB: Coyota; DShK: Integrity - DShK 68F37454AC705E90; SPG-9: Integrity - SPG-9 Kopyo 68F6439E04A3E9A1,
# each in its own FIA multi-list). We only switch the colour variants out of GM: m_eValidEditorModes 0 on their
# EditorData (entry and any spawner data kept, so FIA vehicle requests still use them).
COYOTA_COLOURS = ['Randomized', 'Red', 'Beige', 'Blue', 'Brown', 'White', 'Yellow']
COYOTA_EXTRA = ['Prefabs/Vehicles/Wheeled/SR5/Armed/%s/SR5_Armed_%s_%s.et' % (w, w, c)
                for w in ('DShK', 'SPG9') for c in COYOTA_COLOURS]   # test coverage (all colours spawn-checked)
# (catalog, multi-list id, entry id, EditorData id) of the colour trucks, from Coyota 0.2.8 / DShK 0.2.1 / SPG-9 0.2.0
COYOTA_GM_HIDE = [
    ('CIV', '605697826E2AC672', '68F0133BFEDB792D', '68F0133BFEDB7A8A'),  # SR5_Red
    ('CIV', '605697826E2AC672', '68F0133BE91D47A4', '68F0133BE91D474C'),  # SR5_Beige
    ('CIV', '605697826E2AC672', '68F0133BEDF65BF5', '68F0133BEDF65B5B'),  # SR5_Blue
    ('CIV', '605697826E2AC672', '68F0133BECD36BE6', '68F0133BECD36B67'),  # SR5_Brown
    ('CIV', '605697826E2AC672', '68F0133BE29CFE25', '68F0133BE29CFFE8'),  # SR5_Yellow
    ('CIV', '605697826E2AC672', '68F0133BE597614A', '68F0133BE5976284'),  # SR5_White
    ('FIA', '60569783D4C68630', '68F0B72CFC94BA08', '68F0B72CFC94BD9D'),  # PKM Red
    ('FIA', '60569783D4C68630', '68F0B72C2E1A107F', '68F0B72C2E1A1025'),  # PKM Beige
    ('FIA', '60569783D4C68630', '68F0B72C20BC0B2A', '68F0B72C20BC0A8F'),  # PKM Blue
    ('FIA', '60569783D4C68630', '68F0B72C206CF5A3', '68F0B72C206CF539'),  # PKM Brown
    ('FIA', '60569783D4C68630', '68F0B72C2128484B', '68F0B72C21284820'),  # PKM Yellow
    ('FIA', '60569783D4C68630', '68F0B72C2F2A69AC', '68F0B72C2F2A6929'),  # PKM White
    ('FIA', '60569783D4C68630', '68F0133B775BC227', '68F0133BFEDB7A8A'),  # M2HB Red
    ('FIA', '60569783D4C68630', '68F0133B677C89E7', '68F0133B677C8974'),  # M2HB Beige
    ('FIA', '60569783D4C68630', '68F0133B67BE2ADC', '68F0133B67BE2A30'),  # M2HB Blue
    ('FIA', '60569783D4C68630', '68F0133B669CD65F', '68F0133B669CD7BD'),  # M2HB Brown
    ('FIA', '60569783D4C68630', '68F013249827676C', '68F01324982760D1'),  # M2HB Yellow
    ('FIA', '60569783D4C68630', '68F0132499D2148D', '68F0132499D214E9'),  # M2HB White
    ('FIA', '68F37BB55FD4B9C6', '68F37BB554D57BFA', '68F0B72CFC94BD9D'),  # DShK Red
    ('FIA', '68F37BB55FD4B9C6', '68F37BB54F18823A', '68F37BB54F188579'),  # DShK Beige
    ('FIA', '68F37BB55FD4B9C6', '68F37BB541089091', '68F37BB541089076'),  # DShK Blue
    ('FIA', '68F37BB55FD4B9C6', '68F37BB541BF0CD2', '68F37BB541BF0C8D'),  # DShK Brown
    ('FIA', '68F37BB55FD4B9C6', '68F37BB54EE0B49B', '68F37BB54EE0B469'),  # DShK Yellow
    ('FIA', '68F37BB55FD4B9C6', '68F37BB54E52B4EF', '68F37BB54E52B44B'),  # DShK White
    ('FIA', '68F81D0631B087C8', '68F81D062A9A79BB', '68F0133BFEDB7A8A'),  # SPG-9 Red
    ('FIA', '68F81D0631B087C8', '68F81D065C7D27A7', '68F81D065C7D272A'),  # SPG-9 Beige
    ('FIA', '68F81D0631B087C8', '68F81D065CBE8788', '68F81D065CBE8777'),  # SPG-9 Blue
    ('FIA', '68F81D0631B087C8', '68F81D065F815F00', '68F81D065F815EE3'),  # SPG-9 Brown
    ('FIA', '68F81D0631B087C8', '68F81D065EC4ECCC', '68F81D065EC4ECAF'),  # SPG-9 Yellow
    ('FIA', '68F81D0631B087C8', '68F81D0651D25CBB', '68F81D0651D25C0F'),  # SPG-9 White
]
COYOTA_GM_EXPECT = ['Prefabs/Vehicles/Wheeled/SR5/Civ/SR5_Randomized.et'] + [
    'Prefabs/Vehicles/Wheeled/SR5/Armed/%s/SR5_Armed_%s_Randomized.et' % (w, w) for w in ('PKM', 'M2HB', 'DShK', 'SPG9')]


def gm_hide(catalog, skip_list=None):
    """Entries hiding the colour trucks, grouped per multi-list; skip_list = the list id already open in the template."""
    out = {}
    for cat, ml, entry, data in COYOTA_GM_HIDE:
        if cat == catalog:
            out.setdefault(ml, []).append('''    SCR_EntityCatalogEntry "{%s}" {
     m_aEntityDataList {
      SCR_EntityCatalogEditorData "{%s}" {
       m_eValidEditorModes 0
      }
     }
    }
''' % (entry, data))
    inner = ''.join(out.pop(skip_list, [])) if skip_list else ''
    lists = ''.join('''  SCR_EntityCatalogMultiListEntry "{%s}" {
   m_aEntities {
%s   }
  }
''' % (ml, ''.join(e)) for ml, e in out.items())
    return inner, lists

# ---------------------------------------------------------------- catalogs
# CIV (WCS adds its 3 rally cars there): disable the two armed ones -> gone from GM and ambient traffic
write('Configs/EntityCatalog/CIV/!Vehicles_EntityCatalog_CIV.conf', '''
SCR_EntityCatalogMultiList {
 m_aMultiLists {
  SCR_EntityCatalogMultiListEntry "{605697826E2AC672}" {
   m_aEntities {
    SCR_EntityCatalogEntry "{65176EB401FB1C02}" {
     m_bEnabled 0
    }
    SCR_EntityCatalogEntry "{651CC15B9B152C18}" {
     m_bEnabled 0
    }
%s   }
  }
 }
}
''' % gm_hide('CIV', '605697826E2AC672')[0])

# FIA: the Rebel (Game Master + vehicle requests; FIA ambient spawn points may also pick it)
fia_rebels = ''.join('''    SCR_EntityCatalogEntry "{6A840E71000004%d1}" {
     m_sEntityPrefab "{{ref:%s}}"
     m_aEntityDataList {
      SCR_EntityCatalogEditorData "{6A840E71000004%d2}" {
       m_eValidEditorModes 33
      }
      SCR_EntityCatalogSpawnerData "{6A840E71000004%d3}" {
       m_eSlotTypes %s
      }
     }
    }
''' % (i, prefab, i, i, slot) for i, (prefab, slot) in enumerate(
    [(REBEL, 'VEHICLE_SMALL'), (REBEL_ORANGE, 'VEHICLE_SMALL'), (S1203_REBEL, 'VEHICLE_MEDIUM'),
     (S1203_REBEL_BLACK, 'VEHICLE_MEDIUM'), (NOTAIL, 'VEHICLE_MEDIUM'), (NOTAIL_BLACK, 'VEHICLE_MEDIUM'),
     (NOTAIL_MK19, 'VEHICLE_MEDIUM'), (NOTAIL_MK19_BLACK, 'VEHICLE_MEDIUM')]))
fia_coyota, fia_lists = gm_hide('FIA', '60569783D4C68630')
write('Configs/EntityCatalog/FIA/!Vehicles_EntityCatalog_FIA.conf', '''
SCR_EntityCatalogMultiList {
 m_aMultiLists {
  SCR_EntityCatalogMultiListEntry "{60569783D4C68630}" {
   m_aEntities {
%s   }
  }
%s }
}
''' % (fia_rebels + fia_coyota, fia_lists))

# ---------------------------------------------------------------- test harness (stays in releases: only runs with -bvmtest, user rule)
src = open(os.path.join(HERE, 'src', 'BVM_AutoTest.c'), encoding='utf-8').read()
for key, val in dict(SIGHT_TESTS=', '.join('"{{ref:%s}}"' % t for t in SIGHT_TESTS),
                     SIGHT_YS=', '.join('%g' % y for y in SIGHT_TEST_YS),
                     S1203_TRANSPORT='{{ref:Prefabs/Vehicles/Wheeled/S1203/S1203_transport_base.et}}',
                     REBEL_ORANGE='{{ref:%s}}' % REBEL_ORANGE, S1203_REBEL='{{ref:%s}}' % S1203_REBEL,
                     S1203_REBEL_BLACK='{{ref:%s}}' % S1203_REBEL_BLACK,
                     COYOTA_TEST=', '.join('"{{ref:%s}}"' % c for c in [
                         'Prefabs/Vehicles/Wheeled/SR5/Civ/SR5_Red.et', 'Prefabs/Vehicles/Wheeled/SR5/Civ/SR5_Randomized.et',
                         'Prefabs/Vehicles/Wheeled/SR5/Armed/PKM/SR5_Armed_PKM_Red.et',
                         'Prefabs/Vehicles/Wheeled/SR5/Armed/PKM/SR5_Armed_PKM_Randomized.et',
                         'Prefabs/Vehicles/Wheeled/SR5/Armed/M2HB/SR5_Armed_M2HB_Red.et',
                         'Prefabs/Vehicles/Wheeled/SR5/Armed/M2HB/SR5_Armed_M2HB_Randomized.et'] + COYOTA_EXTRA),
                     COYOTA_GM_EXPECT=', '.join('"{{ref:%s}}"' % c for c in COYOTA_GM_EXPECT),
                     MK19_PLACE_VANS=', '.join('"{{ref:%s}}"' % t for t in MK19_PLACE_VANS),
                     MK19_PLACE_DZ=', '.join('%g' % d for d in MK19_PLACE_DZ),
                     NOTAIL_MK19='{{ref:%s}}' % NOTAIL_MK19, NOTAIL_MK19_BLACK='{{ref:%s}}' % NOTAIL_MK19_BLACK,
                     N_MK19_BOX=N_MK19_BOX, N_BOX_MK19_VAN=N_BOX_MK19_VAN,
                     S1203_GUNNER_FOCUS='Vector(%g, %g, %g)' % tuple(a + b for a, b in zip(S1203_GUNNER_SEAT, (0, 0.49, 0.2))),
                     NOTAIL='{{ref:%s}}' % NOTAIL, NOTAIL_BLACK='{{ref:%s}}' % NOTAIL_BLACK, REAR_SLOT=REAR_SLOT,
                     N_BOX_NOTAIL=N_BOX_NOTAIL, NOTAIL_HIDE_BONES=', '.join('"%s"' % b for b in NOTAIL_HIDE_BONES),
                     NOTAIL_FOCUS='Vector(%g, %g, %g)' % (REAR_GUNNER[0], REAR_GUNNER[1] + 0.3, REAR_GUNNER[2] - 0.4),
                     BENCH_SLOT=BENCH_SLOT, COMPASS_SLOT=COMPASS_SLOT, ROOF_SLOT=ROOF_SLOT,
                     S105_YELLOW='{{ref:Prefabs/Vehicles/Wheeled/S105/S105_yellow.et}}',
                     S1203_YELLOW='{{ref:Prefabs/Vehicles/Wheeled/S1203/S1203_transport_yellow.et}}',
                     S1203_FOCUS='Vector(%g, %g, %g)' % tuple(a + b for a, b in zip(S1203_GUNNER_SEAT, (0, 0.49, 0.2))),
                     REBEL='{{ref:%s}}' % REBEL, MG_SLOT=MG_SLOT, N_DRESSING=N_DRESSING, N_WRENCH=N_WRENCH,
                     N_GRENADE=N_GRENADE, N_BOX=N_BOX).items():
    src = src.replace('{{%s}}' % key, str(val))
write('Scripts/Game/BVM/BVM_AutoTest.c', src)

# ---------------------------------------------------------------- icons: copy, plugin, m_Image
import re
ICONS = [(REBEL, 'S105Rebel'), (REBEL_ORANGE, 'S105RebelOrange'), (S1203_REBEL, 'S1203Rebel'),
         (S1203_REBEL_BLACK, 'S1203RebelBlack'), (NOTAIL, 'S1203NoTail'), (NOTAIL_BLACK, 'S1203NoTailBlack'),
         (NOTAIL_MK19, 'S1203NoTailMk19'), (NOTAIL_MK19_BLACK, 'S1203NoTailMk19Black')]
icon_pngs = []
for prefab, name in ICONS:
    rel = ICON_DIR + 'BVM_%s_UI.png' % name
    dst = os.path.join(MOD, rel)
    src_png = os.path.join(os.path.dirname(HERE), 'icons', '1x1', '%s_%s.png' % (name, ICON_DIST))
    if ICON_DIST and os.path.exists(src_png):   # new vehicles get their icon after their photo run
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if not os.path.exists(dst) or open(src_png, 'rb').read() != open(dst, 'rb').read():
            shutil.copyfile(src_png, dst)
            print('icon', rel)
    if os.path.exists(dst):
        icon_pngs.append(rel)
    # m_Image once the texture is built (the meta names the .edds resource)
    meta = os.path.join(MOD, rel[:-4] + '.edds.meta')
    if not os.path.exists(meta):
        meta = dst + '.meta'
    if os.path.exists(meta):
        m = re.search(r'Name "\{([0-9A-F]{16})\}([^"]+)"', open(meta, encoding='utf-8').read())
        if m:
            image = '{%s}%s' % (m.group(1), m.group(2).replace('.png', '.edds'))
            tpl = os.path.join(TPL, prefab)
            t = open(tpl, encoding='utf-8').read()
            t = re.sub(r'(\n(\s*)Name "[^"]*"\n)', lambda mm: mm.group(1) + mm.group(2) + 'm_Image "%s"\n' % image, t, count=1)
            open(tpl, 'w', encoding='utf-8', newline='\n').write(t)
            print('m_Image', prefab, image)

# ---------------------------------------------------------------- dash compass (copy of the Jackal's, user 2026-10-13)
# Sources (Blender FBX + texture) copied from the Bunkern Assault Vehicle Pack into this addon under our own names and
# GUIDs; BVM_AssetImportPlugin builds them (wb.ps1 -WaitFiles the two .xob + the .edds). Our metas are written once
# (Workbench may add to them later); the FBX keeps its source material name "Jackal_Compass".
import hashlib
JMK_DIR = os.path.join(os.path.dirname(MOD), 'BunkernAssaultVehiclePack', 'Assets', 'Vehicles', 'Wheeled', 'Jackal')


def bvm_guid(rel):
    return hashlib.sha1(('BVM-compass:' + rel).encode()).hexdigest()[:16].upper()


COMPASS_TEX = COMPASS_DIR + 'Data/BVM_Compass_BCR.edds'
COMPASS_EMAT = COMPASS_DIR + 'Data/BVM_Compass.emat'
COMPASS_XOBS = {'BVM_CompassHousing': 'Jackal_CompassHousing', 'BVM_CompassCard': 'Jackal_CompassCard'}
for src, dst in ((os.path.join(JMK_DIR, 'Data', 'Jackal_Compass_BCR.png'), COMPASS_TEX[:-5] + '.png'),) + tuple(
        (os.path.join(JMK_DIR, j + '.fbx'), COMPASS_DIR + b + '.fbx') for b, j in COMPASS_XOBS.items()):
    d = os.path.join(MOD, dst)
    os.makedirs(os.path.dirname(d), exist_ok=True)
    if not os.path.exists(d) or open(src, 'rb').read() != open(d, 'rb').read():
        shutil.copyfile(src, d)
        print('compass source', dst)
_reg_path = os.path.join(HERE, 'guid_registry.json')
_reg = __import__('json').load(open(_reg_path))
_reg.setdefault(COMPASS_EMAT, bvm_guid(COMPASS_EMAT))   # gen.py takes the emat GUID from its registry
__import__('json').dump(_reg, open(_reg_path, 'w'), indent=1, sort_keys=True)
_pf = ('PC', 'XBOX_ONE', 'XBOX_SERIES', 'PS4', 'PS5', 'HEADLESS')
_tex_meta = os.path.join(MOD, COMPASS_TEX) + '.meta'
if not os.path.exists(_tex_meta):
    _jm = open(os.path.join(JMK_DIR, 'Data', 'Jackal_Compass_BCR.edds.meta'), encoding='utf-8').read()
    _jm = re.sub(r'Name "[^"]+"', 'Name "{%s}%s"' % (bvm_guid(COMPASS_TEX), COMPASS_TEX), _jm, count=1)
    open(_tex_meta, 'w', encoding='utf-8', newline='\n').write(_jm)
    print('meta', COMPASS_TEX)
for b, j in COMPASS_XOBS.items():
    rel = COMPASS_DIR + b + '.xob'
    meta = os.path.join(MOD, rel) + '.meta'
    if os.path.exists(meta):
        continue
    jm = open(os.path.join(JMK_DIR, j + '.xob.meta'), encoding='utf-8').read()
    jm = re.sub(r'Name "[^"]+"', 'Name "{%s}%s"' % (bvm_guid(rel), rel), jm, count=1)
    jm = re.sub(r'AssignedMaterial "[^"]+"', 'AssignedMaterial "{%s}%s"' % (_reg[COMPASS_EMAT], COMPASS_EMAT), jm)
    open(meta, 'w', encoding='utf-8', newline='\n').write(jm)
    print('meta', rel)
emat(COMPASS_EMAT, '''
MatPBRBasic {
 Cull none
 BCRMap "{{ref:%s}}"
}
''' % COMPASS_TEX)
write(COMPASS, '''
GenericEntity {
 ID "6A840E7100000B01"
 components {
  MeshObject "{6A840E7100000B11}" {
   Object "{{ref:%sBVM_CompassHousing.xob}}"
  }
  Hierarchy "{6A840E7100000B12}" {
  }
  SlotManagerComponent "{6A840E7100000B13}" {
   Slots {
    EntitySlotInfo Card {
     Prefab "{{ref:%s}}"
    }
   }
  }
  BVM_CompassComponent "{6A840E7100000B14}" {
  }
 }
}
''' % (COMPASS_DIR, COMPASS_CARD))
write(COMPASS_CARD, '''
GenericEntity {
 ID "6A840E7100000B02"
 components {
  MeshObject "{6A840E7100000B21}" {
   Object "{{ref:%sBVM_CompassCard.xob}}"
  }
  Hierarchy "{6A840E7100000B22}" {
  }
 }
}
''' % COMPASS_DIR)

plugin = open(os.path.join(HERE, 'src', 'BVM_AssetImportPlugin.c'), encoding='utf-8').read()
plugin = plugin.replace('{{ICON_TEXTURES}}', ''.join('\t\tTexture("%s");\n' % rel for rel in icon_pngs)
                        + '\t\tTexture("%s");\n' % (COMPASS_TEX[:-5] + '.png')
                        + ''.join('\t\tModel("%s%s.fbx");\n' % (COMPASS_DIR, b) for b in COMPASS_XOBS))
write('Scripts/WorkbenchGame/BVM/BVM_AssetImportPlugin.c', plugin)

print('templates written; rendering')
rc = subprocess.call([sys.executable, '-I', GEN, TPL, MOD, TSV])
if rc:
    sys.exit(rc)
# Integrity - Coyota Offroad on game 1.8: its animation graph SR5.agf has one prediction with an empty name (node
# FLCloseDoor_OutAnim); 1.8 rejects the whole graph and every SR5 truck spawns as an empty shell (no wheels/physics).
# Patched copy at THEIR path + GUID (overrides theirs; we load after Coyota), the one line set to the name vanilla 1.8 uses
# there (S105/S1203 graphs). User OK'd shipping the patched copy 2026-10-12. Original kept in gen/coyota_src/SR5.agf.
# Remove once Integrity updates Coyota for 1.8.
SR5_AGF = 'Assets/Vehicles/Wheeled/Toyota_SR5/workspaces/SR5.agf'
SR5_AGF_GUID = 'F43C56AFA9DDE1A5'
agf = open(os.path.join(HERE, 'coyota_src', 'SR5.agf'), 'rb').read()
old = b'AnimSrcNodePrediction "{68EF1962A2790CE2}" {\r\n       Name ""'
assert agf.count(old) == 1, 'Coyota SR5.agf changed - recheck the fix'
agf = agf.replace(old, b'AnimSrcNodePrediction "{68EF1962A2790CE2}" {\r\n       Name "PredictionVehicleGetInEnter"')
assert b'Name ""' not in agf
os.makedirs(os.path.dirname(os.path.join(MOD, SR5_AGF)), exist_ok=True)
open(os.path.join(MOD, SR5_AGF), 'wb').write(agf)
agf_cfgs = ''.join('  AnimGraphFileResourceClass %s%s {\n  }\n' % (pf, '' if pf == 'PC' else ' : PC')
                   for pf in ('PC', 'XBOX_ONE', 'XBOX_SERIES', 'PS4', 'PS5', 'HEADLESS'))
open(os.path.join(MOD, SR5_AGF) + '.meta', 'w', encoding='utf-8', newline='\n').write(
    'MetaFileClass {\n Name "{%s}%s"\n Configurations {\n%s }\n}' % (SR5_AGF_GUID, SR5_AGF, agf_cfgs))
print('patched', SR5_AGF)

# gen.py writes metas only for .et/.conf/.ct: add the material metas (GUIDs from its registry)
import json
reg = json.load(open(os.path.join(HERE, 'guid_registry.json')))
cfgs = ''.join('  EMATResourceClass %s%s {\n  }\n' % (pf, '' if pf == 'PC' else ' : PC')
               for pf in ('PC', 'XBOX_ONE', 'XBOX_SERIES', 'PS4', 'PS5', 'HEADLESS'))
for rel in EMATS:
    open(os.path.join(MOD, rel) + '.meta', 'w', encoding='utf-8', newline='\n').write(
        'MetaFileClass {\n Name "{%s}%s"\n Configurations {\n%s }\n}' % (reg[rel], rel, cfgs))
    print('meta', rel)
