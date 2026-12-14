"""Generate the templates for the A-29's separately modelled moving parts (see blender/split_parts.py):
one prefab per part (mesh only) and the airframe slots that attach them to their bones.
usage: python gen_parts.py <templates_dir>   (then run gen.py)"""
import sys, os, re

T = sys.argv[1]
PARTS = ['aileron_l_bone', 'aileron_r_bone', 'elevator_l_bone', 'elevator_r_bone', 'rudder_bone', 'airbrake_bone',
         'stick', 'gear_nose', 'gear_door_nose', 'gear_main_l', 'gear_main_r', 'wheel_nose', 'wheel_main_l', 'wheel_main_r', 'compass', 'compass_rear', 'adi', 'asi', 'flap_l_bone', 'flap_r_bone']
# (slot name, prefab name, model, pivot bone or None)
ENTRIES = [('Prop', 'A29_Propeller', 'A29_Prop', 'prop'), ('PylonsOuter', 'A29_PylonsOuter', 'A29_Pylons', None)]
ENTRIES += [('Part_' + p, 'A29_Part_' + p, 'A29_Part_' + p, p) for p in PARTS]
# annunciator lamps (lit overlays in aircraft model space, switched visible by A29_VisualsComponent)
ENTRIES += [('Lamp%d' % i, 'A29_Lamp_%d' % i, 'A29_Lamp_%d' % i, None) for i in range(1, 11)]
# up-front panel LCD (weapon / ammo readout drawn through a render target by A29_VisualsComponent)
ENTRIES += [('Lcd', 'A29_Part_lcd', 'A29_Part_lcd', None)]
# blur disc: BLUR_LAYERS faint stacked copies (3 mm apart along the prop axis) switched on one by one = fade-in
BLUR_LAYERS = 4

PREFAB = ('GenericEntity {\n ID "{{id}}"\n components {\n  MeshObject "{{{id}}}" {\n'
          '   Object "{{ref:Assets/Vehicles/Planes/A29/%s.xob}}"\n  }\n  Hierarchy "{{{id}}}" {\n  }\n }\n}\n')
vp = os.path.join(T, 'Prefabs/Vehicles/Planes/A29/VehParts')
for slot, prefab, model, bone in ENTRIES + [('PropBlur', 'A29_PropBlur', 'A29_PropBlur', 'prop')]:
    open(os.path.join(vp, prefab + '.et'), 'w', newline='\n').write(PREFAB % model)

slots = ''
for slot, prefab, model, bone in ENTRIES:
    pivot = ('     PivotID "%s"\n' % bone) if bone else ''
    slots += '    EntitySlotInfo %s {\n%s     Prefab "{{ref:Prefabs/Vehicles/Planes/A29/VehParts/%s.et}}"\n    }\n' % (slot, pivot, prefab)
for i in range(BLUR_LAYERS):
    slots += ('    EntitySlotInfo PropBlur%d {\n     PivotID "prop"\n     Offset 0 0 %.3f\n'
              '     Prefab "{{ref:Prefabs/Vehicles/Planes/A29/VehParts/A29_PropBlur.et}}"\n    }\n') % (i + 1, 0.003 * i)

block = '  SlotManagerComponent "{55BCE45E438E4CFF}" {\n   Slots {\n' + slots + '   }\n  }\n'
base = os.path.join(T, 'Prefabs/Vehicles/Planes/A29/A29_SuperTucano_base.et')
s = open(base, encoding='utf-8').read()
s, n = re.subn(r'  SlotManagerComponent "\{55BCE45E438E4CFF\}" \{\n   Slots \{\n.*?\n   \}\n  \}\n', block, s, count=1, flags=re.S)
assert n == 1, 'slot block not found'
open(base, 'w', encoding='utf-8', newline='\n').write(s)
print('parts:', len(ENTRIES), 'blur layers:', BLUR_LAYERS)
