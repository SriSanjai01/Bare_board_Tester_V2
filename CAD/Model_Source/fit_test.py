"""Fit test: two small print plates cut out of the real parts, so they fit exactly like the real joints.
Plate 1: do the printed joints go together on this printer?  Plate 2: do the bearings, motors and sensors you bought fit?
Run in this folder: python fit_test.py <output folder>"""
import sys, os, math
import cadquery as cq
from parts.params import *
from parts import printed as P
V = cq.Vector; box, disc = P.box, P.disc
def cut_out(p, tool, down, bed=None):
    """The piece of p inside tool, turned the way the real part is printed. bed: height of a new face on the print bed, gets the smaller first layers."""
    s = p.intersect(tool)
    if bed is not None: s = P.foot(cq.Workplane(obj=s.solids().vals()[0]), bed)
    s = s.solids().vals(); assert len(s) == 1, len(s)
    return s[0].rotate(V(), V(1, 0, 0), down) if down else s[0]
def joints():
    c = P.SEAM[0]; g = SEAM_G; gx0, gx1, gy = RACK_X - FIT - GW, RACK_X + SLD_X + FIT + GW, SLD_Y / 2 + FIT + GW; top = HB + 62
    low = PIN_Z + (math.ceil((top - 29 - PIN_Z) / math.pi) + .5) * math.pi          # the slider is cut in the middle of a tooth, or the next one would begin in the air
    pocket = P.quarter(True).intersect(box(-13, 0, -c - 10.5, -c + 10.5, KEY_Z0, DECK_Z))
    pocket = pocket.union(box(-13, -g, -c - 23, -c - 10, KEY_Z0 + 18, DECK_Z)).cut(disc(-6.6, -c - 17, LOCK_HOLE / 2, 0, 100))      # with a hole for a lock pin
    return {
        "pocket": cut_out(pocket, box(-20, 0, -c - 30, -c + 20, 0, 200), 180, DECK_Z),
        "tab": cut_out(P.quarter(False), box(-15, 9, c - 9, c + 9, KEY_Z0, DECK_Z), 180, DECK_Z),
        "guide": cut_out(P.head(), box(gx0, gx1, -gy, gy, GUIDE_TOP - 14, GUIDE_TOP), 0, GUIDE_TOP - 14),
        "slider piece": cut_out(P.slider(), box(-60, HOOD_IN, -20, 20, low, top), 0, low),
        "pin": P.lock_pin(7).val(),
    }
HOOD_IN = RACK_X + SLD_X + RUN + .1
def seat(d, h, mid):
    """Ring with one bearing seat, made like the ones in the arms."""
    b = disc(0, 0, d / 2 + 3, 0, h + 3).cut(disc(0, 0, d / 2, -1, h + 1)).cut(disc(0, 0, mid, -1, h + 9))
    return P.add_all(P.foot(P.ceiling(b, 0, h, d / 2, mid), 0), P.ring_ridges(0, 0, d / 2, h / 2, h - 1.6, SEAT_RIB, -1)).val()
def motor_frame():
    """The hole for the MG995 with its ridges, as in the drive bracket."""
    x, y0, y1 = S_W / 2 + GAP, -GAP, S_L + GAP
    b = P.foot(box(-x - 3, x + 3, y0 - 3, y1 + 3, 0, 6).cut(box(-x, x, y0, y1, -1, 7)), 0)
    hold = [P.ridge((e * x, v, 3.2), (-e, 0, 0), (0, 0, 1), 4) for e in (-1, 1) for v in (6, S_L - 6)]
    return P.add_all(b, hold + [P.ridge((0, y0, 3.2), (0, 1, 0), (0, 0, 1), 4), P.ridge((0, y1, 3.2), (0, -1, 0), (0, 0, 1), 4)]).val()
def bought():
    return {
        "seat 608": seat(EB_SEAT, EB_H, 8.0),
        "seat 625": seat(BRG_SEAT, BRG_H, 6.0),
        "stub 608": cut_out(P.crank(1.5), disc(0, 0, 8, TOP_BRG - 6, 40), 0),
        "big horn": cut_out(P.crank(1.5), box(-15, 27, -15, 15, Z0, Z0 + 5), 0),
        "small horn": P.lift_gear().val().rotate(V(), V(1, 0, 0), 180),
        "angle sensor": cut_out(P.bridge(), box(-SHX - 14, -SHX + 20, SHY - 14, SHY + 14, P.SEN_PB - SEN_UNDER - 1.2, P.SEN_TOP + 1), 90),
        "touch sensor and probe": cut_out(P.slider(), box(P.HOOD_X0 + .1, 20, -20, 20, HB - 1, 300), 0),
        "big motor": motor_frame(),
        "collar": P.probe_collar().val(), "flag": P.probe_flag().val(),
    }
def plate(parts, width, gap=6.0):
    """Rows of pieces, all standing on the bed."""
    x = y = row = 0.0; out = []
    for name, s in parts.items():
        b = s.BoundingBox()
        if x and x + b.xlen > width: x, y, row = 0.0, y + row + gap, 0.0
        out.append((name, s.translate(V(x - b.xmin, y - b.ymin, -b.zmin)))); x += b.xlen + gap; row = max(row, b.ylen)
    return out
PLATES = (("fit_test_1_joints", joints, 100), ("fit_test_2_bought_parts", bought, 110))
if __name__ == "__main__":
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    for name, make, width in PLATES:
        items = plate(make(), width); whole = cq.Compound.makeCompound([s for _, s in items]); b = whole.BoundingBox()
        whole.exportStl(os.path.join(out, name + ".stl"), .02, .1); whole.exportStep(os.path.join(out, name + ".step"))
        cq.exporters.export(cq.Workplane(obj=whole), os.path.join(out, name + ".amf"), "AMF", tolerance=.02, angularTolerance=.1)
        print(f"{name}: {b.xlen:.0f} x {b.ylen:.0f} x {b.zlen:.0f} mm, {whole.Volume() / 1000:.1f} cm3")
        for n, s in items: q = s.BoundingBox(); print(f"   {n:24s} {q.xlen:5.1f} x {q.ylen:5.1f} x {q.zlen:5.1f}  {s.Volume() / 1000:5.2f} cm3  valid {s.isValid()}")
