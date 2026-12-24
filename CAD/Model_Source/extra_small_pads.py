"""Four extra clamp pads for boards under 60 mm. An extra print: the model and its 106 pieces stay as they are.
They slide onto the same racks and use the same pins as the small pads, only their face stands 20 mm further in.
Boards: 40 mm and more each way, or as narrow as 20 mm if width and depth together make at least 100 mm (then the pads of a corner still pass each other).
Run in this folder: python extra_small_pads.py <output folder>"""
import os, sys
import cadquery as cq
from parts.params import *
from parts import printed as P
WP, box, V = cq.Workplane, P.box, cq.Vector
OFF_XS = 48.0                                # slide key behind the pad face. The firmware knows this number too: clampShift in arm_math.h
PASS = 40.0 / 2 - D_K - 2.0                  # the corner towards the other pad is cut off along v = u + PASS: 2.8 mm of air between two of these pads on a 40 x 40 mm board
def letters(v0):
    """XS, cut 0.6 mm deep into the top, so nobody mistakes these pads for the small ones."""
    h, w, t, u0, z = 6.5, 4.4, 1.0, 16.5, SEAT_Z - .4 - .6
    bar = lambda a, b, c, d: box(u0 - b, u0 - a, v0 + c, v0 + d, z, z + 5)      # a, b: from the foot of the letter upwards, c, d: to the right
    lean = math.degrees(math.atan2(w - t, h)); at = (u0 - h / 2, v0 + w / 2); long = math.hypot(h, w - t)
    x = [WP("XY", origin=(*at, z)).transformed(rotate=(0, 0, e * lean)).rect(long, t).extrude(5) for e in (-1, 1)]
    s = [bar(a, b, w + 1.6 + c, w + 1.6 + d) for a, b, c, d in ((0, t, 0, w), (h / 2 - t / 2, h / 2 + t / 2, 0, w), (h - t, h, 0, w), (h / 2, h, 0, t), (0, h / 2, w - t, w))]
    return x + s
def pad(mirrored=False):
    """Like the pad in parts/printed.py: face at u = 0, board towards -u, ledge under the board, fence, lip over its edge. mirrored: for the front and the back."""
    z0 = DECK_Z + ZGAP; off, zl = OFF_XS, BOARD_Z + .2
    p = box(-6, 6, PAD_V0, PAD_V1, z0, SEAT_Z).union(box(0, 6, PAD_V0, PAD_V1, z0, zl + LIP_T)).union(WP("XZ", origin=(0, PAD_V1, 0)).polyline([(1, zl), (0, zl), (-LIP, zl + LIP), (-LIP, zl + LIP_T), (1, zl + LIP_T)]).close().extrude(PAD_V1 - PAD_V0))
    p = p.union(box(0, off + KEY_L / 2, PAD_V0, 9, z0, SEAT_Z - .4))
    p = p.cut(WP("XY", origin=(0, 0, z0 - 1)).polyline([(-30, PASS - 30), (12 - PASS, 12), (-30, 12)]).close().extrude(20))
    p = p.cut(WP("YZ", origin=(off - KEY_L / 2 - GAP, 0, 0)).polyline(P.key_outline(GAP)).close().extrude(80))
    p = P.foot(P.hole_in_roof(p.cut(P.disc(off + P.KEY_PIN, 0, LOCK_HOLE / 2, z0, 20)), off + P.KEY_PIN, 0, LOCK_HOLE / 2, z0 + 5 + GAP, KEY_W / 2 - FIT + GAP), z0)
    return P.cut_all(p.mirror("XZ"), letters(4.4)) if mirrored else P.cut_all(p, letters(-14.8))
PRINTS = (("pad_extra_small_20-60mm_x2", False), ("pad_extra_small_mirror_20-60mm_x2", True))
if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    for name, mirrored in PRINTS:
        p = pad(mirrored); s = p.val(); assert s.isValid() and len(p.solids().vals()) == 1, name
        b = s.BoundingBox(); s = s.translate(V(-b.xmin, -b.ymin, -b.zmin))
        s.exportStl(os.path.join(out, name + ".stl"), .04, .15); s.exportStep(os.path.join(out, name + ".step"))
        print(f"{name}: {b.xlen:.1f} x {b.ylen:.1f} x {b.zlen:.1f} mm, {s.Volume() / 1000:.1f} cm3")
