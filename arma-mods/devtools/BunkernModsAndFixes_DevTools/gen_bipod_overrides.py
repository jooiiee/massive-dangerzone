"""Writes the bipod prefab overrides of Bunkern Mods and Fixes (Attachment Framework UTG 360 bipod on the
FN SCAR-L/H and FN ARKA bottom rails).

Each file is a diff override of another mod's prefab: same path + GUID, no parent line, so it only does something
when that mod is loaded (no gproj dependency on the SCAR / ARKA mods - soft fail). Run with python -I.

Per weapon:
  - AFW_BipodControllerComponent with a stabilizer bone nothing else uses (the AFW controller moves it down by the
    bipod's leg length when the bipod is unfolded)
  - the existing rest point (AimingModifierAttributes) gets a stabilization point on that bone, placed at the bipod
    mount (bone + offset = mount spot)
  - a BMF_ExclusiveAttachmentSlotComponent of type AFW_AttachmentRISBipod at the foregrip spot, exclusive with the
    weapon's own foregrip slot (one or the other)
"""
import os
import sys

ADDON = os.path.join(os.path.expanduser("~"), "Documents", "My Games", "ArmaReforgerWorkbench", "addons", "BunkernModsAndFixes")

META = """MetaFileClass {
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
}
"""


def vec(v):
    return " ".join(("%.4f" % x).rstrip("0").rstrip(".") if x != 0 else "0" for x in v)


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def prefab(w):
    # mount spot in model space = slot pivot bone + slot offset
    mount = tuple(p + o for p, o in zip(w["slot_bone_pos"], w["slot_offset"]))
    stab_offset = sub(mount, w["stab_bone_pos"])
    point = ' "Point info" DeploymentPointInfo %s {\n' % w["deploy_name"]
    if w.get("deploy_pivot"):
        point += '         PivotID "%s"\n' % w["deploy_pivot"]
    point += "         Offset %s\n        }\n" % vec(w["deploy_offset"])
    extra = ""
    if w.get("stabilization_size"):
        extra = "        StabilizationSize %s\n" % vec(w["stabilization_size"])
    exclusive = ""
    if w["exclusive_with"]:
        exclusive = "     m_aExclusiveWithSlots {\n%s     }\n" % "".join('      "%s"\n' % s for s in w["exclusive_with"])
    slot_offset = ""
    if any(w["slot_offset"]):
        slot_offset = "      Offset %s\n" % vec(w["slot_offset"])
    return f"""GenericEntity {{
 ID "CFBAA4B725411E45"
 components {{
  AFW_BipodControllerComponent "{{B3F0000000000001}}" {{
   m_sStabilizerBoneName "{w["stab_bone"]}"
  }}
  SCR_WeaponAttachmentsStorageComponent "{{51F080D5CE45A1A2}}" {{
   Attributes SCR_ItemAttributeCollection "{{51F080D5C64F12C5}}" {{
    CustomAttributes {{
     AimingModifierAttributes "{{566C7D15A071B88E}}" {{
      DeploymentPoints {{
       PivotPointInfoItem "{{{w["deploy_id"]}}}" {{
       {point}{extra}        StabilizationPoints {{
         DeploymentPointInfo bmf_bipod_stabilizer {{
          PivotID "{w["stab_bone"]}"
          Offset {vec(stab_offset)}
         }}
        }}
       }}
      }}
     }}
    }}
   }}
  }}
  WeaponComponent "{{CFBAA4B706BA66E8}}" {{
   components {{
    BMF_ExclusiveAttachmentSlotComponent "{{B3F0000000000002}}" {{
     AttachmentSlot InventoryStorageSlot BMF_Bipod {{
      PivotID "{w["slot_bone"]}"
{slot_offset}      InspectionWidgetOffset {vec(w["inspect"])}
     }}
     AttachmentType AFW_AttachmentRISBipod "{{B3F0000000000003}}" {{
     }}
     ShowInInspection 1
{exclusive}    }}
   }}
  }}
 }}
}}
"""


# Bone positions read from the models with JackalMWMIK_DevTools/tools/xob_bones.py (2026-10-18).
SCAR_SIGHT_MODE = (0.0001, 0.1385, -0.0667)
ARKA_CHAMBER_001 = (-0.0004, 0.0866, 0.1183)

WEAPONS = [
    dict(path="Prefabs/Weapons/Rifles/SCARL/Rifle_SCARL_Base.et", guid="FBDC258D83013B73",
         stab_bone="w_sight_mode", stab_bone_pos=SCAR_SIGHT_MODE,
         slot_bone="slot_risattachment_ugl", slot_bone_pos=(0.0, 0.0409, 0.0981), slot_offset=(0.0, -0.0008, 0.137),  # user mark 2026-10-18: 2 cm lower than the foregrip spot
         inspect=(0.0, 0.0293, 0.2897), exclusive_with=["Foregrip"],
         deploy_id="61785E090D534953", deploy_name="deploy", deploy_pivot="Scene_Root", deploy_offset=(0.0, 0.0889, 0.4675)),
    dict(path="Prefabs/Weapons/Rifles/SCARH/Rifle_SCARH_Base.et", guid="EC0B2A922E4AD1AB",
         stab_bone="w_sight_mode", stab_bone_pos=SCAR_SIGHT_MODE,
         slot_bone="slot_foregrip", slot_bone_pos=(0.0, 0.0572, 0.2391), slot_offset=(0.0, -0.02, 0.0),  # as the SCAR-L
         inspect=(0.0, 0.022, 0.2897), exclusive_with=["Foregrip"],
         deploy_id="626D710221D2C384", deploy_name="deploy", deploy_offset=(0.0, 0.0858, 0.5148)),
]
for variant, front in (("14.5_BLACK", 0.38), ("14.5_FDE", 0.38), ("CQC_11.5_BLACK", 0.335), ("CQC_11.5_FDE", 0.335)):
    WEAPONS.append(dict(
        path="Prefabs/Weapons/Rifles/ARKA/TGZ_FN_ARKA_%s.et" % variant,
        guid={"14.5_BLACK": "9665E55269D35A47", "14.5_FDE": "7AF15930C3A992ED",
              "CQC_11.5_BLACK": "AA35956AADAACD02", "CQC_11.5_FDE": "926D1C7BAFF88172"}[variant],
        stab_bone="barrel_chamber.001", stab_bone_pos=ARKA_CHAMBER_001,
        slot_bone="slot_front_grip", slot_bone_pos=(-0.0004, 0.0654, 0.3072), slot_offset=(0.0, -0.03, 0.0),  # user mark 2026-10-18: 3 cm lower
        inspect=(0.0, 0.03, 0.3072), exclusive_with=[],
        # the ARKA inherits the vanilla M16A2 rest point; move it to the ARKA's handguard front
        deploy_id="5A8ABE3D0B1123A8", deploy_name="dp", deploy_pivot="Scene_Root", deploy_offset=(0.0, 0.087, front),
        stabilization_size=(0.05, 0.12, 0.37)))


def main():
    for w in WEAPONS:
        out = os.path.join(ADDON, *w["path"].split("/"))
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, "w", encoding="utf-8", newline="\n") as f:
            f.write(prefab(w))
        with open(out + ".meta", "w", encoding="utf-8", newline="\n") as f:
            f.write(META % (w["guid"], w["path"]))
        print("wrote", w["path"])


if __name__ == "__main__":
    sys.exit(main())
