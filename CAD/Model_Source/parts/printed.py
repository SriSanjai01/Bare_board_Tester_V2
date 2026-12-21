"""Every printed part, built in its own frame (moving parts) or in place (base). One function per part."""
import math
import cadquery as cq
from .params import *
from .gears import gear_points, rack_points
WP = cq.Workplane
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

def dove(neck, wide, depth, gap=0.0, over=1.0):
    """Dovetail outline in a local frame: opening on x = 0, going to +x. gap: clearance per side (female)."""
    n, w = neck / 2 + gap, wide / 2 + gap
    end = [(depth + gap, -w), (depth + gap, w)] if gap else []
    return [(-over, -n), (0, -n), (depth, -w), *end, (depth, w), (0, n), (-over, n)]
def lock_pin(length, d=LOCK_D):
    """Tapered: goes in easily and gets tight just before the head touches (holes are 0.2 mm larger than d)."""
    return disc(0, 0, d / 2 + 1.5, 0, 3).union(WP("XY", origin=(0, 0, 2.9)).circle(d / 2 + .09).workplane(offset=length).circle(d / 2 - .25).loft())
# ---- arms ----
def crank(ring):
    """Shaft at the origin, elbow at (L1, 0). ring: height of the spacer under the elbow bearing."""
    c = hull2((0, 0), 15, (L1, 0), 13, Z0, CRANK_T).union(disc(0, 0, 8, Z0 + CRANK_T - 1, TOP_BRG - 1 - Z0 - CRANK_T + 1)).union(disc(0, 0, 5.5, TOP_BRG - 2, 2)).union(disc(0, 0, STUB_D / 2, TOP_BRG - 1, EB_H + 1).faces(">Z").chamfer(.6))
    c = c.union(disc(L1, 0, 6, Z0 + CRANK_T - 1, 1 + ring))
    c = c.cut(box(-HORN_SHORT - GAP, HORN_LONG + GAP, -HORN_W / 2 - GAP, HORN_W / 2 + GAP, Z0 - 1, Z0 + HORN_T + GAP))   # the servo horn drops in, its shape turns the crank
    c = c.cut(disc(0, 0, HORN_HUB / 2 + GAP, Z0 - 1, 7))                                                             # hub and horn screw head
    c = c.cut(disc(L1, 0, 7.0, Z0 - 1, 9.2)).cut(disc(L1, 0, EB_PIN / 2, Z0, 40))
    return c.cut(disc(0, 0, MAG_D / 2 + .1, STUB_TOP - MAG_H - .1, 5))                                             # the sensor magnet
STUB_TOP = TOP_BRG + EB_H
def bearing_bores(b, x, z, h, seat=BRG_SEAT, t=BRG_H, mid=6.0):
    return b.cut(disc(x, 0, seat / 2, z - 1, t + 1)).cut(disc(x, 0, seat / 2, z + h - t, t + 1)).cut(disc(x, 0, mid, z - 1, h + 2))
ELBOW = (EB_SEAT, EB_H, 8.0)
TAIL_0, TAIL_1, TAIL_PIN = 25.0, 59.0, 50.0     # dovetails of the steering follower and its lock pin, distance from the wrist
def rear_follower():
    """Elbow at the origin, wrist at (L2, 0). Ends before the wrist and is clamped between head and cap."""
    b = disc(0, 0, 14.5, BEAM_Z, BEAM_H).union(box(0, L2 - 25, -BEAM_W / 2, BEAM_W / 2, BEAM_Z, BEAM_Z + BEAM_H))
    b = bearing_bores(b, 0, BEAM_Z, BEAM_H, *ELBOW)
    x0, x1 = L2 - TAIL_1 - GAP, L2 - TAIL_0 + 1
    low = WP("YZ", origin=(x0, 0, BEAM_Z)).polyline([(y, x) for x, y in dove(HT_N, HT_W, HT_D, GAP)]).close().extrude(x1 - x0)
    top = WP("YZ", origin=(x0, 0, CAP_Z)).polyline([(y, -x) for x, y in dove(HT_N, HT_W, HT_D, GAP)]).close().extrude(x1 - x0)
    return b.cut(low).cut(top).cut(disc(L2 - TAIL_PIN, 0, LOCK_HOLE / 2, BEAM_Z - 1, 40))
def front_follower():
    z, h = BEAM_Z + .5, BEAM_H - 1
    b = disc(0, 0, 14.5, z, h).union(disc(L2, 0, 11, z, h)).union(box(0, L2, -BEAM_W / 2, BEAM_W / 2, z, z + h))
    return bearing_bores(bearing_bores(b, 0, z, h, *ELBOW), L2, z, h)

# ---- probe head: tip on the Z axis, nose along +X, wrist at (-NOSE, 0) ----
W = (-NOSE, 0.0); BACK = 180 - math.degrees(PSI)
EAR_Y = CASE_Y + M_CASE - M_EAR - M_EAR_T     # the servo ears rest on this face
def head():
    end = polar(53, BACK, W); zt = HEAD_Z + PLATE_T; gx0, gx1 = RACK_X - FIT - GW, RACK_X + SLD_X + FIT + GW; gy = SLD_Y / 2 + FIT + GW
    h = hull2(W, 11, end, 9, HEAD_Z, PLATE_T).union(box(-NOSE, gx1, -gy, 13, HEAD_Z, zt)).union(box(PIN_X - 8.5, gx0 + 4, 9, EAR_Y, HEAD_Z, zt)).union(disc(*W, 4, zt - 1, 1.5))
    h = h.union(box(gx0, gx1, -gy, gy, HEAD_Z, GUIDE_TOP))                       # closed guide around the slider
    h = h.union(box(PIN_X - 8.5, gx0 + 4, CASE_Y, EAR_Y, HEAD_Z, GUIDE_TOP))             # servo plate
    rib = WP("XZ", origin=(0, -gy + 3, 0)).polyline([(-25, zt - .5), (gx0 + .5, zt - .5), (gx0 + .5, PIN_Z - 2)]).close().extrude(3)
    h = h.union(rib)
    h = h.cut(box(RACK_X - FIT, RACK_X + SLD_X + FIT, -SLD_Y / 2 - FIT, SLD_Y / 2 + FIT, HEAD_Z - 1, GUIDE_TOP + 1))
    h = h.cut(box(PIN_X - 12, RACK_X, -SLOT_Y - .2, SLOT_Y + .2, PIN_Z - 9.4, PIN_Z + 9.4))      # window for the pinion
    h = h.cut(box(PIN_X - 7, RACK_X, 0, CASE_Y + .5, PIN_Z - 7.2, PIN_Z + 7.2))                           # ... and its collar
    zc = PIN_Z + M_L / 2 - M_SHAFT
    h = h.cut(box(PIN_X - M_W / 2 - GAP, PIN_X + M_W / 2 + GAP, CASE_Y - GAP, EAR_Y + 1, zc - M_L / 2 - GAP, zc + M_L / 2 + GAP))
    for s in (-1, 1): h = h.cut(WP("XZ", origin=(PIN_X, EAR_Y + 1, zc + s * M_HOLES / 2)).circle(.8).extrude(9))
    h = h.cut(disc(*W, PIN / 2, HEAD_Z - 1, 9))
    rail = WP("YZ", origin=(-NOSE - TAIL_1, 0, zt)).polyline([(y, x) for x, y in dove(HT_N, HT_W, HT_D)]).close().extrude(TAIL_1 - TAIL_0 - 1)
    return h.union(rail).cut(disc(-NOSE - TAIL_PIN, 0, LOCK_HOLE / 2, HEAD_Z - 1, 12))
def cap():
    c = hull2(W, 10, polar(53, BACK, W), 8, CAP_Z, CAP_T).union(disc(*W, 4, CAP_Z - .5, 1)).cut(disc(*W, PIN / 2, CAP_Z - 1, 20))
    rail = WP("YZ", origin=(-NOSE - TAIL_1, 0, CAP_Z)).polyline([(y, -x) for x, y in dove(HT_N, HT_W, HT_D)]).close().extrude(TAIL_1 - TAIL_0 - 1)
    return c.union(rail).cut(disc(-NOSE - TAIL_PIN, 0, LOCK_HOLE / 2, CAP_Z - 5, 12))
LIFT_PLANE = lambda x, y, z: cq.Plane(origin=(x, y, z), xDir=(0, 0, 1), normal=(0, -1, 0))   # rack frame -> head frame
# touch sensor on the slider: the receptacle floats up PR_TRAVEL in the foot, held down by a small spring between a collar on
# it and a ledge. The slot sensor sits right over the needle; the receptacle's top end, with a flag tube on it, rises into
# its beam when the needle lands. The sensor slides 3 mm up and down in its pocket: set it so it switches 0.3 to 0.8 mm up
# (the status page shows the touch), then a drop of glue. Everything stays in front of the guide (x > HOOD_X0).
HOOD_X0 = RACK_X + SLD_X + FIT + GW + .8          # 0.8 mm in front of the guide
COL_Z0 = HB + 7; COL_Z1 = COL_Z0 + 1.5; LEDGE = (HB + 12.5, HB + 14.0); OPT_Z0 = LEDGE[1]; POCKET_Z1 = OPT_Z0 + OPT_H + 3
HOOD_X1 = OPT_W / 2 + GAP + 1.2; HOOD_Y = OPT_L / 2 + GAP + 1.2; HOOD_Z1 = POCKET_Z1 + 1.2
FLAG = (HB + 13.5, HB + 16.5)                     # flag tube on the receptacle's top end (HB + 15.5): 1 mm above it, wire out of its side
def probe_collar():
    """Glued on the receptacle, underside 18 mm above its lower end. Rest position. The spring sits on it."""
    return disc(0, 0, 2.5, COL_Z0, COL_Z1 - COL_Z0).cut(disc(0, 0, PR_HOLE / 2, COL_Z0 - 1, 5))
def probe_flag():
    """Glued on the receptacle's top end. The wire comes out of the slot."""
    return disc(0, 0, 1.3, FLAG[0], FLAG[1] - FLAG[0]).cut(disc(0, 0, PR_HOLE / 2, FLAG[0] - 1, 9)).cut(box(0, 2, -.5, .5, FLAG[1] - 1.5, FLAG[1] + 1))
def slider():
    """Raised position. Teeth sit in a slot, the flat strips beside them run on the guide."""
    top = HB + 62; y = SLD_Y / 2; x0, x1 = RACK_X, RACK_X + SLD_X; foot = WP("XY", origin=(0, 0, HB - 1)).polyline([(x1 - 1, -y), (x1, -y), (3, -3), (3, 3), (x1, y), (x1 - 1, y)]).close().extrude(8)
    s = box(x0, x1, -y, y, HB - 1, top).union(foot)
    lo, hi = PIN_Z - 10, PIN_Z + LIFT + 10
    s = s.cut(box(x0 - 1, x0 + 2.25, -SLOT_Y, SLOT_Y, lo, hi))
    teeth = WP(LIFT_PLANE(x0 + 1, SLOT_Y + .2, PIN_Z)).polyline(rack_points(lo - PIN_Z, hi - PIN_Z, -3)).close().extrude(2 * SLOT_Y + .4)
    s = s.union(teeth)
    ox, oy = OPT_W / 2 + GAP / 4, OPT_L / 2 + GAP / 4                                     # press fit, slides with a push
    s = s.union(box(HOOD_X0, HOOD_X1, -HOOD_Y, HOOD_Y, HB - 1, COL_Z0))                   # base in front of the guide: the collar rests on it
    s = s.union(box(x1 - 1, HOOD_X0 + .01, -3, 3, HB - 1, COL_Z0))
    for e in (-1, 1): s = s.union(box(HOOD_X0, HOOD_X1, *sorted((e * (oy + .05), e * HOOD_Y)), HB - 1, HOOD_Z1))   # side walls up to the hood
    s = s.union(box(HOOD_X0, HOOD_X1, -HOOD_Y, HOOD_Y, LEDGE[0], HOOD_Z1))               # ledge and hood
    s = s.cut(disc(0, 0, 1.5, LEDGE[0] - 1, 3))                                           # receptacle and flag through the ledge
    s = s.cut(box(-ox, ox, -oy, oy, OPT_Z0, POCKET_Z1)).cut(box(-2.5, 2.5, -oy + 1, oy - 1, POCKET_Z1 - 1, HOOD_Z1 + 1))   # pocket, leads out the top
    s = s.cut(box(0, HOOD_X1 + 1, -2, 2, OPT_Z0, OPT_Z0 + 6))                             # window for the probe wire, along the slot
    return s.cut(disc(0, 0, PR_HOLE / 2, HB - 5, 30))
def lift_pinion(down=0.0):
    g = WP("XY").polyline(gear_points(LIFT_N)).close().extrude(6).translate((0, 0, -3)).union(WP("XY", origin=(0, 0, -8.3)).circle(6.5).extrude(6))
    arm = -CASE_Y + M_ARM_1 + GAP     # bottom of the horn pocket, open towards the servo
    g = g.cut(disc(0, 0, M_HUB / 2 + GAP, -9, arm + 9)).cut(box(-M_ARM_L / 2 - GAP, M_ARM_L / 2 + GAP, -M_ARM_W / 2 - GAP, M_ARM_W / 2 + GAP, -9, arm)).cut(disc(0, 0, 1.2, -9, 20)).cut(disc(0, 0, 2.2, 1.5, 5))   # hub, trimmed horn, screw
    g = g.rotate((0, 0, 0), (0, 0, 1), -math.degrees(down / LIFT_R))
    return cq.Workplane(obj=g.val().moved(LIFT_PLANE(PIN_X, 0, PIN_Z).location))

# ---- base ----
DIAG = 225.0
def to_diag(p): return p.rotate((0, 0, 0), (0, 0, 1), DIAG)
def uv(u, v): return polar(math.hypot(u, v), DIAG + math.degrees(math.atan2(v, u)))
POD_Y = (SHY - 23, SHY + 45); POD_DT = (SHY - 11, SHY + 33); SEAM = (22.0, 85.0, 134.0)
PL_Z = CL_SERVO_TOP - (M_CASE - M_EAR - M_EAR_T)       # underside of the clamp servo plate = servo ears
PL_V0, PL_V1, PL_PIN = 14.0, 44.0, 39.0
def plate_outline(gap=0.0):
    e, zm = PLATE_U + gap, PL_Z + PLATE_H / 2
    return [(-e, PL_Z - gap), (e, PL_Z - gap), (e + PLATE_V, zm), (e, PL_Z + PLATE_H + gap), (-e, PL_Z + PLATE_H + gap), (-e - PLATE_V, zm)]
def seam_tab(c, along_x, gap=0.0):
    """Puzzle tab on the edge of a quarter at distance c from the centre (gap = 0), or its pocket in the next quarter.
    The tab is a vertical dovetail below the deck. Its top slopes 45 degrees, so it prints without supports, and stops the pocket."""
    g, zt = .1, DECK_Z - DECK_T + (GAP if gap else 0); z0 = KEY_Z0 - (1 if gap else 0)
    s = 1 if not gap else -1                                # tab points out of its own quarter, pocket into it
    t = WP("XY", origin=(0, 0, z0)).polyline([(x, y - c) for x, y in dove(KEY_N, KEY_W2, KEY_D, gap, over=.2 if not gap else .3)]).close().extrude(zt - z0)
    t = t.cut(WP("XZ", origin=(0, -c + 20, 0)).polyline([(0, zt), (12, zt - 12), (12, zt + 1), (0, zt + 1)]).close().extrude(40))
    if s < 0: t = t.mirror("YZ")
    return t if along_x else t.mirror(cq.Vector(1, -1, 0).toTuple(), (0, 0, 0))
SWAP = lambda p: p.mirror((1, -1, 0), (0, 0, 0))         # a side along y <-> a side along x
DECK_U = DECK_Z - DECK_T                                # underside of the deck = top of the walls
def wall_tab(s, depth, gap=0.0):
    """Vertical dovetail from a wall into the deck block. gap = 0: the tab, drawn where the wedge holds it."""
    out, top, z0 = (0, DECK_U + GAP, KEY_Z0 - 1) if gap else (W_OUT, DECK_U, KEY_Z0)
    x = -HALF + depth - out
    t = WP("XY", origin=(0, 0, z0)).polyline([(x + a, b - s) for a, b in dove(KEY_N, KEY_W2, KEY_D, gap)]).close().extrude(top - z0)
    return t.cut(WP("XZ", origin=(0, 20 - s, 0)).polyline([(x, top), (x + 12, top - 12), (x + 12, top + 1), (x, top + 1)]).close().extrude(40))
def wall_blocks(tabs, wedge, joined):
    """Blocks under the deck that take the tabs of one wall and hold its wedge."""
    b = lambda s0, s1, d: box(-HALF + d + .1, -HALF + d + 12, -s1, -s0, KEY_Z0, DECK_Z - 1)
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
    s, d = wedge; f = -H + d + .1; t = lambda z: f - WG_T - (68 - z) * WG_S - .02     # sloped recess for the wedge
    return w.cut(WP("XZ", origin=(0, -s + WG_W / 2 + GAP, 0)).polyline([(-H + d + 2, -1), (-H + d + 2, DECK_U + 1), (t(DECK_U + 1), DECK_U + 1), (t(26), 26), (t(26), -1)]).close().extrude(WG_W + 2 * GAP))
def joint_pad(s0, s1, thick=WJ_PAD):
    """Thicker wall around a wall joint, below the deck blocks. 45 degrees on top: prints upside down without supports."""
    x = -HALF + WALL - .5
    return WP("XZ", origin=(0, -s0, 0)).polyline([(x, 0), (-HALF + thick, 0), (-HALF + thick, WJ_Z - thick + WALL), (-HALF + WALL, WJ_Z), (x, WJ_Z)]).close().extrude(s1 - s0)
def joint_tab(s, way, gap=0.0):
    """Vertical dovetail at the end of a wall, pointing along the wall (way = 1: away from the middle). With gap: its pocket."""
    pts = [(-HALF + WJ_T + b, -(s + way * a)) for a, b in dove(WJ_N, WJ_W, WJ_D, gap, over=.6)]
    t = WP("XY", origin=(0, 0, -1 if gap else 0)).polyline(pts).close().extrude(WJ_Z + 2)
    if gap: return t
    t = t.intersect(joint_pad(s - 20, s + 20)); top = WJ_Z - WJ_PAD + WALL
    return t.cut(WP("YZ", origin=(-HALF, 0, 0)).polyline([(-s, top), (-s - way * 12, top - 12), (-s - way * 12, 60), (-s, 60)]).close().extrude(40))
def wall_wedge(s, depth):
    """The bracket wedge again, upside down: pushed in from below between deck block and wall."""
    return wedge().translate((HALF, -SHY - 11, 0)).rotate((0, 0, 0), (1, 0, 0), 180).translate((-HALF + depth + .1, -s, 68 + WG_Z0))
def pod_grooves(): return [WP("XY", origin=(0, 0, DT_Z)).polyline([(-HALF + x, y - c) for x, y in dove(DT_N, DT_W, DT_D, GAP)]).close().extrude(100) for c in POD_DT]
def end_grooves(clamp):
    c, d, z = (-ESP_X, ED_S, ESP_Z) if clamp else (NP_X, NP_S, NP_G)
    return [WP("XY", origin=(0, 0, z)).polyline([(e * d - c + b, -HALF + a) for a, b in dove(ED_N, ED_W, ED_D, GAP)]).close().extrude(100) for e in (-1, 1)]
def cut_all(p, tools): return cq.Workplane(obj=p.val().cut(*[v for h in tools for v in h.solids().vals()]))
def side_wall(clamp):
    """Wall of a motor bracket. clamp: the one at the front left, else its mirror image at the back left."""
    w = wall_body(.1, HALF, WX_TABS, WX_WEDGE, WX_PADS).union(joint_pad(.1, 9))
    w = w.union(joint_pad(133.5, HALF - WALL - .1, HALF - WJ_C)).cut(SWAP(joint_tab(WJ_C, 1, KEY_GAP)))      # corner
    w = w.cut(joint_tab(0, 1, KEY_GAP)) if clamp else w.union(joint_tab(.1, -1))                              # middle of the side
    lead = WP("YZ", origin=(-HALF - 5, -19, 34)).polyline([(-7, 0), (0, 7), (7, 0), (0, -7)]).close().extrude(30)     # servo lead
    w = cut_all(w, pod_grooves() + [lead])
    return w if clamp else w.mirror("XZ")
def end_wall(clamp):
    """clamp: short wall with the ESP32 grooves (front left). Else the long wall with the name plate grooves (back left, reaches over the middle)."""
    c = HALF - WALL - .1
    if clamp: w = wall_body(W_SPLIT + .1, c, WE_TABS, WE_WEDGE, WE_PADS).union(joint_pad(W_SPLIT + .1, W_SPLIT + 9)).union(joint_tab(W_SPLIT + .1, -1))
    else: w = wall_body(-W_SPLIT + .1, c, WN_TABS, WN_WEDGE, WN_PADS).union(joint_pad(-W_SPLIT + .1, -W_SPLIT + 9)).cut(joint_tab(-W_SPLIT, 1, KEY_GAP))
    w = SWAP(w.union(joint_pad(WJ_C - 9, WJ_C - .1)).union(joint_tab(WJ_C - .1, 1)))
    tools = end_grooves(clamp)
    if not clamp: tools.append(WP("XZ", origin=(44, -HALF + 10, 45)).polyline([(-10, 0), (0, 10), (10, 0), (0, -10)]).close().extrude(20))   # cable exit
    w = cut_all(w, tools)
    return w if clamp else w.mirror("XZ")
def quarter(clamp):
    """Quarter of the deck, front left (x < 0, y < 0) with the clamp slot, or the back left one (y > 0) without it. The walls slide in from below."""
    H = HALF; g = .1; inside = box(-H + WALL + .1, -g, -H + WALL + .1, -g, 0, DECK_Z)
    q = box(-H, -g, -H, -g, DECK_U, DECK_Z)
    q = q.union(box(-FLANGE, -g, -H, -g, DECK_U - FLANGE_H, DECK_Z).intersect(inside)).union(box(-H, -g, -FLANGE, -g, DECK_U - FLANGE_H, DECK_Z).intersect(inside))
    d, w = (13, 10.5) if clamp else (FLANGE, 9)             # deep blocks around the pockets, thin ones behind the tabs
    for c in SEAM:
        q = q.union(box(-d, -g, -c - w, -c + w, KEY_Z0, DECK_Z - 1).intersect(inside)).union(box(-c - w, -c + w, -d, -g, KEY_Z0, DECK_Z - 1).intersect(inside))
        if not clamp: q = q.union(seam_tab(c, True)).union(seam_tab(c, False))
    end = (WE_TABS, WE_WEDGE, True) if clamp else (WN_TABS, WN_WEDGE, False)
    q = q.union(wall_blocks(WX_TABS, WX_WEDGE, True)).union(SWAP(wall_blocks(*end)))
    tools = [seam_tab(c, e, KEY_GAP) for c in SEAM for e in (True, False)] if clamp else []
    tools += pod_grooves() + end_grooves(clamp) + [wall_tab(*t, KEY_GAP) for t in WX_TABS] + [SWAP(wall_tab(*t, KEY_GAP)) for t in end[0]]
    if clamp:
        for M in (XM, YM):                                  # one pad drive for the side of the board, one for the bottom
            rail = box(U0 - 22, U1 + RACK_B + 1, -12, -CL_RACK_BACK - FIT, RACK_TOP - RACK_T, DECK_Z - 1)
            for e in (-1, 1): rail = rail.union(box(*sorted((CL_U + e * (PLATE_U + .2), CL_U + e * (PLATE_U + 8))), PL_V0 - 3, PL_V1 + 2, PL_Z - 3, DECK_Z - 1))
            q = q.union(M(rail))
            tools.append(M(box(U0 - KEY_L / 2 - 1, U1 + KEY_L / 2 + 1, -KEY_W / 2, KEY_W / 2, 50, DECK_Z + 1)))
            tools.append(M(WP("XZ", origin=(CL_U, PL_V0, 0)).polyline(plate_outline(GAP)).close().extrude(-60)))
            tools.append(M(WP("YZ", origin=(CL_U - 40, PL_PIN, PL_Z + PLATE_H / 2)).circle(THIN_HOLE / 2).extrude(20)))
    q = cut_all(q, tools)
    return q if clamp else q.mirror("XZ")
CL_RACK_BACK = 7.0
KEY_PIN = 12.0                                            # lock pin of the jaw, outside the board
def key_outline(gap=0.0):
    """Head of the slide key above the deck (y, z): shelf, neck, 45 degree flare."""
    n, w, z = 3.0 + gap, KEY_W / 2 - FIT + gap, DECK_Z + GAP
    return [(-n, z - 1), (n, z - 1), (n, z + 1.2 - gap), (w, z + 4 - gap), (w, z + 5 + gap), (-w, z + 5 + gap), (-w, z + 4 - gap), (-n, z + 1.2 - gap)]
def XM(p): return p.rotate((0, 0, 0), (0, 0, 1), 180).translate((0, -D_K, 0))   # pad frame -> pad at the left side of the board (front left quarter)
def YM(p): return SWAP(XM(p))                                                   # -> pad at the front side of the board, its mirror image
def pad(small):
    """Flat pad, face at u = 0, board towards -u: ledge under the board, fence, lip over its edge. Slides onto the key, one lock pin.
    The corner towards the other pad is cut off at 45 degrees, so the two pads of a quarter pass each other on a 60 x 60 mm board."""
    z0 = DECK_Z + GAP; off = OFF_S if small else OFF_L; zl = BOARD_Z + .2
    p = box(-6, 6, PAD_V0, PAD_V1, z0, SEAT_Z).union(box(0, 6, PAD_V0, PAD_V1, z0, zl + LIP_T)).union(box(-LIP, 0, PAD_V0, PAD_V1, zl, zl + LIP_T))
    p = p.union(box(0, off + KEY_L / 2, PAD_V0, 9, z0, SEAT_Z - .4))
    p = p.cut(WP("XY", origin=(0, 0, z0 - 1)).polyline([(-30, -22.5), (4.5, 12), (-30, 12)]).close().extrude(20))
    p = p.cut(WP("YZ", origin=(off - KEY_L / 2 - GAP, 0, 0)).polyline(key_outline(GAP)).close().extrude(80))
    return p.cut(disc(off + KEY_PIN, 0, LOCK_HOLE / 2, z0, 20))
def clamp_rack():
    """Pad frame, origin at the slide key, which runs in the deck slot and carries the pad. Teeth reach forward to the pinion."""
    r = WP("XY", origin=(0, CL_V, RACK_TOP - RACK_T)).polyline(rack_points(-RACK_A, RACK_B, -CL_V - CL_RACK_BACK)).close().extrude(RACK_T)
    r = r.union(box(-KEY_L / 2, KEY_L / 2, -KEY_W / 2 + FIT, KEY_W / 2 - FIT, RACK_TOP - 1, DECK_Z + GAP))
    r = r.union(WP("YZ", origin=(-KEY_L / 2, 0, 0)).polyline(key_outline()).close().extrude(KEY_L))
    return r.cut(disc(KEY_PIN, 0, LOCK_HOLE / 2, DECK_Z - 4, 20))
def clamp_pinion(shift):
    zb = RACK_TOP - RACK_T + 1; g = WP("XY", origin=(0, 0, zb)).polyline(gear_points(CL_N)).close().extrude(6); arm = CL_SERVO_TOP + M_ARM_1 + GAP
    g = g.cut(disc(0, 0, M_HUB / 2 + GAP, zb - 1, arm - zb + 1)).cut(box(-M_CL_ARM / 2 - GAP, M_CL_ARM / 2 + GAP, -M_ARM_W / 2 - GAP, M_ARM_W / 2 + GAP, zb - 1, arm))
    return g.cut(disc(0, 0, 1.2, zb - 1, 10)).rotate((0, 0, 0), (0, 0, 1), math.degrees(shift / CL_R)).translate((CL_U, CL_V + CL_R, 0))
def clamp_plate():
    """Carries the clamp servo, slides under the deck towards the rack until it stops, one lock pin."""
    v, cx = CL_V + CL_R, CL_U + M_L / 2 - M_SHAFT
    p = WP("XZ", origin=(CL_U, PL_V0 + GAP, 0)).polyline(plate_outline()).close().extrude(-(PL_V1 - PL_V0 - GAP))
    p = p.cut(box(cx - M_L / 2 - GAP, cx + M_L / 2 + GAP, v - M_W / 2 - GAP, v + M_W / 2 + GAP, PL_Z - 1, PL_Z + PLATE_H + 1))
    for e in (-1, 1): p = p.cut(disc(cx + e * M_HOLES / 2, v, .8, PL_Z - 1, 8))
    p = p.cut(WP('XY', origin=(CL_U, 0, PL_Z - 1)).polyline([(30, PL_V1 - 13), (30, PL_V1 + 1), (12, PL_V1 + 1)]).close().extrude(PLATE_H + 2))   # passes the base wall
    return p.cut(WP("YZ", origin=(CL_U - 40, PL_PIN, PL_Z + PLATE_H / 2)).circle(THIN_HOLE / 2).extrude(30))

# ---- corner drives: built at +Y, the other one is its mirror image ----
COL_X = -SHX - 33.0; TEN = 20.0     # tenon length of the bridge
_YC = SHY - S_SHAFT + S_L / 2; _YE = (S_L / 2 + S_EARL / 2) / 2; STAPLE_Y = (_YC - _YE, _YC + _YE); ST_Z = SHELF_Z - SHELF_T - ST_PIN / 2 - .2   # middle of the ears, height of the staple pins
def staple_pin():
    """The flat on the head faces the bracket."""
    return lock_pin(30, ST_PIN).cut(box(ST_PIN / 2 + .05, 9, -9, 9, -1, 3))
def staple():
    """Holds one MG995 ear: legs go down through the bracket, a pin under the shelf locks them. Body towards +Y."""
    z0, z1 = SHELF_Z + S_EAR_T + .1, SHELF_Z + S_EAR_T + .1 + ST_TOP; x = ST_IN + ST_LEG; w = S_EARL / 4 - S_L / 4
    b = box(-x, x, -ST_Y / 2, w - .2, z0, z1)
    for e in (-1, 1): b = b.union(box(*sorted((e * ST_IN, e * x)), -ST_Y / 2, ST_Y / 2, ST_Z - 4.5, z1))
    return b.cut(WP("YZ", origin=(-30, 0, ST_Z)).circle(ST_PIN / 2 + .1).extrude(60))
# ESP32 holder, local frame: x along the wall, y = distance in front of the wall, z up
def to_wall(p): return p.mirror("XZ").translate((ESP_X, -HALF, 0))
ESP_TOP = ESP_B + ESP_W; ESP_E = ESP_L / 2 + GAP; ESP_PIN = (7.4, ESP_TOP - 3.6)
def esp_tray():
    """The board slides in from above, component side to the wall, pins outwards. Both ends are open for the USB plug."""
    a, o, i, top = .1, ESP_E + 4, ESP_E - 2.8, ESP_TOP + .1; f0, f1 = ESP_D - GAP, ESP_D + ESP_T + GAP; mid = ESP_B + ESP_W / 2
    p = box(-o, o, a, 4.1, ESP_Z + GAP, top).union(box(-o, o, a, 20, ESP_Z + GAP, ESP_B - 1))
    for e in (-1, 1):
        b = lambda x0, x1, *r: box(*sorted((e * x0, e * x1)), *r)
        p = p.union(b(ESP_E, o, a, 20, ESP_Z + GAP, top)).union(b(i, o, f1, 20, ESP_Z + GAP, top))   # end wall, front lip
        p = p.union(b(i, o, f0 - 3, 20, ESP_Z + GAP, ESP_B)).union(b(i, o, f0 - 3, f0, ESP_B - 1, ESP_B + 4))   # step under the board, lower back lip
        p = p.cut(b(ESP_E, o + 1, 7.5, 17.5, mid - 7.5, mid + 7.5)).cut(b(ESP_E, o + 1, 10.7, f1, mid - 7.5, top + 1))   # plug window, way in for the USB socket
        p = p.union(WP("XY", origin=(0, 0, ESP_Z + GAP)).polyline([(e * ED_S + y, -x) for x, y in dove(ED_N, ED_W, ED_D, over=.2)]).close().extrude(top - ESP_Z - GAP))
    return p.cut(WP("YZ", origin=(ESP_E - 1, *ESP_PIN)).circle(THIN_HOLE / 2).extrude(6))
def esp_clip():
    """Closes the tray: feet behind the upper corners of the board, held by one lock pin."""
    z = ESP_TOP + .3; i = ESP_E - 2.8; c = box(-ESP_E - 4, ESP_E + 4, 4.3, 20, z, z + 3)
    for e in (-1, 1): c = c.union(box(*sorted((e * i, e * (ESP_E - .2))), ESP_D - 3.3, ESP_D - .1, ESP_TOP - 4, z + 1))
    c = c.union(box(14, ESP_E - .2, 4.3, 10.5, ESP_TOP - 7.5, z + 1))
    return c.cut(WP("YZ", origin=(12, *ESP_PIN)).circle(THIN_HOLE / 2).extrude(20))
def name_text(words, cap, align, x, z):
    """Raised text on the plate, seen from the front. cap: height of the capitals, x and z: left or right end and baseline."""
    font = dict(fontPath=FONT, kind="bold", combine=False, halign="left", valign="bottom")
    up = lambda s, size: WP("XZ", origin=(0, -HALF - .1 - NP_T + .3, 0)).text(s, size, NP_UP + .3, **font).val()
    h = up("E", 100).BoundingBox(); size = 100 * cap / h.zlen
    base = up("E", size).BoundingBox().zmin; t = up(words, size); b = t.BoundingBox()
    return t.translate(cq.Vector(x - (b.xmin if align == "left" else b.xmax), 0, z - base)), b.xlen
def name_plate(split=False):
    """In place on the front wall. split: plate and letters apart, to show them in two colours. Slides down into two grooves and rests on their ends."""
    y = -HALF - .1; p = box(NP_X - NP_W / 2, NP_X + NP_W / 2, y - NP_T, y, NP_Z0, NP_Z1).edges("|Y").fillet(3)
    for e in (-1, 1): p = p.union(WP("XY", origin=(0, 0, NP_G + GAP)).polyline([(NP_X + e * NP_S + b, -HALF + a) for a, b in dove(ED_N, ED_W, ED_D, over=.2)]).close().extrude(NP_Z1 - NP_G - GAP))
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
    x1 = -HALF - .1 - POD_OUT; x0 = COL_X - 14; y0, y1 = POD_Y; zt = SHELF_Z; zb = 14.0
    p = box(x1 - 7, x1, y0, y1, zb, zt).union(box(x0, x1, y0, y1, zt - SHELF_T, zt)).union(box(x0, COL_X + 2, SHY - 18, SHY + 18, zt - TEN - 3, zt))
    for y in (y0, y1 - 5): p = p.union(WP("XZ", origin=(0, y + 5, 0)).polyline([(x1, zb), (x1, zt), (x0, zt), (x0, zt - SHELF_T)]).close().extrude(5))
    for y in (y0, y1 - LEG): p = p.union(box(x0, x0 + LEG, y, y + LEG, LEG_Z, zt))        # legs: the motor stands on the table
    for y in POD_DT: p = p.union(WP("XY", origin=(0, 0, DT_Z + GAP)).polyline([(-HALF - POD_OUT + a, y + b) for a, b in dove(DT_N, DT_W, DT_D)]).close().extrude(zt - DT_Z - GAP))
    p = p.cut(WP("XZ", origin=(0, SHY + 11 + WG_W / 2 + GAP, 0)).polyline(wedge_outline(34, zt + 1, 5, .02)).close().extrude(WG_W + 2 * GAP))   # room for the wedge
    by0 = SHY - S_SHAFT; p = p.cut(box(-SHX - S_W / 2 - GAP, -SHX + S_W / 2 + GAP, by0 - GAP, by0 + S_L + GAP, zt - 10, zt + 1))
    for y in STAPLE_Y:
        for e in (-1, 1): p = p.cut(box(*sorted((-SHX + e * (ST_IN - GAP), -SHX + e * (ST_IN + ST_LEG + GAP))), y - ST_Y / 2 - GAP, y + ST_Y / 2 + GAP, zt - 10, zt + 1))
    p = p.cut(box(COL_X - 10 - GAP, COL_X - 2 + GAP, SHY - 14 - GAP, SHY + 14 + GAP, zt - 40, zt + 1))
    return p.cut(WP("YZ", origin=(x0 - 1, SHY, zt - TEN / 2)).circle(LOCK_HOLE / 2).extrude(20))
# angle sensor over the crank stub: the AS5600 module drops in from above, chip side DOWN, into an open pocket.
# The pocket walls centre it over the shaft; it rests on four small rings round its corner holes, four pegs go through
# the holes, a drop of hot glue on each peg keeps it. The wires leave upwards and out through a notch in the outer wall.
SEN_PB = STUB_TOP + SEN_AIR + SEN_CHIP; SEN_PT = SEN_PB + SEN_T; SEN_TOP = SEN_PT + 0.6
SEN_HW = SEN_W / 2 + GAP; SEN_HP = SEN_HOLE_PITCH / 2
def bridge():
    """Carries the upper shoulder bearing and the angle sensor. Its tenon drops into the bracket, one lock pin."""
    z1 = TOP_BRG + 9; za = TOP_BRG
    b = box(COL_X - 12, COL_X, SHY - 14, SHY + 14, SHELF_Z, z1).union(hull2((-SHX, SHY), 14, (COL_X - 4, SHY), 13.999, za, z1 - za).intersect(box(COL_X - 12, 0, 0, 200, 0, 300)))
    b = b.union(box(COL_X - 10, COL_X - 2, SHY - 14, SHY + 14, SHELF_Z - TEN, SHELF_Z + 1))
    hw = SEN_HW + 2.5
    back = box(-SHX - hw - 3, -SHX, SHY - hw, SHY + hw, z1 - 1, SEN_TOP).intersect(disc(-SHX, SHY, hw + 6, 0, 300))
    front = disc(-SHX, SHY, SEN_HW * 1.414 + 1.2, z1 - 1, SEN_TOP - z1 + 1).intersect(box(-SHX - 1, -SHX + 40, SHY - 40, SHY + 40, 0, 300))   # round towards the arms
    b = b.union(back).union(front)
    b = b.cut(disc(-SHX, SHY, EB_SEAT / 2, za - 1, EB_H + 1)).cut(disc(-SHX, SHY, 8, za - 1, SEN_PB - za + 1))
    b = b.cut(box(-SHX - SEN_HW, -SHX + SEN_HW, SHY - SEN_HW, SHY + SEN_HW, SEN_PB - SEN_UNDER, SEN_TOP + 1))               # open pocket: board and the room under it
    for ex in (-1, 1):
        for ey in (-1, 1):                                                                                                # corner rests and pegs
            b = b.union(disc(-SHX + ex * SEN_HP, SHY + ey * SEN_HP, 2.7, SEN_PB - SEN_UNDER - .1, SEN_UNDER + .1))
            b = b.union(disc(-SHX + ex * SEN_HP, SHY + ey * SEN_HP, SEN_PEG_D / 2, SEN_PB, SEN_T - .3))
    b = b.cut(box(-SHX - SEN_HW - 9, -SHX - SEN_HW + .1, SHY - 4.5, SHY + 4.5, SEN_PB, SEN_TOP + 1))                      # wire notch in the outer wall
    return b.cut(WP("YZ", origin=(COL_X - 20, SHY, SHELF_Z - TEN / 2)).circle(LOCK_HOLE / 2).extrude(30))
