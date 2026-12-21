"""Bought parts as simple shapes, sizes from datasheets (see params.py and NOTES.md)."""
import cadquery as cq
from .params import *
from .printed import box, disc, LIFT_PLANE, SEN_PB, STUB_TOP, OPT_Z0
def mg995():
    """In place at the rear left corner, shaft at the shoulder."""
    x, y0 = -SHX, SHY - S_SHAFT; yc = y0 + S_L / 2; z = SERVO_Z
    s = box(x - S_W / 2, x + S_W / 2, y0, y0 + S_L, z, z + S_CASE).union(box(x - S_W / 2, x + S_W / 2, yc - S_EARL / 2, yc + S_EARL / 2, z + S_EAR_Z, z + S_EAR_Z + S_EAR_T))
    return s.union(disc(x, SHY, 2.95, z + S_CASE - 1, S_TOP - S_CASE + 1))
def horn(): return box(-HORN_SHORT, HORN_LONG, -HORN_W / 2, HORN_W / 2, Z0, Z0 + HORN_T).union(disc(0, 0, HORN_HUB / 2, Z0 - 3.5, 3.5 + HORN_T)).cut(disc(0, 0, 2.95, Z0 - 4, S_TOP - HORN_Z + 4))
def mg90s():
    """Shaft on +Z through the origin, case top at Z = 0, body towards +X."""
    s = box(-M_SHAFT, M_L - M_SHAFT, -M_W / 2, M_W / 2, -M_CASE, 0)
    c = M_L / 2 - M_SHAFT; z = -M_CASE + M_EAR
    return s.union(box(c - M_EARL / 2, c + M_EARL / 2, -M_W / 2, M_W / 2, z, z + M_EAR_T)).union(disc(0, 0, 2.4, -1, M_TOP - M_CASE + 1))
def small_horn(length):
    """Supplied horn on the MG90S, trimmed to this length. Same frame as mg90s()."""
    h = disc(0, 0, M_HUB / 2, 1.2, M_ARM_1 - 1.2).union(box(-length / 2, length / 2, -M_ARM_W / 2, M_ARM_W / 2, M_ARM_0, M_ARM_1))
    return h.cut(disc(0, 0, 2.4, 0, M_TOP - M_CASE)).cut(disc(0, 0, 1.0, 0, 9))
def lift_horn(down): return cq.Workplane(obj=small_horn(M_ARM_L).rotate((0, 0, 0), (0, 0, 1), -math.degrees(down / LIFT_R)).val().moved(LIFT_PLANE(PIN_X, CASE_Y, PIN_Z).location))
def lift_servo(): return cq.Workplane(obj=mg90s().val().moved(LIFT_PLANE(PIN_X, CASE_Y, PIN_Z).location))
def bearing(d=BRG_D, h=BRG_H, b=BRG_B): return disc(0, 0, d / 2, 0, h).cut(disc(0, 0, b / 2, -1, 10))
def probe(): return disc(0, 0, PR_D / 2, HB - 11, PR_L).union(disc(0, 0, .4, HB - 15, 5))

def esp32():
    """ESP32 DevKit V1 in the frame of its tray: USB to -x, components to the wall, pins outwards. Typical sizes."""
    m, y = ESP_B + ESP_W / 2, ESP_D; l = ESP_L / 2
    b = box(-l, l, y, y + ESP_T, ESP_B, ESP_B + ESP_W)
    b = b.union(box(l - 25.5, l, y - 3.2, y, m - 9, m + 9)).union(box(-l - 1, -l + 5, y - 2.9, y, m - 4, m + 4))
    for e in (-1, 1):
        z = m + e * 12.7
        b = b.union(box(-19.05, 19.05, y + ESP_T, y + ESP_T + 2.5, z - 1.25, z + 1.25))
        for i in range(15): b = b.union(box(-17.78 + 2.54 * i - .32, -17.78 + 2.54 * i + .32, y - 1.5, y + ESP_T + 8.5, z - .32, z + .32))
    return b

def magnet(): return disc(0, 0, MAG_D / 2, STUB_TOP - MAG_H, MAG_H)
def angle_sensor():
    """Common white AS5600 module, 23 x 23 mm, turned chip side DOWN over the rear left shaft: four corner holes 17 mm apart,
    SOIC-8 chip in the middle underneath, 3 + 4 header holes along two edges with the wires soldered on the top side."""
    x, y, h = -SHX, SHY, SEN_HOLE_PITCH / 2
    s = box(x - SEN_W / 2, x + SEN_W / 2, y - SEN_W / 2, y + SEN_W / 2, SEN_PB, SEN_PB + SEN_T)
    for ex in (-1, 1):
        for ey in (-1, 1): s = s.cut(disc(x + ex * h, y + ey * h, 1.6, SEN_PB - 1, SEN_T + 2))
    s = s.union(box(x - 2.0, x + 2.0, y - 2.5, y + 2.5, SEN_PB - SEN_CHIP, SEN_PB))                   # the chip
    for k in range(3): s = s.union(disc(x - 9.0, y + (k - 1) * 2.54, .45, SEN_PB + SEN_T, 3))         # VCC OUT GND wires
    for k in range(4): s = s.union(disc(x + 9.0, y + (k - 1.5) * 2.54, .45, SEN_PB + SEN_T, 3))       # DIR SCL SDA GPO wires
    return s
def slot_sensor():
    """ITR9608 upside down in the slider hood, slot open downwards."""
    x0, x1 = -OPT_W / 2, OPT_W / 2; z1 = OPT_Z0 + OPT_H
    s = box(x0, x1, -OPT_L / 2, OPT_L / 2, OPT_Z0, z1).cut(box(x0 - 1, x1 + 1, -OPT_SLOT / 2, OPT_SLOT / 2, OPT_Z0 - 1, OPT_Z0 + 7))
    for y in (-4.5, -2.0, 2.0, 4.5): s = s.union(box(-.3, .3, y - .3, y + .3, z1, z1 + 6))
    return s
