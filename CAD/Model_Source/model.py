"""Auto-clamp dual flying-probe tester, 300 mm base, all parts 3D printed."""
import math
import cadquery as cq
from soma import add_part, param
from soma.fasteners import Screw, Nut
from parts.params import *
from parts import printed as P, bought as Q
from parts.arm import solve

# What drives the size: the 300 mm base and boards from 60 x 60 to 160 x 160 mm, any rectangle. These values only move parts.
BW = param(150.0, "Board width", min=B_MIN, max=B_MAX, step=1, unit="mm", group="Clamp")
BH = param(100.0, "Board height", min=B_MIN, max=B_MAX, step=1, unit="mm", group="Clamp")
OPEN = param(0.0, "Clamp opening", min=0, max=OPEN_MAX, step=0.5, unit="mm", group="Clamp")
LX = param(-30.0, "Left probe X", min=-REACH, max=REACH, step=1, unit="mm", group="Left probe")
LY = param(0.0, "Left probe Y", min=-REACH, max=REACH, step=1, unit="mm", group="Left probe")
LD = param(0.0, "Left probe down", min=0, max=LIFT, step=1, unit="mm", group="Left probe")
RX = param(30.0, "Right probe X", min=-REACH, max=REACH, step=1, unit="mm", group="Right probe")
RY = param(0.0, "Right probe Y", min=-REACH, max=REACH, step=1, unit="mm", group="Right probe")
RD = param(0.0, "Right probe down", min=0, max=LIFT, step=1, unit="mm", group="Right probe")

BLUE, ORANGE, GREEN, GREY = (.16, .34, .55), (.93, .52, .13), (.20, .60, .45), (.78, .80, .83)
DARK, METAL, GOLD = (.12, .13, .15), (.72, .75, .78), (.86, .66, .22)
Z = ((0, 0, 0), (0, 0, 1))
def put(p, angle=0, at=(0, 0, 0)): return p.rotate(*Z, angle).translate((*at[:2], at[2] if len(at) > 2 else 0))
def printed(name, p, color, group):
    s = p.val(); assert s.isValid() and len(p.solids().vals()) == 1, f"{name}: {len(p.solids().vals())} solids, valid {s.isValid()}"
    add_part(name, p, color=color, group=group)
def bought(name, p, color, group): add_part(name, p, color=color, alpha=1, role="reference", group=group)

crank_r, crank_f, rear, front = P.crank(1.5), P.crank(2.0), P.rear_follower(), P.front_follower()
head, cap, slider, pod, bridge, wedge = P.head(), P.cap(), P.slider(), P.pod(), P.bridge(), P.wedge()
qa, qb, rack, plate = P.quarter(True), P.quarter(False), P.clamp_rack(), P.clamp_plate()
PADS = {s: P.pad(s) for s in (True, False)}
brg, ebrg, mg995, mg90s = Q.bearing(), Q.bearing(EB_D, EB_H, EB_B), Q.mg995(), Q.mg90s()
SIDE, END = {c: P.side_wall(c) for c in (True, False)}, {c: P.end_wall(c) for c in (True, False)}

if LX + LY > 0 or RX + RY < 0:
    raise ValueError("Left probe: bottom left half (X + Y at most 0). Right probe: top right half (X + Y at least 0)")
TIPS, LINE = math.hypot(LX - RX, LY - RY), min(-(LX + LY), RX + RY) / math.sqrt(2)
if TIPS < TIP_GAP or (LINE < LINE_GAP and TIPS < FAR):
    raise ValueError(f"The heads could touch: keep the probes {TIP_GAP:g} mm apart and {LINE_GAP:g} mm away from the diagonal")

for side, turn, x, y, down in (("Left", 0, LX, LY, LD), ("Right", 180, -RX, -RY, RD)):
    k = solve(x, -y); g = f"{side} arm"; A, B = (-SHX, SHY), (-SHX, -SHY); E, F, M, tip = k["E"], k["F"], k["M"], (x, -y)
    t = lambda p: p.rotate(*Z, turn)                      # left half of the machine -> this side
    arm = lambda p, a=0, at=(0, 0): t(put(p, a, at).mirror("XZ"))   # arm design frame -> machine
    spot = lambda q, z: (q[0], -q[1], z)                  # same for a point (screws are built in place)
    # base and clamp
    printed(f"{side} deck with slot", t(qa), GREY, "Base"); printed(f"{side} deck plain", t(qb), GREY, "Base")
    for nm, cl in (("front", True), ("back", False)):      # walls that slide into the deck
        m = (lambda p: p) if cl else (lambda p: p.mirror("XZ")); e, en = (WE_WEDGE, "short") if cl else (WN_WEDGE, "long")
        printed(f"{side} {nm} side wall", t(SIDE[cl]), GREY, "Base"); printed(f"{side} {en} end wall", t(END[cl]), GREY, "Base")
        printed(f"{side} {nm} side wall wedge", t(m(P.wall_wedge(*WX_WEDGE))), GREEN, "Base"); printed(f"{side} {en} end wall wedge", t(m(P.SWAP(P.wall_wedge(*e)))), GREEN, "Base")
    for ax, PM, size in (("side", P.XM, BW), ("front", P.YM, BH)):    # pad at the side of the board (moves along X) and at its front (along Y)
        small = size < B_MID; face = size / 2 + OPEN; key = face + (OFF_S if small else OFF_L); shift = key - CL_U; gc = f"{side} clamp"
        printed(f"{side} {ax} {'small' if small else 'large'} pad", t(PM(PADS[small].translate((face, 0, 0)))), GREEN, gc)
        printed(f"{side} {ax} clamp rack", t(PM(rack.translate((key, 0, 0)))), ORANGE, gc)
        printed(f"{side} {ax} pad pin", t(PM(P.lock_pin(7).rotate((0, 0, 0), (1, 0, 0), 180).translate((key + P.KEY_PIN, 0, SEAT_Z - .4 + 3)))), GREY, gc)
        printed(f"{side} {ax} clamp plate pin", t(PM(P.lock_pin(14, THIN_D).rotate((0, 0, 0), (0, 1, 0), 90).translate((CL_U - PLATE_U - 11, P.PL_PIN, P.PL_Z + PLATE_H / 2)))), GREY, gc)
        printed(f"{side} {ax} clamp pinion", t(PM(P.clamp_pinion(shift))), ORANGE, gc)
        printed(f"{side} {ax} clamp servo plate", t(PM(plate)), BLUE, gc)
        bought(f"{side} {ax} clamp horn", t(PM(Q.small_horn(M_CL_ARM).rotate(*Z, math.degrees(shift / CL_R)).translate((CL_U, CL_V + CL_R, CL_SERVO_TOP)))), METAL, gc)
        bought(f"{side} {ax} clamp MG90S", t(PM(mg90s.translate((CL_U, CL_V + CL_R, CL_SERVO_TOP)))), DARK, gc)
    # corner drives: the steering arm carries the head, the second arm joins it at the wrist
    for n, s, cr, o, a, e in (("steering", 1, crank_r, A, k["rc"], E), ("second", -1, crank_f, B, k["fc"], F)):
        m = (lambda p: p) if s == 1 else (lambda p: p.mirror("XZ")); gd = f"{side} {n} drive"
        printed(f"{side} {n} drive bracket", arm(m(pod)), BLUE, gd); printed(f"{side} {n} shoulder bridge", arm(m(bridge)), BLUE, gd)
        printed(f"{side} {n} bridge pin", arm(m(P.lock_pin(15).rotate((0, 0, 0), (0, 1, 0), 90).translate((P.COL_X - 14 - 3, SHY, SHELF_Z - P.TEN / 2)))), GREY, gd)
        printed(f"{side} {n} bracket wedge", arm(m(wedge)), GREEN, gd)
        for i, (y, turned) in enumerate(zip(P.STAPLE_Y, (0, 180))):
            printed(f"{side} {n} motor staple {i + 1}", arm(m(P.staple().rotate(*Z, turned).translate((-SHX, y, 0)))), GREEN, gd)
            printed(f"{side} {n} staple pin {i + 1}", arm(m(P.staple_pin().rotate((0, 0, 0), (0, 1, 0), -90).translate((-SHX + ST_IN + ST_LEG + 3.2, y, P.ST_Z)))), GREY, gd)
        bought(f"{side} {n} MG995", arm(m(mg995)), DARK, gd); bought(f"{side} {n} horn", arm(Q.horn(), a, o), METAL, gd)
        bought(f"{side} {n} shoulder bearing", arm(ebrg, 0, (*o, TOP_BRG)), METAL, gd)
        bought(f"{side} {n} angle sensor AS5600", arm(m(Q.angle_sensor())), (.10, .35, .75), gd)
        bought(f"{side} {n} sensor magnet", arm(Q.magnet(), 0, (*o, 0)), METAL, g)
        for sg in (-1, 1): printed(f"{side} {n} sensor pin {'ab'[sg > 0]}", arm(m(P.lock_pin(P.SEN_TOP - P.SEN_PB + 1.5, THIN_D).rotate((0, 0, 0), (1, 0, 0), 180).translate((-SHX + P.SEN_PIN_X, SHY + sg * P.SEN_PIN_Y, P.SEN_TOP + 3)))), GREY, gd)
        printed(f"{side} {n} crank", arm(cr, a, o), ORANGE, g)
        add_part(f"{side} {n} elbow screw", t(Screw("ISO 4762", "M8x45", at=spot(e, Z0 + 8.2), direction="+Z")), group=g)
        z, h = (BEAM_Z, BEAM_H) if s == 1 else (BEAM_Z + .5, BEAM_H - 1)
        for i, zz in enumerate((z, z + h - EB_H)): bought(f"{side} {n} elbow bearing {i + 1}", arm(ebrg, 0, (*e, zz)), METAL, g)
        add_part(f"{side} {n} elbow nut", t(Nut("ISO 4032", "M8", at=spot(e, z + h), direction="-Z")), group=g)
    printed(f"{side} steering follower", arm(rear, k["rf"], E), ORANGE, g); printed(f"{side} second follower", arm(front, k["ff"], F), ORANGE, g)
    for i, zz in enumerate((BEAM_Z + .5, BEAM_Z + BEAM_H - .5 - BRG_H)): bought(f"{side} wrist bearing {i + 1}", arm(brg, 0, (*M, zz)), METAL, g)
    # probe head
    gh = f"{side} head"; hp = lambda p, dz=0: arm(p, k["nose"], (*tip, dz)); no = math.radians(k["nose"])
    inhead = lambda q: (tip[0] + q[0] * math.cos(no) - q[1] * math.sin(no), tip[1] + q[0] * math.sin(no) + q[1] * math.cos(no))
    printed(f"{side} head frame", hp(head), BLUE, gh); printed(f"{side} wrist cap", hp(cap), BLUE, gh)
    printed(f"{side} slider", hp(slider, -down), GREEN, gh)
    lift = min(PR_TRAVEL, max(0.0, down - TIP_UP))      # the needle is on the board: its receptacle floats up
    printed(f"{side} probe collar", hp(P.probe_collar(), -down + lift), ORANGE, gh)
    printed(f"{side} probe flag", hp(P.probe_flag(), -down + lift), ORANGE, gh)
    bought(f"{side} touch sensor ITR9608", hp(Q.slot_sensor(), -down), DARK, gh); printed(f"{side} lift pinion", hp(P.lift_pinion(down)), ORANGE, gh)
    bought(f"{side} lift horn", hp(Q.lift_horn(down)), METAL, gh)
    bought(f"{side} lift MG90S", hp(Q.lift_servo()), DARK, gh); bought(f"{side} spring probe", hp(Q.probe(), -down + min(PR_TRAVEL, max(0.0, down - TIP_UP))), GOLD, gh)
    printed(f"{side} head pin", hp(P.lock_pin(33).rotate((0, 0, 0), (1, 0, 0), 180).translate((-NOSE - P.TAIL_PIN, 0, CAP_Z + CAP_T + 3))), GREY, gh)
    sc = [("wrist", "M5x40", "M5", P.W)]
    for n, size, nut, q in sc:
        add_part(f"{side} {n} screw", t(Screw("ISO 4762", size, at=spot(inhead(q), CAP_Z + CAP_T))), group=gh)
        add_part(f"{side} {n} nut", t(Nut("ISO 4032", nut, at=spot(inhead(q), HEAD_Z), direction="+Z")), group=gh)
# controller on the front wall
printed("ESP32 tray", P.to_wall(P.esp_tray()), BLUE, "Controller"); printed("ESP32 clip", P.to_wall(P.esp_clip()), GREEN, "Controller")
printed("ESP32 clip pin", P.to_wall(P.lock_pin(14, THIN_D).rotate((0, 0, 0), (0, 1, 0), -90).translate((P.ESP_E + 4 + 3, *P.ESP_PIN))), GREY, "Controller")
bought("ESP32 DevKit V1", P.to_wall(Q.esp32()), DARK, "Controller")
# name plate on the front wall
plate_only, letters = P.name_plate(split=True)            # one printed piece, shown in two colours
printed("Name plate", plate_only, BLUE, "Name plate"); add_part("Name plate letters", letters, color=(.96, .96, .96), group="Name plate")
# the board, coloured by the probe that tests each half
rect = P.box(-BW / 2, BW / 2, -BH / 2, BH / 2, SEAT_Z, SEAT_Z + BOARD_T)
for name, pts, col in (("Board half of the left probe", [(-400, -400), (400, -400), (-400, 400)], (.05, .42, .25)), ("Board half of the right probe", [(400, 400), (-400, 400), (400, -400)], (.10, .55, .62))):
    add_part(name, rect.intersect(cq.Workplane("XY", origin=(0, 0, 0)).polyline(pts).close().extrude(200)), color=col, alpha=1, role="reference", group="Board")
