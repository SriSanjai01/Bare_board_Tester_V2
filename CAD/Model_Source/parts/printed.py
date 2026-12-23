"""Every printed part, built in its own frame (moving parts) or in place (base). One function per part."""
import math
from functools import lru_cache
import cadquery as cq
from .params import *
from .gears import gear_points, rack_points, PLAY, ADD
WP = cq.Workplane; V = cq.Vector
FONT = "C:/Windows/Fonts/ARIALNB.TTF"      # Arial Narrow Bold
def disc(x, y, r, z, h): return WP("XY", origin=(x, y, z)).circle(r).extrude(h)
def box(x0, x1, y0, y1, z0, z1): return WP("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))
def hull2(a, ra, b, rb, z, h):
    """Two discs joined by their outer tangents."""
    dx, dy = b[0] - a[0], b[1] - a[1]; d = math.hypot(dx, dy); t = math.atan2(dy, dx); k = math.acos((ra - rb) / d)
    p = lambda c, r, w: (c[0] + r * math.cos(w), c[1] + r * math.sin(w))
    w = WP("XY", origin=(0, 0, z)).moveTo(*p(a, ra, t + k)).threePointArc(p(a, ra, t + math.pi), p(a, ra, t - k))
    return w.lineTo(*p(b, rb, t - k)).threePointArc(p(b, rb, t), p(b, rb, t + k)).close().extrude(h)
def polar(r, deg, o=(0, 0)): return (o[0] + r * math.cos(math.radians(deg)), o[1] + r * math.sin(math.radians(deg)))

T30 = math.tan(math.pi / 6)
def dove(neck, wide, depth, gap=0.0, over=1.0):
    """Puzzle tab outline in its own frame: root on x = 0, going to +x. A straight neck, then flanks that stand 60 degrees to the pull:
    0.1 mm of room lets the tab move only 0.12 mm. gap: room on every side, for its pocket."""
    n, w, x1 = neck / 2, wide / 2, depth - 1.0; x0 = x1 - (w - n) * T30
    half = [(-over, n + gap), (x0 - gap * T30, n + gap), (x1 - gap * T30, w + gap)] + ([(depth + gap, w + gap)] if gap else [(depth - .6, w), (depth, w - .6)])
    return [(x, -y) for x, y in half] + half[::-1]
def rail_dove(neck, wide, depth, gap=0.0, over=1.0):
    """Flatter dovetail for a rail that is printed lying: opening on x = 0, going to +x."""
    n, w = neck / 2 + gap, wide / 2 + gap
    end = [(depth + gap, -w), (depth + gap, w)] if gap else []
    return [(-over, -n), (0, -n), (depth, -w), *end, (depth, w), (0, n), (-over, n)]
def stack(rings):
    """Body from rings of points lying over each other, made of flat faces only."""
    face = lambda *q: cq.Face.makeFromWires(cq.Wire.makePolygon([V(*x) for x in q], close=True)); n = len(rings[0]); f = [face(*rings[0]), face(*rings[-1])]
    for a, b in zip(rings, rings[1:]):
        for i in range(n):
            j = (i + 1) % n; f.append(face(a[i], a[j], b[j], b[i]))
    return cq.Workplane(obj=cq.Solid.makeSolid(cq.Shell.makeShell(f)))
def ridge(p, n, run, length, h=RIB, w=1.5, flat=.2, slope=1.0):
    """Small ridge that fills the room of a joint. p: middle of its foot on the face, n: out of the face, run: the way the joint
    slides together. Its sides and ends slope, so it goes in easily and gives way if a print is too big."""
    pl = cq.Plane(origin=p, xDir=run, normal=n)
    ring = lambda a, b, z: [pl.toWorldCoords((x * a / 2, y * b / 2, z)).toTuple() for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    return stack([ring(length, w, -.15), ring(length, w, 0), ring(length - 2 * slope, flat, h)])      # 0.15 mm of it stand inside the part
def add_all(p, tools): return cq.Workplane(obj=p.val().fuse(*[v for h in tools for v in h.solids().vals()]))
def foot(p, z):
    """The outline that lies on the print bed at height z is cut back a little (0.35 mm, then 0.15 mm), because the first layers always come out wider.
    Slopes that start at the outline go with it (0.5 mm), or they would begin as loose threads."""
    solid = p.val(); up = 1 if abs(solid.BoundingBox().zmin - z) < 1e-6 else -1; rings = []
    for f in solid.Faces():
        q = f.BoundingBox()
        if f.geomType() != "PLANE" or abs(q.zmin - z) > 1e-6 or abs(q.zmax - z) > 1e-6: continue
        for w, way in [(f.outerWire(), -1)] + [(w, 1) for w in f.innerWires()]:
            try: full = cq.Face.makeFromWires((w.offset2D(.5, "intersection") if way < 0 else [w])[0])
            except ValueError: full = cq.Face.makeFromWires(w)
            for d, z0, z1 in ((.35, 0, .2), (.15, .2, .4)):
                try: new = w.offset2D(way * d, "intersection")
                except ValueError: new = w.offset2D(way * d, "arc")
                prism = lambda g, a, h: cq.Solid.extrudeLinear(g, V(0, 0, up * h)).moved(cq.Location(V(0, 0, up * a)))
                keep = [cq.Face.makeFromWires(n) for n in new]; big, small = ([full], keep) if way < 0 else (keep, [full])
                rings += [prism(g, z0 - .1, z1 - z0 + .1).cut(*[prism(h, z0 - 1, z1 - z0 + 2) for h in small]) for g in big]
    return cq.Workplane(obj=solid.cut(*rings))
def tab(size, z0, z1, gap=0.0, over=1.0, slope=None, ribs=(), end=None, neck=None):
    """Upright puzzle tab in its own frame: root on x = 0, pointing to +x. gap: its pocket. slope: cut off at 45 degrees from this
    height at the root, so it prints without supports. ribs: heights of the ridges on both flanks,
    end: height of the one on its end, neck: height of the two on its neck."""
    n, w, d = size
    t = WP("XY", origin=(0, 0, z0)).polyline(dove(n, w, d, gap, over)).close().extrude(z1 - z0)
    if slope is not None: t = t.cut(WP("XZ", origin=(0, 30, 0)).polyline([(0, slope), (12, slope - 12), (12, slope + 40), (0, slope + 40)]).close().extrude(60))
    x1 = d - 1; xm = x1 - (w - n) / 4 * T30; c = math.cos(math.pi / 6)
    r = [ridge((xm, e * (n + w) / 4, z), (-c, e * .5, 0), (0, 0, 1), 5, w=min(1.5, (w - n) * .33)) for z in ribs for e in (-1, 1)]
    if end: r.append(ridge((d, 0, end), (1, 0, 0), (0, 0, 1), 6))
    if neck: r += [ridge((2.6, e * n / 2, neck), (0, e, 0), (0, 0, 1), 6) for e in (-1, 1)]
    return add_all(t, r) if r else t
def turn(p, deg): return p.rotate((0, 0, 0), (0, 0, 1), deg)
def lock_pin(length, d=LOCK_D):
    """Thin core with three ridges that grow towards the head: goes in easily and gets tight just before the head touches. Holes are 0.4 mm larger than d."""
    c = d / 2 - .2; p = disc(0, 0, d / 2 + 1.5, 0, 3).union(disc(0, 0, c, 2.9, length + .1).faces(">Z").chamfer(.5))
    x = c - .3; k = (min(1.0, .55 * x) - .1) / .7      # slope of the flanks, the same all the way, so they are flat
    tri = lambda h, z: [(x, -.1 - k * (c + h - x), z), (c + h, -.1, z), (c + h, .1, z), (x, .1 + k * (c + h - x), z)]
    rib = stack([tri(.4, 2.9), tri(.1, 2 + length)])
    return add_all(p, [turn(rib, a) for a in (0, 120, 240)])
# ---- arms ----
def crank(ring):
    """Shaft at the origin, elbow at (L1, 0). ring: height of the spacer under the elbow bearing."""
    c = hull2((0, 0), 15, (L1, 0), 13, Z0, CRANK_T).union(disc(0, 0, 8, Z0 + CRANK_T - 1, TOP_BRG - 1 - Z0 - CRANK_T + 1)).union(disc(0, 0, 5.5, TOP_BRG - 2, 2)).union(disc(0, 0, STUB_D / 2, TOP_BRG - 1, EB_H + 1).faces(">Z").chamfer(.35))
    c = c.union(disc(L1, 0, 6, Z0 + CRANK_T - 1, 1 + ring))
    y = HORN_W / 2 + GAP
    c = c.cut(box(-HORN_SHORT - GAP, HORN_LONG + GAP, -y, y, Z0 - 1, Z0 + HORN_T + ZGAP))                              # the servo horn drops in, its shape turns the crank
    c = c.cut(disc(0, 0, HORN_HUB / 2 + GAP, Z0 - 1, 7))                                                             # hub and horn screw head
    c = c.cut(disc(L1, 0, 7.0, Z0 - 1, 9.2)).cut(disc(L1, 0, EB_PIN / 2, Z0, 40))
    c = ceiling(c, L1, Z0 + 8.2, 7.0, EB_PIN / 2)
    c = foot(c.cut(disc(0, 0, MAG_D / 2 + .15, STUB_TOP - MAG_H - .1, 5)), Z0)                                      # the sensor magnet
    hold = [ridge((x, e * y, Z0 + 1.45), (0, -e, 0), (0, 0, 1), 1.9, RIB_P, slope=.5) for x in (-8, 8, 15) for e in (-1, 1)]   # the horn sits without play
    return add_all(c, hold + ring_ridges(0, 0, STUB_D / 2, TOP_BRG + 3.3, 5, STUB_RIB, 1))
STUB_TOP = TOP_BRG + EB_H
def ring_ridges(x, y, r, z, length, h, way):
    """Six ridges round a stub (way = 1) or inside a bore (way = -1)."""
    return [ridge((x + r * math.cos(a), y + r * math.sin(a), z), (way * math.cos(a), way * math.sin(a), 0), (0, 0, 1), length, h, 1.3) for a in [k * math.pi / 3 for k in range(6)]]
def ceiling(b, x, z, big, small):
    """Round step that is printed as a ceiling at height z: opened in two thin layers, so every layer above the hole is a straight bridge."""
    d = disc(x, 0, big, z - .5, 1.5)
    return b.cut(d.intersect(box(x - big, x + big, -small, small, z - .5, z + .25))).cut(d.intersect(box(x - small, x + small, -small, small, z - .5, z + .5)))
def hole_in_roof(b, x, y, r, z, half):
    """A hole in the ceiling of a groove or gap that is 2 * half wide in y: opened in two thin layers, so they print as straight bridges from side to side."""
    return b.cut(box(x - r, x + r, y - half, y + half, z - .1, z + .25)).cut(box(x - r, x + r, y - r, y + r, z - .1, z + .5))
def bearing_bores(b, x, z, h, seat=BRG_SEAT, t=BRG_H, mid=6.0):
    b = b.cut(disc(x, 0, seat / 2, z - 1, t + 1)).cut(disc(x, 0, seat / 2, z + h - t, t + 1)).cut(disc(x, 0, mid, z - 1, h + 2)); b = ceiling(b, x, z + t, seat / 2, mid)
    return b, [q for c in (z + t / 2, z + h - t / 2) for q in ring_ridges(x, 0, seat / 2, c, t - 1.6, SEAT_RIB, -1)]
ELBOW = (EB_SEAT, EB_H, 8.0)
TAIL_0, TAIL_1, TAIL_PIN = 25.0, 59.0, 50.0     # dovetails of the steering follower and its lock pin, distance from the wrist
def rear_follower():
    """Elbow at the origin, wrist at (L2, 0). Ends before the wrist and is clamped between head and cap."""
    b = disc(0, 0, 14.5, BEAM_Z, BEAM_H).union(box(0, L2 - 25, -BEAM_W / 2, BEAM_W / 2, BEAM_Z, BEAM_Z + BEAM_H))
    b, seats = bearing_bores(b, 0, BEAM_Z, BEAM_H, *ELBOW)
    x0, x1 = L2 - TAIL_1 - GAP, L2 - TAIL_0 + 1
    low = WP("YZ", origin=(x0, 0, BEAM_Z)).polyline([(y, x) for x, y in rail_dove(HT_N, HT_W, HT_D, GAP)]).close().extrude(x1 - x0)
    top = WP("YZ", origin=(x0, 0, CAP_Z)).polyline([(y, -x) for x, y in rail_dove(HT_N, HT_W, HT_D, GAP)]).close().extrude(x1 - x0)
    b = hole_in_roof(b.cut(low).cut(top).cut(disc(L2 - TAIL_PIN, 0, LOCK_HOLE / 2, BEAM_Z - 1, 40)), L2 - TAIL_PIN, 0, LOCK_HOLE / 2, BEAM_Z + HT_D + GAP, HT_W / 2 + GAP)
    return add_all(foot(b, BEAM_Z), seats)
def front_follower():
    z, h = BEAM_Z + .5, BEAM_H - 1
    b = disc(0, 0, 14.5, z, h).union(disc(L2, 0, 11, z, h)).union(box(0, L2, -BEAM_W / 2, BEAM_W / 2, z, z + h))
    b, e = bearing_bores(b, 0, z, h, *ELBOW); b, w = bearing_bores(b, L2, z, h)
    return add_all(foot(b, z), e + w)

# ---- probe head: tip on the Z axis, nose along +X, wrist at (-NOSE, 0) ----
W = (-NOSE, 0.0); BACK = 180 - math.degrees(PSI)
EAR_Y = CASE_Y + M_CASE - M_EAR - M_EAR_T     # the servo ears rest on this face
def rail_ridges(z, up):
    """Four ridges on the flanks of a head or cap rail, near its ends: the needle must not wobble. They push the rail into its groove."""
    k = math.hypot(HT_W - HT_N, 2 * HT_D); ny, nz = 2 * HT_D / k, (HT_W - HT_N) / k
    return [ridge((-NOSE - x, e * (HT_N + HT_W) / 4, z + up * HT_D / 2), (0, e * ny, -up * nz), (1, 0, 0), 5) for x in (TAIL_1 - 4.5, TAIL_0 + 5.5) for e in (-1, 1)]
def head():
    end = polar(53, BACK, W); zt = HEAD_Z + PLATE_T; gx0, gx1 = RACK_X - FIT - GW, RACK_X + SLD_X + FIT + GW; gy = SLD_Y / 2 + FIT + GW
    h = hull2(W, 11, end, 9, HEAD_Z, PLATE_T).union(box(-NOSE, gx1, -gy, 13, HEAD_Z, zt)).union(box(PIN_X - 8.5, gx0 + 4, 9, EAR_Y, HEAD_Z, zt)).union(disc(*W, 4, zt - 1, 1.4))
    h = h.union(box(gx0, gx1, -gy, gy, HEAD_Z, GUIDE_TOP))                       # closed guide around the slider
    h = h.union(box(PIN_X - 8.5, gx0 + 4, CASE_Y, EAR_Y, HEAD_Z, GUIDE_TOP))             # servo plate
    rib = WP("XZ", origin=(0, -gy + 3, 0)).polyline([(-25, zt - .5), (gx0 + .5, zt - .5), (gx0 + .5, PIN_Z - 2)]).close().extrude(3)
    h = h.union(rib)
    h = h.cut(box(RACK_X - FIT, RACK_X + SLD_X + FIT, -SLD_Y / 2 - FIT, SLD_Y / 2 + FIT, HEAD_Z - 1, GUIDE_TOP + 1))
    h = h.cut(box(RACK_X - FIT - .5, RACK_X, -SLOT_Y - .5, SLOT_Y + .5, HEAD_Z - 1, GUIDE_TOP + 1))    # the tips of the teeth pass here
    h = h.cut(box(PIN_X - 12, RACK_X, -SLOT_Y - .5, SLOT_Y + .5, PIN_Z - 9.4, PIN_Z + 9.4))      # window for the pinion
    h = h.cut(box(PIN_X - 7, PIN_X, 0, CASE_Y + .5, PIN_Z - 7.2, PIN_Z + 7.2)).cut(WP("XZ", origin=(PIN_X, 0, PIN_Z)).circle(7.2).extrude(-CASE_Y - .5).intersect(box(PIN_X, RACK_X, -1, 20, 0, 300)))   # ... and its collar
    yi, zi = SLD_Y / 2 + FIT, PIN_Z + 1.9                                                                 # over the collar the back wall grows out of the side wall at 45 degrees
    h = h.cut(WP("YZ", origin=(gx0 - .1, 0, 0)).polyline([(SLOT_Y, PIN_Z - 1), (yi, PIN_Z - 1), (yi, zi), (SLOT_Y, zi + yi - SLOT_Y)]).close().extrude(RACK_X - FIT - gx0 + .2))
    zc = PIN_Z + M_L / 2 - M_SHAFT
    h = h.cut(box(PIN_X - M_W / 2 - GAP, PIN_X + M_W / 2 + GAP, CASE_Y - GAP, EAR_Y + 1, zc - M_L / 2 - GAP, zc + M_L / 2 + GAP))
    for s in (-1, 1): h = h.cut(WP("XZ", origin=(PIN_X, EAR_Y + 1, zc + s * M_HOLES / 2)).circle(.85).extrude(9))
    h = h.cut(disc(*W, PIN / 2, HEAD_Z - 1, 9)).cut(disc(-NOSE - TAIL_PIN, 0, LOCK_HOLE / 2, HEAD_Z - 1, 12))
    rail = WP("YZ", origin=(-NOSE - TAIL_1, 0, zt)).polyline([(y, x) for x, y in rail_dove(HT_N, HT_W, HT_D)]).close().extrude(TAIL_1 - TAIL_0 - 1)
    return add_all(foot(h, HEAD_Z), [rail.cut(disc(-NOSE - TAIL_PIN, 0, LOCK_HOLE / 2, HEAD_Z - 1, 12))] + rail_ridges(zt, 1))
def cap():
    c = hull2(W, 10, polar(53, BACK, W), 8, CAP_Z, CAP_T).union(disc(*W, 4, CAP_Z - .4, 1)).cut(disc(*W, PIN / 2, CAP_Z - 1, 20))
    rail = WP("YZ", origin=(-NOSE - TAIL_1, 0, CAP_Z)).polyline([(y, -x) for x, y in rail_dove(HT_N, HT_W, HT_D)]).close().extrude(TAIL_1 - TAIL_0 - 1)
    return add_all(c.union(rail).cut(disc(-NOSE - TAIL_PIN, 0, LOCK_HOLE / 2, CAP_Z - 5, 12)), rail_ridges(CAP_Z, -1))
LIFT_PLANE = lambda x, y, z: cq.Plane(origin=(x, y, z), xDir=(0, 0, 1), normal=(0, -1, 0))   # rack frame -> head frame
# touch sensor on the slider: the receptacle floats up PR_TRAVEL in the foot, held down by a small spring between a collar on
# it and a ledge. The slot sensor sits right over the needle; the receptacle's top end, with a flag tube on it, rises into
# its beam when the needle lands. The sensor is pushed in from above, slot down, and can sit up to 3 mm higher: set it so it switches 0.3 to 0.8 mm up
# (the status page shows the touch), then a drop of glue. Everything stays in front of the guide (x > HOOD_X0).
HOOD_X0 = RACK_X + SLD_X + FIT + GW + .8          # 0.8 mm in front of the guide
COL_Z0 = HB + 7; COL_Z1 = COL_Z0 + 1.5; LEDGE = (HB + 12.5, HB + 14.0); OPT_Z0 = LEDGE[1]; POCKET_Z1 = OPT_Z0 + OPT_H + 3     # the hood ends there and is open at the top: flag and sensor go in from above
OPT_G = 0.25                                      # room round the slot sensor, filled by six ridges
HOOD_X1 = OPT_W / 2 + OPT_G + 1.35; HOOD_Y = OPT_L / 2 + OPT_G + 1.35; HOOD_Z1 = POCKET_Z1
FLAG = (HB + 14.3, HB + 17.0)                     # flag tube on the receptacle's top end (HB + 15.5): 1.5 mm above it, wire out of its side
def probe_collar():
    """Glued on the receptacle, underside 18 mm above its lower end. Rest position. The spring sits on it."""
    return disc(0, 0, 2.5, COL_Z0, COL_Z1 - COL_Z0).cut(disc(0, 0, PR_HOLE / 2, COL_Z0 - 1, 5))
def probe_flag():
    """Glued on the receptacle's top end. The wire comes out of the slot."""
    return disc(0, 0, 1.8, FLAG[0], FLAG[1] - FLAG[0]).cut(disc(0, 0, PR_HOLE / 2, FLAG[0] - 1, 9)).cut(box(0, 3, -.6, .6, FLAG[1] - 1.5, FLAG[1] + 1))
def slider():
    """Raised position. Eight thin rails run in the guide with 0.15 mm of room: if it sticks, scrape the rails. Teeth sit in a slot at the back."""
    top = HB + 62; y = SLD_Y / 2; x0, x1 = RACK_X, RACK_X + SLD_X; foot = WP("XY", origin=(0, 0, HB - 1)).polyline([(x1 - 1, -y), (x1, -y), (3, -3), (3, 3), (x1, y), (x1 - 1, y)]).close().extrude(8)
    s = box(x0, x1, -y, y, HB - 1, top).union(foot)
    lo, hi = PIN_Z - 10, PIN_Z + LIFT + 10
    s = s.cut(box(x0 - 1, x0 + 2.25, -SLOT_Y, SLOT_Y, lo, hi))
    teeth = WP(LIFT_PLANE(x0 + RACK_P, SLOT_Y + .2, PIN_Z)).polyline(rack_points(lo - PIN_Z, hi - PIN_Z, -3)).close().extrude(2 * SLOT_Y + .4)
    s = s.union(teeth)
    zr, lr = (HB + 7.5 + top) / 2, top - HB - 7.5; rail = lambda x, yy, nx, ny: ridge((x, yy, zr), (nx, ny, 0), (0, 0, 1), lr, RUN, 2.0, 1.0)
    rails = [rail(x, e * 5.2, n, 0) for e in (-1, 1) for x, n in ((x0, -1), (x1, 1))] + [rail(x, e * y, 0, e) for e in (-1, 1) for x in (x0 + 2.2, x1 - 2.2)]
    ox, oy = OPT_W / 2 + OPT_G, OPT_L / 2 + OPT_G
    s = s.union(box(HOOD_X0, HOOD_X1, -HOOD_Y, HOOD_Y, HB - 1, COL_Z0))                   # base in front of the guide: the collar rests on it
    s = s.union(box(x1 - 1, HOOD_X0 + .01, -3, 3, HB - 1, COL_Z0))
    for e in (-1, 1): s = s.union(box(HOOD_X0, HOOD_X1, *sorted((e * (oy + .05), e * HOOD_Y)), HB - 1, HOOD_Z1))   # side walls up to the hood
    s = s.union(box(HOOD_X0, HOOD_X1, -HOOD_Y, HOOD_Y, LEDGE[0], HOOD_Z1))               # ledge and hood
    s = hole_in_roof(s.cut(disc(0, 0, 1.1, LEDGE[0] - 1, 3)), 0, 0, 1.1, LEDGE[0], oy + .05)                                           # the receptacle passes the ledge, the spring does not
    s = s.cut(box(-ox, ox, -oy, oy, OPT_Z0, HOOD_Z1 + 1))                                 # pocket, leads out the top
    s = s.cut(box(0, HOOD_X1 + 1, -2, 2, OPT_Z0, OPT_Z0 + 6))                             # window for the probe wire, along the slot
    grip = [ridge((x, e * oy, OPT_Z0 + 6), (0, -e, 0), (0, 0, 1), 8) for e in (-1, 1) for x in (0,)] + [ridge((n * ox, e * 4.7, OPT_Z0 + 6), (-n, 0, 0), (0, 0, 1), 8) for e in (-1, 1) for n in (-1, 1)]   # hold the sensor, it slides with a push
    return add_all(s.cut(disc(0, 0, PR_HOLE / 2, HB - 5, 30)), rails + grip)
def gear(n, z0, z1):
    """The last 0.4 mm towards z1 lie on the print bed: a little smaller there."""
    return WP("XY", origin=(0, 0, z0)).polyline(gear_points(n)).close().extrude(z1 - z0 - .4).union(WP("XY", origin=(0, 0, z1 - .4)).polyline(gear_points(n, PLAY + .4, ADD - .25)).close().extrude(.4))
@lru_cache
def lift_gear():
    g = gear(LIFT_N, -3, 3).union(WP("XY", origin=(0, 0, -8.3)).circle(6.7).extrude(6))
    arm, y = -CASE_Y + M_ARM_1 + ZGAP, M_ARM_W / 2 + GAP     # bottom of the horn pocket, open towards the servo
    g = g.cut(disc(0, 0, M_HUB / 2 + GAP, -9, arm + 9)).cut(box(-M_ARM_L / 2 - GAP, M_ARM_L / 2 + GAP, -y, y, -9, arm)).cut(disc(0, 0, 1.2, -9, 20)).cut(disc(0, 0, 2.2, 1.5, 5))   # hub, trimmed horn, screw
    g = add_all(g, [ridge((x, e * y, arm - 1.2), (0, -e, 0), (0, 0, 1), 2.2, RIB_P, 1.2, slope=.5) for x in (-4.1, 4.1) for e in (-1, 1)])
    return g
def lift_pinion(down=0.0):
    g = lift_gear().rotate((0, 0, 0), (0, 0, 1), -math.degrees(down / LIFT_R))
    return cq.Workplane(obj=g.val().moved(LIFT_PLANE(PIN_X, 0, PIN_Z).location))

# ---- base ----
DIAG = 225.0
def to_diag(p): return p.rotate((0, 0, 0), (0, 0, 1), DIAG)
def uv(u, v): return polar(math.hypot(u, v), DIAG + math.degrees(math.atan2(v, u)))
POD_Y = (SHY - 23, SHY + 45); POD_DT = (SHY - 11, SHY + 33); SEAM = (22.0, 85.0, 134.0)
PL_Z = CL_SERVO_TOP - (M_CASE - M_EAR - M_EAR_T)       # underside of the clamp servo plate = servo ears
PL_V0, PL_V1, PL_PIN = 14.0, 44.0, 39.0
def plate_outline(gap=0.0):
    e, t, zm = PLATE_U + .41 * gap, PLATE_U + PLATE_V + 1.41 * gap, PL_Z + PLATE_H / 2
    return [(-e, PL_Z - gap), (e, PL_Z - gap), (t, zm), (e, PL_Z + PLATE_H + gap), (-e, PL_Z + PLATE_H + gap), (-t, zm)]
KEY, TOP_G = (KEY_N, KEY_W2, KEY_D), 0.5                 # the pockets are this much higher than the tabs
def seam_tab(c, along_x, gap=0.0):
    """Puzzle tab on the edge of a quarter at distance c from the centre (gap = 0), or its pocket in the next quarter.
    The tab is an upright dovetail below the deck. Its top slopes 45 degrees, so it prints without supports, and stops the pocket."""
    if gap: t = tab(KEY, KEY_Z0 - 1, DECK_U + TOP_G, gap, .5, DECK_U + TOP_G).translate((0, -c, 0)).mirror("YZ")
    else: t = tab(KEY, KEY_Z0, DECK_U, 0, .5, DECK_U, *(((48.5, 58.0), 53.0, 53.0) if c != SEAM[1] else ())).translate((0, -c, 0))   # ridges on the outer two of three
    return t if along_x else t.mirror(cq.Vector(1, -1, 0).toTuple(), (0, 0, 0))
SWAP = lambda p: p.mirror((1, -1, 0), (0, 0, 0))         # a side along y <-> a side along x
DECK_U = DECK_Z - DECK_T                                # underside of the deck = top of the walls
def wall_tab(s, depth, gap=0.0):
    """Vertical dovetail from a wall into the deck block. gap = 0: the tab, drawn where the wedge holds it."""
    if gap: return tab(KEY, KEY_Z0 - 1, DECK_U + TOP_G, gap, 1, DECK_U + TOP_G).translate((-HALF + depth, -s, 0))
    return tab(KEY, KEY_Z0, DECK_U, 0, 1, DECK_U, (48.5, 58.0) if depth > WALL else ()).translate((-HALF + depth - W_OUT, -s, 0))
def wall_blocks(tabs, wedge, joined):
    """Blocks under the deck that take the tabs of one wall and hold its wedge."""
    b = lambda s0, s1, d: box(-HALF + d + WALL_B, -HALF + d + 12, -s1, -s0, KEY_Z0, DECK_Z - 1)
    w, d = wedge
    if joined: r = b(min(s for s, e in tabs if e == d) - 10.5, max(s for s, e in tabs if e == d) + 10.5, d)
    else: r = b(w - 11, w + 11, d)
    for s, e in tabs:
        if not (joined and e == d): r = r.union(b(s - 10.5, s + 10.5, e))
    return r
def wall_body(s0, s1, tabs, wedge, pads):
    """One wall standing at x = -HALF, from s0 to s1 along -y."""
    H = HALF; w = box(-H, -H + WALL, -s1, -s0, 0, DECK_U)
    for a, b, d in pads: w = w.union(box(-H, -H + d, -b, -a, 8, DECK_U))
    for t in tabs: w = w.union(wall_tab(*t))
    s, d = wedge; f = -H + d + WALL_B; t = lambda z: f - WG_T - (WW_TOP - z) * WG_S - .02     # sloped recess for the wedge
    return w.cut(WP("XZ", origin=(0, -s + WG_W / 2 + GAP, 0)).polyline([(-H + d + 2, -1), (-H + d + 2, DECK_U + 1), (t(DECK_U + 1), DECK_U + 1), (t(12), 12), (t(12), -1)]).close().extrude(WG_W + 2 * GAP))
def joint_pad(s0, s1, thick=WJ_PAD):
    """Thicker wall around a wall joint, below the deck blocks. 45 degrees on top: prints upside down without supports."""
    x = -HALF + WALL - .5
    return WP("XZ", origin=(0, -s0, 0)).polyline([(x, 0), (-HALF + thick, 0), (-HALF + thick, WJ_Z - thick + WALL), (-HALF + WALL, WJ_Z), (x, WJ_Z)]).close().extrude(s1 - s0)
def joint_tab(s, way, gap=0.0):
    """Vertical dovetail at the end of a wall, pointing along the wall (way = 1: away from the middle). With gap: its pocket."""
    top = WJ_Z - WJ_PAD + WALL; size = (WJ_N, WJ_W, WJ_D)
    t = tab(size, -1, WJ_Z + 1, gap) if gap else tab(size, 0, top, 0, .8, top, (9.0,), 9.0)
    return turn(t, -90 * way).translate((-HALF + WJ_T, -s, 0))
def joint_pocket(s):
    """Pocket for the tab of the next wall. The jaw on the inner side starts at 45 degrees from the end of the pocket, or it would begin in the air."""
    d = WJ_D + WJ_GAP; z = WJ_Z - (WJ_T + WJ_W / 2 + WJ_GAP + .8 - WALL)
    slope = WP("XZ", origin=(0, 8, 0)).polyline([(d, z), (-1, z - d - 1), (-1, 60), (d, 60)]).close().extrude(8)
    return joint_tab(s, 1, WJ_GAP).union(turn(slope, -90).translate((-HALF + WJ_T, -s, 0)))
def wall_wedge(s, depth):
    """The bracket wedge again, upside down: pushed in from below between deck block and wall."""
    return wedge().translate((HALF, -SHY - 11, 0)).rotate((0, 0, 0), (1, 0, 0), 180).translate((-HALF + depth + WALL_B, -s, WW_TOP + WG_Z0))
def pod_grooves(): return [tab((DT_N, DT_W, DT_D), DT_Z, DT_Z + 100, GAP).translate((-HALF, -c, 0)) for c in POD_DT]
def end_grooves(clamp):
    c, d, z = (-ESP_X, ED_S, ESP_Z) if clamp else (NP_X, NP_S, NP_G)
    return [turn(tab((ED_N, ED_W, ED_D), z, z + 100, GAP), 90).translate((e * d - c, -HALF, 0)) for e in (-1, 1)]
def cut_all(p, tools): return cq.Workplane(obj=p.val().cut(*[v for h in tools for v in h.solids().vals()]))
def side_wall(clamp):
    """Wall of a motor bracket. clamp: the one at the front left, else its mirror image at the back left."""
    w = wall_body(SEAM_G, HALF, WX_TABS, WX_WEDGE, WX_PADS).union(joint_pad(SEAM_G, 9))
    w = w.union(joint_pad(133.5, HALF - WALL - GAP, HALF - WJ_C)).cut(SWAP(joint_tab(WJ_C, 1, WJ_GAP)))      # corner
    w = w.cut(joint_pocket(0)) if clamp else w.union(joint_tab(0, -1))                              # middle of the side
    lead = WP("YZ", origin=(-HALF - 5, -19, 34)).polyline([(-7, 0), (0, 7), (7, 0), (0, -7)]).close().extrude(30)     # servo lead
    w = foot(cut_all(w, pod_grooves() + [lead]), DECK_U)
    return w if clamp else w.mirror("XZ")
def end_wall(clamp):
    """clamp: short wall with the ESP32 grooves (front left). Else the long wall with the name plate grooves (back left, reaches over the middle)."""
    c = HALF - WALL - GAP
    if clamp: w = wall_body(W_SPLIT + SEAM_G, c, WE_TABS, WE_WEDGE, WE_PADS).union(joint_pad(W_SPLIT + SEAM_G, W_SPLIT + 9)).union(joint_tab(W_SPLIT, -1))
    else: w = wall_body(-W_SPLIT + SEAM_G, c, WN_TABS, WN_WEDGE, WN_PADS).union(joint_pad(-W_SPLIT + SEAM_G, -W_SPLIT + 9)).cut(joint_pocket(-W_SPLIT))
    w = SWAP(w.union(joint_pad(WJ_C - 9, WJ_C - WJ_GAP)).union(joint_tab(WJ_C, 1)))
    tools = end_grooves(clamp)
    if not clamp: tools.append(WP("XZ", origin=(44, -HALF + 10, 45)).polyline([(-10, 0), (0, 10), (10, 0), (0, -10)]).close().extrude(20))   # cable exit
    w = foot(cut_all(w, tools), DECK_U)
    return w if clamp else w.mirror("XZ")
def quarter(clamp):
    """Quarter of the deck, front left (x < 0, y < 0) with the clamp slot, or the back left one (y > 0) without it. The walls slide in from below."""
    H = HALF; g = SEAM_G; inside = box(-H + WALL + WALL_B, -g, -H + WALL + WALL_B, -g, 0, DECK_Z)
    q = box(-H, -g, -H, -g, DECK_U, DECK_Z)
    q = q.union(box(-FLANGE, -g, -H, -g, DECK_U - FLANGE_H, DECK_Z).intersect(inside)).union(box(-H, -g, -FLANGE, -g, DECK_U - FLANGE_H, DECK_Z).intersect(inside))
    d, w = (13, 10.5) if clamp else (FLANGE, 9)             # deep blocks around the pockets, thin ones behind the tabs
    for c in SEAM:
        q = q.union(box(-d, -g, -c - w, -c + w, KEY_Z0, DECK_Z - 1).intersect(inside)).union(box(-c - w, -c + w, -d, -g, KEY_Z0, DECK_Z - 1).intersect(inside))
        if not clamp: q = q.union(seam_tab(c, True)).union(seam_tab(c, False))
    end = (WE_TABS, WE_WEDGE, True) if clamp else (WN_TABS, WN_WEDGE, False)
    q = q.union(wall_blocks(WX_TABS, WX_WEDGE, True)).union(SWAP(wall_blocks(*end)))
    tools = [seam_tab(c, e, GAP) for c in SEAM for e in (True, False)] if clamp else []
    tools += pod_grooves() + end_grooves(clamp) + [wall_tab(*t, GAP) for t in WX_TABS] + [SWAP(wall_tab(*t, GAP)) for t in end[0]]
    if clamp:
        for M in (XM, YM):                                  # one pad drive for the side of the board, one for the bottom
            rail = box(U0 - 22, U1 + RACK_B + 1, -12, -CL_RACK_BACK - FIT, RACK_TOP - RACK_T, DECK_Z - 1)
            for e in (-1, 1): rail = rail.union(box(*sorted((CL_U + e * (PLATE_U + .1), CL_U + e * (PLATE_U + 8))), PL_V0 - 3, PL_V1 + 2, PL_Z - 3, DECK_Z - 1))
            q = q.union(M(rail))
            tools.append(M(box(U0 - KEY_L / 2 - 1, U1 + KEY_L / 2 + 1, -KEY_W / 2, KEY_W / 2, 50, DECK_Z + 1)))
            tools.append(M(WP("XZ", origin=(CL_U, PL_V0, 0)).polyline(plate_outline(GAP)).close().extrude(-60)))
            tools.append(M(WP("YZ", origin=(CL_U - 40, PL_PIN, PL_Z + PLATE_H / 2)).circle(THIN_HOLE / 2).extrude(20)))
    q = foot(cut_all(q, tools), DECK_Z)
    return q if clamp else q.mirror("XZ")
CL_RACK_BACK = 7.0
KEY_PIN = 12.0                                            # lock pin of the jaw, outside the board
def key_outline(gap=0.0):
    """Head of the slide key above the deck (y, z): shelf, neck, 45 degree flare."""
    n, w, z, k = 3.0 + gap, KEY_W / 2 - FIT + gap, DECK_Z + ZGAP, .41 * gap
    return [(-n, z - 1), (n, z - 1), (n, z + 1.2 - k), (w, z + 4 - k), (w, z + 5 + gap), (-w, z + 5 + gap), (-w, z + 4 - k), (-n, z + 1.2 - k)]
def XM(p): return p.rotate((0, 0, 0), (0, 0, 1), 180).translate((0, -D_K, 0))   # pad frame -> pad at the left side of the board (front left quarter)
def YM(p): return SWAP(XM(p))                                                   # -> pad at the front side of the board, its mirror image
def pad(small):
    """Flat pad, face at u = 0, board towards -u: ledge under the board, fence, lip over its edge. Slides onto the key, one lock pin.
    The lip slopes 45 degrees below: it prints without sagging and pushes the edge of the board down.
    The corner towards the other pad is cut off at 45 degrees, so the two pads of a quarter pass each other on a 60 x 60 mm board."""
    z0 = DECK_Z + ZGAP; off = OFF_S if small else OFF_L; zl = BOARD_Z + .2
    p = box(-6, 6, PAD_V0, PAD_V1, z0, SEAT_Z).union(box(0, 6, PAD_V0, PAD_V1, z0, zl + LIP_T)).union(WP("XZ", origin=(0, PAD_V1, 0)).polyline([(1, zl), (0, zl), (-LIP, zl + LIP), (-LIP, zl + LIP_T), (1, zl + LIP_T)]).close().extrude(PAD_V1 - PAD_V0))
    p = p.union(box(0, off + KEY_L / 2, PAD_V0, 9, z0, SEAT_Z - .4))
    p = p.cut(WP("XY", origin=(0, 0, z0 - 1)).polyline([(-30, -22.5), (4.5, 12), (-30, 12)]).close().extrude(20))
    p = p.cut(WP("YZ", origin=(off - KEY_L / 2 - GAP, 0, 0)).polyline(key_outline(GAP)).close().extrude(80))
    if not small: zr = z0 + 5 + GAP; v = KEY_W / 2 - FIT + GAP; p = p.cut(WP("YZ", origin=(-7, 0, 0)).polyline([(-v, zr - 1), (-v, zr), (0, zr + v), (0, zr - 1)]).close().extrude(7))   # the ledge ends in a 45 degree slope beside the slot, it would hang in the air there
    return foot(hole_in_roof(p.cut(disc(off + KEY_PIN, 0, LOCK_HOLE / 2, z0, 20)), off + KEY_PIN, 0, LOCK_HOLE / 2, z0 + 5 + GAP, KEY_W / 2 - FIT + GAP), z0)
def clamp_rack():
    """Pad frame, origin at the slide key, which runs in the deck slot and carries the pad. Teeth reach forward to the pinion."""
    r = WP("XY", origin=(0, CL_V, RACK_TOP - RACK_T)).polyline(rack_points(-RACK_A, RACK_B, -CL_V - CL_RACK_BACK)).close().extrude(RACK_T)
    r = r.union(box(-KEY_L / 2, KEY_L / 2, -KEY_W / 2 + FIT, KEY_W / 2 - FIT, RACK_TOP - 1, DECK_Z + ZGAP))
    r = r.union(WP("YZ", origin=(-KEY_L / 2, 0, 0)).polyline(key_outline()).close().extrude(KEY_L))
    run = [ridge((a * (KEY_L / 2 - 4.5), e * (KEY_W / 2 - FIT), DECK_U + 3), (0, e, 0), (1, 0, 0), 7, RUN, 4.5, 2.5) for a in (-1, 1) for e in (-1, 1)]   # rails in the slot
    top = [ridge((a * 11, e * (3 + KEY_W / 2 - FIT) / 2, DECK_Z + ZGAP + 2.6), (0, e * 2.8, -(KEY_W / 2 - FIT - 3)), (1, 0, 0), 8) for a in (-1, 1) for e in (-1, 1)]      # on the flare: the pad does not rattle
    return add_all(r.cut(disc(KEY_PIN, 0, LOCK_HOLE / 2, DECK_Z - 4, 20)), run + top)
@lru_cache
def clamp_gear():
    zb = RACK_TOP - RACK_T + 1; g = gear(CL_N, zb, zb + 6); arm, y = CL_SERVO_TOP + M_ARM_1 + ZGAP, M_ARM_W / 2 + GAP
    g = g.cut(disc(0, 0, M_HUB / 2 + GAP, zb - 1, arm - zb + 1)).cut(box(-M_CL_ARM / 2 - GAP, M_CL_ARM / 2 + GAP, -y, y, zb - 1, arm)).cut(disc(0, 0, 1.2, zb - 1, 10))
    g = add_all(g, [ridge((x, e * y, arm - 1.2), (0, -e, 0), (0, 0, 1), 2.2, RIB_P, slope=.5) for x in (-7, 7) for e in (-1, 1)])
    return g
def clamp_pinion(shift): return clamp_gear().rotate((0, 0, 0), (0, 0, 1), math.degrees(shift / CL_R)).translate((CL_U, CL_V + CL_R, 0))
def clamp_plate():
    """Carries the clamp servo, slides under the deck towards the rack until it stops, one lock pin."""
    v, cx = CL_V + CL_R, CL_U + M_L / 2 - M_SHAFT
    p = WP("XZ", origin=(CL_U, PL_V0 + GAP, 0)).polyline(plate_outline()).close().extrude(-(PL_V1 - PL_V0 - GAP))
    p = p.cut(box(cx - M_L / 2 - GAP, cx + M_L / 2 + GAP, v - M_W / 2 - GAP, v + M_W / 2 + GAP, PL_Z - 1, PL_Z + PLATE_H + 1))
    for e in (-1, 1): p = p.cut(disc(cx + e * M_HOLES / 2, v, .85, PL_Z - 1, 8))
    p = p.cut(WP('XY', origin=(CL_U, 0, PL_Z - 1)).polyline([(30, PL_V1 - 13), (30, PL_V1 + 1), (12, PL_V1 + 1)]).close().extrude(PLATE_H + 2))   # passes the base wall
    p = foot(p.cut(WP("YZ", origin=(CL_U - 40, PL_PIN, PL_Z + PLATE_H / 2)).circle(THIN_HOLE / 2).extrude(30)), PL_Z)
    return add_all(p, [ridge((CL_U + e * (PLATE_U + PLATE_V / 2), y, PL_Z + PLATE_H / 2 + k * PLATE_H / 4), (e, 0, k), (0, 1, 0), 5) for e in (-1, 1) for k in (-1, 1) for y in (PL_V0 + 5, PL_V0 + 15)])

# ---- corner drives: built at +Y, the other one is its mirror image ----
COL_X = -SHX - 33.0; TEN = 20.0     # tenon length of the bridge
_YC = SHY - S_SHAFT + S_L / 2; _YE = (S_L / 2 + S_EARL / 2) / 2; STAPLE_Y = (_YC - _YE, _YC + _YE); ST_Z = SHELF_Z - SHELF_T - ST_PIN / 2 - .2   # middle of the ears, height of the staple pins
def staple_pin():
    """The flat on the head faces the bracket."""
    return lock_pin(30, ST_PIN).cut(box(ST_PIN / 2, 9, -9, 9, -1, 3))
def staple():
    """Holds one MG995 ear: legs go down through the bracket, a pin under the shelf locks them. Body towards +Y."""
    z0, z1 = SHELF_Z + S_EAR_T + .3, SHELF_Z + S_EAR_T + .3 + ST_TOP; x = ST_IN + ST_LEG; w = S_EARL / 4 - S_L / 4
    b = box(-x, x, -ST_Y / 2, w - .2, z0, z1)
    for e in (-1, 1): b = b.union(box(*sorted((e * ST_IN, e * x)), -ST_Y / 2, ST_Y / 2, ST_Z - 4.5, z1))
    b = b.cut(WP("YZ", origin=(-30, 0, ST_Z)).circle(ST_PIN / 2 + .2).extrude(60))
    return add_all(b, [ridge((e * x, 0, SHELF_Z - 3), (e, 0, 0), (0, 0, 1), 4.5) for e in (-1, 1)] + [ridge((e * 5, 0, z0), (0, 0, -1), (0, 1, 0), 5, RIB_P) for e in (-1, 1)])   # legs tight in their slots, ear pressed down
# ESP32 holder, local frame: x along the wall, y = distance in front of the wall, z up
def to_wall(p): return p.mirror("XZ").translate((ESP_X, -HALF, 0))
ESP_TOP = ESP_B + ESP_W; ESP_E = ESP_L / 2 + GAP; ESP_PIN = (7.4, ESP_TOP - 3.6)
def esp_tray():
    """The board slides in from above, component side to the wall, pins outwards. Both ends are open for the USB plug."""
    a, o, i, top = .3, ESP_E + 4, ESP_E - 2.8, ESP_TOP + .1; f0, f1 = ESP_D - GAP, ESP_D + ESP_T + GAP; mid = ESP_B + ESP_W / 2; zb = ESP_Z + ZGAP
    p = box(-o, o, a, 4.1, zb, top).union(box(-o, o, a, 20, zb, ESP_B - 1))
    for e in (-1, 1):
        b = lambda x0, x1, *r: box(*sorted((e * x0, e * x1)), *r)
        p = p.union(b(ESP_E, o, a, 20, zb, top)).union(b(i, o, f1, 20, zb, top))   # end wall, front lip
        p = p.union(b(i, o, f0 - 3, 20, zb, ESP_B)).union(b(i, o, f0 - 3, f0, ESP_B - 1, ESP_B + 4))   # step under the board, lower back lip
        p = p.cut(b(ESP_E, o + 1, 7.5, 17.5, mid - 7.5, mid + 7.5)).cut(b(ESP_E, o + 1, 10.7, f1, mid - 7.5, top + 1))   # plug window, way in for the USB socket
        p = p.cut(WP("YZ", origin=(e * (ESP_E + 3), 0, 0)).polyline([(7.5, mid + 7.4), (10.8, mid + 10.7), (f1 - .1, mid + 7.4 + 17.6 - f1), (17.5, mid + 7.4)]).close().extrude(5, both=True))   # its top slopes, so it prints
        t = tab((ED_N, ED_W, ED_D), zb, top, 0, .5, None, (32, 48)).cut(WP("XZ", origin=(0, 20, 0)).polyline([(1.5, zb), (9, zb + 7.5), (9, zb - 1), (1.5, zb - 1)]).close().extrude(40))   # starts at 45 degrees on the print bed
        p = p.union(turn(t, -90).translate((e * ED_S, 0, 0)))
    back = [ridge((e * 26, a, z), (0, -1, 0), (0, 0, 1), 6) for e in (-1, 1) for z in (30, 48)]      # keep it off the wall: no rattling
    return add_all(p.cut(WP("YZ", origin=(ESP_E - 1, *ESP_PIN)).circle(THIN_HOLE / 2).extrude(6)), back)
def esp_clip():
    """Closes the tray: feet behind the upper corners of the board, held by one lock pin."""
    z = ESP_TOP + .3; i = ESP_E - 2.8; c = box(-ESP_E - 4, ESP_E + 4, 4.4, 20, z, z + 3)
    for e in (-1, 1): c = c.union(box(*sorted((e * i, e * (ESP_E - GAP))), ESP_D - 3.3, ESP_D - .2, ESP_TOP - 4, z + 1))
    c = c.union(box(14, ESP_E - GAP, 4.4, 10.4, ESP_TOP - 7.5, z + 1))
    return c.cut(WP("YZ", origin=(12, *ESP_PIN)).circle(THIN_HOLE / 2).extrude(20))
def name_text(words, cap, align, x, z):
    """Raised text on the plate, seen from the front. cap: height of the capitals, x and z: left or right end and baseline."""
    font = dict(fontPath=FONT, kind="bold", combine=False, halign="left", valign="bottom")
    up = lambda s, size: WP("XZ", origin=(0, -HALF - NP_T, 0)).text(s, size, NP_UP + .3, **font).val()
    h = up("E", 100).BoundingBox(); size = 100 * cap / h.zlen
    base = up("E", size).BoundingBox().zmin; t = up(words, size); b = t.BoundingBox()
    return t.translate(cq.Vector(x - (b.xmin if align == "left" else b.xmax), 0, z - base)), b.xlen
def name_plate(split=False):
    """In place on the front wall. split: plate and letters apart, to show them in two colours. Slides down into two grooves and rests on their ends."""
    y = -HALF - .3; p = box(NP_X - NP_W / 2, NP_X + NP_W / 2, y - NP_T, y, NP_Z0, NP_Z1).edges("|Y").fillet(3)
    p = add_all(p, [ridge((NP_X + e * 58, y, z), (0, 1, 0), (0, 0, 1), 6) for e in (-1, 1) for z in (14, 60)])      # keep it off the wall: no rattling
    for e in (-1, 1): p = p.union(turn(tab((ED_N, ED_W, ED_D), NP_G + ZGAP, NP_Z1, 0, .5, NP_Z1 + 1, (28, 62)), 90).translate((NP_X + e * NP_S, -HALF, 0)))
    pitch = NP_TITLE; block = NP_TITLE + NP_TITLE + (len(NAMES) - 1) * pitch + NP_SMALL; m = (NP_Z1 - NP_Z0 - block) / 2   # text block in the middle, top to bottom
    mx = (NP_Z1 - NP_Z0 - (2 * NP_TITLE + 3 * pitch + NP_SMALL)) / 2   # side margin as for four lines of names
    x0, x1 = NP_X - NP_W / 2 + mx, NP_X + NP_W / 2 - mx; z = NP_Z1 - m - NP_TITLE
    w = [name_text(s, NP_TITLE, "left", 0, z) for s in TITLE]; gap = (x1 - x0 - sum(v for _, v in w)) / 2; x = x0; solids = []
    assert gap > 4, f"title too wide: gap {gap:.1f}"
    for t, v in w: solids += t.translate(cq.Vector(x, 0, 0)).Solids(); x += v + gap      # justified: equal gaps, both ends on the margin
    for i, s in enumerate(NAMES): solids += name_text(s, NP_SMALL, "right", x1, z - NP_TITLE - NP_SMALL - i * pitch)[0].Solids()
    if split: return p, cq.Workplane(obj=cq.Compound.makeCompound([s.cut(p.val()) for s in solids]))
    return cq.Workplane(obj=p.val().fuse(*solids))
def wedge_outline(z0, z1, back, gap=0.0):
    t = lambda z: WG_T + (z - WG_Z0) * WG_S + gap
    return [(-HALF + back, z0), (-HALF + back, z1), (-HALF - t(z1), z1), (-HALF - t(z0), z0)]
def wedge():
    """Tapped in between base wall and drive bracket. Takes the play out of the dovetails, its lip is for pulling it out."""
    w = WP("XZ", origin=(0, SHY + 11 + WG_W / 2, 0)).polyline(wedge_outline(WG_Z0, WG_Z1, 0)).close().extrude(WG_W)
    return w.union(box(-HALF - 1, -HALF + 5, SHY + 11 - WG_W / 2, SHY + 11 + WG_W / 2, WG_Z1 - 3, WG_Z1))
def pod():
    x1 = -HALF - WALL_B; x0 = COL_X - 14; y0, y1 = POD_Y; zt = SHELF_Z; zb = 14.0
    p = box(x1 - 7, x1, y0, y1, zb, zt).union(box(x0, x1, y0, y1, zt - SHELF_T, zt)).union(box(x0, COL_X + 2, SHY - 18, SHY + 18, zt - TEN - 3, zt))
    for y in (y0, y1 - 5): p = p.union(WP("XZ", origin=(0, y + 5, 0)).polyline([(x1, zb), (x1, zt), (x0, zt), (x0, zt - SHELF_T)]).close().extrude(5))
    for y in (y0, y1 - LEG): p = p.union(box(x0, x0 + LEG, y, y + LEG, LEG_Z, zt))        # legs: the motor stands on the table
    for y in POD_DT: p = p.union(tab((DT_N, DT_W, DT_D), DT_Z + .7, zt, 0, 1, None, (26, 62)).translate((-HALF - POD_OUT, y, 0)))
    p = p.cut(WP("XZ", origin=(0, SHY + 11 + WG_W / 2 + GAP, 0)).polyline(wedge_outline(34, zt + 1, 5, .02)).close().extrude(WG_W + 2 * GAP))   # room for the wedge
    by0 = SHY - S_SHAFT; p = p.cut(box(-SHX - S_W / 2 - GAP, -SHX + S_W / 2 + GAP, by0 - GAP, by0 + S_L + GAP, zt - 10, zt + 1))
    for y in STAPLE_Y:
        for e in (-1, 1): p = p.cut(box(*sorted((-SHX + e * (ST_IN - GAP), -SHX + e * (ST_IN + ST_LEG + GAP))), y - ST_Y / 2 - GAP, y + ST_Y / 2 + GAP, zt - 10, zt + 1))
    p = p.cut(box(COL_X - 10 - GAP, COL_X - 2 + GAP, SHY - 14 - GAP, SHY + 14 + GAP, zt - 40, zt + 1))
    p = foot(p.cut(WP("YZ", origin=(x0 - 1, SHY, zt - TEN / 2)).circle(LOCK_HOLE / 2).extrude(20)), zt)
    hold = [ridge((-SHX + e * (S_W / 2 + GAP), by0 + v, zt - 3.2), (-e, 0, 0), (0, 0, 1), 4) for e in (-1, 1) for v in (6, S_L - 6)]      # the big servo sits without play
    hold += [ridge((-SHX, by0 + (-GAP if e > 0 else S_L + GAP), zt - 3.2), (0, e, 0), (0, 0, 1), 4) for e in (-1, 1)]
    return add_all(p, hold + [ridge((COL_X - 6, SHY - e * (14 + GAP), zt - v), (0, e, 0), (0, 0, 1), 5) for e in (-1, 1) for v in (5, 15)])        # ... and the bridge
# angle sensor over the crank stub: the AS5600 module drops in from above, chip side DOWN, into an open pocket.
# The pocket walls centre it over the shaft; it rests on four small rings round its corner holes, four pegs go through
# the holes, a drop of hot glue on each peg keeps it. The wires leave upwards and out through a notch in the outer wall.
SEN_PB = STUB_TOP + SEN_AIR + SEN_CHIP; SEN_PT = SEN_PB + SEN_T; SEN_TOP = SEN_PT + 0.6
SEN_HW = SEN_W / 2 + GAP; SEN_HP = SEN_HOLE_PITCH / 2
def bridge():
    """Carries the upper shoulder bearing and the angle sensor. Its tenon drops into the bracket, one lock pin."""
    z1 = TOP_BRG + 9; za = TOP_BRG
    b = box(COL_X - 12, COL_X, SHY - 14, SHY + 14, SHELF_Z, z1).union(hull2((-SHX, SHY), 14, (COL_X - 4, SHY), 14, za, z1 - za).intersect(box(COL_X - 12, 0, 0, 200, 0, 300)))
    b = b.union(box(COL_X - 10, COL_X - 2, SHY - 14, SHY + 14, SHELF_Z - TEN, SHELF_Z + 1))
    hw = 14.0                                                                                                             # as wide as the column: the whole side lies on the print bed
    back = box(-SHX - hw - 3, -SHX, SHY - hw, SHY + hw, z1 - 1, SEN_TOP).intersect(disc(-SHX, SHY, hw + 6, 0, 300))
    front = disc(-SHX, SHY, SEN_HW * 1.414 + 1.2, z1 - 1, SEN_TOP - z1 + 1).intersect(box(-SHX - 1, -SHX + 40, SHY - hw, SHY + hw, 0, 300))   # round towards the arms
    b = b.union(back).union(front)
    b = b.cut(disc(-SHX, SHY, EB_SEAT / 2, za - 1, EB_H + 1)).cut(disc(-SHX, SHY, 8, za - 1, SEN_PB - za + 1))
    b = b.cut(box(-SHX - SEN_HW, -SHX + SEN_HW, SHY - SEN_HW, SHY + SEN_HW + .3, SEN_PB - SEN_UNDER, SEN_TOP + 1))          # open pocket: board and the room under it. 0.3 mm more where it prints as a ceiling
    for ex in (-1, 1):
        for ey in (-1, 1):                                                                                                # corner rests and pegs
            b = b.union(disc(-SHX + ex * SEN_HP, SHY + ey * SEN_HP, 2.7, SEN_PB - SEN_UNDER - .1, SEN_UNDER + .1))
            b = b.union(disc(-SHX + ex * SEN_HP, SHY + ey * SEN_HP, SEN_PEG_D / 2, SEN_PB, SEN_T - .3))
    b = b.cut(box(-SHX - SEN_HW - 9, -SHX - SEN_HW + .1, SHY - 4.5, SHY + 4.5, SEN_PB, SEN_TOP + 1))                      # wire notch in the outer wall
    b = b.cut(WP("YZ", origin=(COL_X - 20, SHY, SHELF_Z - TEN / 2)).circle(LOCK_HOLE / 2).extrude(30))
    hold = [ridge((COL_X - 6 + e * 4, SHY + y, SHELF_Z - v), (e, 0, 0), (0, 0, 1), 5, RIB_P) for e in (-1, 1) for y in (-8.5, 8.5) for v in (5.5, 15)]
    b = b.rotate((0, 0, 0), (1, 0, 0), 90); b = foot(b, b.val().BoundingBox().zmin).rotate((0, 0, 0), (1, 0, 0), -90)      # printed lying on this side
    return add_all(b, hold + ring_ridges(-SHX, SHY, EB_SEAT / 2, za + 3.6, 5, SEAT_RIB, -1))
