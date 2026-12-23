"""One test: clamp with four pads, move both probes inside their own halves, touch, return."""
import math
import cadquery as cq
from soma.anim import Animation
from parts.params import *
from parts.arm import solve
from model import LX, LY, RX, RY, BW, BH
L = cq.Location
a = Animation("One board test")
BODY = {"sc": ["steering crank", "steering elbow screw", "steering horn", "steering sensor magnet"], "cc": ["second crank", "second elbow screw", "second horn", "second sensor magnet"],
        "sf": ["steering follower", "steering elbow nut", "steering elbow bearing 1", "steering elbow bearing 2", "head frame", "wrist cap", "lift MG90S", "wrist screw", "wrist nut", "head pin"],
        "cf": ["second follower", "second elbow nut", "second elbow bearing 1", "second elbow bearing 2", "wrist bearing 1", "wrist bearing 2"],
        "sl": ["slider", "spring probe", "probe collar", "probe flag", "touch sensor ITR9608"], "pi": ["lift pinion", "lift horn"]}
J = {(s, b): a.part([f"{s} {n}" for n in names]) for s in ("Left", "Right") for b, names in BODY.items()}
Z = cq.Vector(0, 0, 1)
def frames(x, y):
    """World frames of the left arm bodies for the tip (x, y): the design frame mirrored in Y."""
    k = solve(x, -y); f = lambda o, d: L(cq.Vector(o[0], -o[1], 0), Z, -d)
    return dict(sc=f((-SHX, SHY), k["rc"]), cc=f((-SHX, -SHY), k["fc"]), sf=f(k["E"], k["rf"]), cf=f(k["F"], k["ff"]), h=f((x, -y), k["nose"]))
HALF_TURN = L(cq.Vector(), Z, 180)
home = {"Left": (LX, LY), "Right": (-RX, -RY)}; ref = {s: frames(*p) for s, p in home.items()}
def acts(s, p, down):
    n = frames(*p); w = (lambda l: l) if s == "Left" else (lambda l: HALF_TURN * l * HALF_TURN); out = []
    for b in ("sc", "cc", "sf", "cf"): out.append(J[s, b].to(w(n[b] * ref[s][b].inverse)))
    h = n["h"] * ref[s]["h"].inverse; out.append(J[s, "sl"].to(w(L(cq.Vector(0, 0, -down)) * h)))
    c = cq.Vector(PIN_X, 0, PIN_Z); spin = L(c) * L(cq.Vector(), cq.Vector(0, 1, 0), math.degrees(down / LIFT_R)) * L(-c)
    out.append(J[s, "pi"].to(w(n["h"] * spin * ref[s]["h"].inverse)))
    return out
pos = dict(home)
def move(goal, n, t):
    start = dict(pos)
    for i in range(1, n + 1):
        u = i / n; u = u * u * (3 - 2 * u); p = {s: tuple(start[s][j] + (goal[s][j] - start[s][j]) * u for j in (0, 1)) for s in pos}
        a.play(*acts("Left", p["Left"], 0), *acts("Right", p["Right"], 0), run_time=t / n, ease="linear")
    pos.update(goal)
def dip(d, t=.7):
    for i in range(1, 4): a.play(*acts("Left", pos["Left"], d[0] + (d[1] - d[0]) * i / 3), *acts("Right", pos["Right"], d[0] + (d[1] - d[0]) * i / 3), run_time=t / 3, ease="linear")
clamp = []
for s, sg in (("Left", -1), ("Right", 1)):
    for ax, size, way, turn in (("side", BW, (1, 0, 0), 1), ("front", BH, (0, 1, 0), -1)):   # the front drive is the mirror image: its gear turns the other way
        j = a.slider([f"{s} {ax} {'small' if size < B_MID else 'large'} pad", f"{s} {ax} clamp rack", f"{s} {ax} pad pin"], tuple(sg * c for c in way))
        u, v = CL_U, D_K + CL_V + CL_R; q = (sg * u, sg * v) if ax == "side" else (sg * v, sg * u)
        clamp.append((j, a.hinge([f"{s} {ax} clamp pinion", f"{s} {ax} clamp horn"], (*q, 0), (*q, 1)), turn))
def grip(d, t): a.play(*[j.to(d) for j, _, _ in clamp], *[h.to(k * math.degrees(d / CL_R)) for _, h, k in clamp], run_time=t, ease="linear")
a.camera.set(view=(0.5, -1, 1.1), zoom=1.25)
a.caption("All four pads open"); grip(OPEN_MAX, .8)
a.caption("They close and push the board to the middle"); grip(0, .8)
# right arm positions are written in the left arm's frame: (-x, -y)
for text, l, r in (("Each probe moves only over its own half of the board", (-58, 25), (-50, -8)), ("Next pair of points", (-10, -40), (5, -42))):
    a.caption(text); move({"Left": l, "Right": r}, 12, 1.6); a.caption("Both probes go down and touch"); dip((0, 10.0)); a.wait(.4); dip((10.0, 0))
a.caption("Back to the start"); move(home, 12, 1.4); a.wait(.5)
