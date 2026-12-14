"""Shared dimensions and texture-atlas layout for the Silva Field-style compass.

Used by tools/make_textures.py (Pillow) and blender/build_compass.py (UVs), so geometry and print line up.
Units: millimetres. Model frame (Blender): x right, y forward (direction of travel), z up; origin = capsule
centre on the underside of the baseplate (vanilla compasses have their grip point at the origin too).
Texture pixel coordinates: x right, y DOWN (PIL). Blender UV v = 1 - y / ATLAS.
"""

ATLAS = 2048                      # both atlases are square

# --- baseplate (Silva Field: 85 x 54 x 11 mm overall) ---
PLATE_W = 54.0                    # x
PLATE_L = 85.0                    # y
PLATE_T = 2.0                     # thickness
PLATE_REAR = -24.0                # y of the rear edge (capsule centre at y 0)
PLATE_FRONT = PLATE_REAR + PLATE_L  # +61
PLATE_CORNER_R = 5.0
LANYARD_HOLE = (-21.0, -19.0)     # x, y (rear left corner)
LANYARD_HOLE_R = 1.6

# --- housing ---
BEZEL_R_OUT = 20.5
BEZEL_R_IN = 16.5                 # printed ring = BEZEL_R_IN..BEZEL_R_OUT
BEZEL_Z0 = PLATE_T                # sits on the plate
BEZEL_H = 9.0                     # top at 11 mm
CAPSULE_R = 16.5                  # liquid capsule inner radius (= BEZEL_R_IN)
CAPSULE_FLOOR_Z = PLATE_T + 1.0   # printed floor (orienting arrow, meridian lines)
NEEDLE_Z = PLATE_T + 4.5
NEEDLE_LEN = 25.0                 # tip to tip (north half fits inside the orienting arrow)
NEEDLE_W = 4.0
LID_Z = PLATE_T + 8.0             # clear top of the capsule
INDEX_Y = BEZEL_R_OUT + 1.5       # read-off index mark on the plate, in front of the bezel

# --- body atlas (opaque: bezel ring, rubber, needle, rim, lanyard) ---
# bezel top: square [-BEZEL_R_OUT-0.5, +BEZEL_R_OUT+0.5] mm projected top-down into px box BODY_BEZEL
BODY_BEZEL = (0, 0, 1024, 1024)
BODY_BEZEL_HALF = BEZEL_R_OUT + 0.5
# solid swatches (x0, y0, x1, y1) in px
SW_RUBBER = (1024, 0, 1280, 256)
SW_NEEDLE_RED = (1280, 0, 1536, 256)
SW_NEEDLE_WHITE = (1536, 0, 1792, 256)
SW_LANYARD = (1792, 0, 2048, 256)
SW_RIM = (1024, 256, 1280, 512)
SW_LUMI = (1280, 256, 1536, 512)  # luminous paint (emissive)

# --- print atlas (translucent: baseplate print, capsule floor, clear glass) ---
# baseplate top: plate rectangle x[-27,27] y[REAR,FRONT] -> px box PRINT_PLATE (x right, y DOWN = plate forward is UP)
PRINT_PLATE = (0, 0, 1024, 1612)
# capsule floor: square [-CAPSULE_R, CAPSULE_R] -> px box PRINT_FLOOR
PRINT_FLOOR = (1024, 0, 2048, 1024)
SW_CLEAR = (1024, 1024, 1536, 1536)   # clear acrylic (plate edges, underside)
SW_LID = (1536, 1024, 2048, 1536)     # capsule lid: nearly invisible so the needle reads well


def plate_mm_to_px(x, y):
    """baseplate mm -> print-atlas px (forward = up in the image)."""
    x0, y0, x1, y1 = PRINT_PLATE
    u = (x + PLATE_W / 2) / PLATE_W
    v = (PLATE_FRONT - y) / PLATE_L
    return x0 + u * (x1 - x0), y0 + v * (y1 - y0)


def floor_mm_to_px(x, y):
    x0, y0, x1, y1 = PRINT_FLOOR
    u = (x + CAPSULE_R) / (2 * CAPSULE_R)
    v = (CAPSULE_R - y) / (2 * CAPSULE_R)
    return x0 + u * (x1 - x0), y0 + v * (y1 - y0)


def bezel_mm_to_px(x, y):
    x0, y0, x1, y1 = BODY_BEZEL
    h = BODY_BEZEL_HALF
    return x0 + (x + h) / (2 * h) * (x1 - x0), y0 + (h - y) / (2 * h) * (y1 - y0)


def swatch_centre(sw):
    return (sw[0] + sw[2]) / 2, (sw[1] + sw[3]) / 2
