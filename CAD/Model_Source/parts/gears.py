"""Module 1, 20 degree rack and pinion. Rack: teeth to +Y, pitch line Y = 0, tooth gap at X = 0.
Gear centred at the origin, one tooth pointing to -Y. Rack moved by +d: gear turned by +d / r.
For old printers: teeth 0.15 mm shorter and gaps 0.05 mm deeper than usual, and each tooth PLAY thinner."""
import math
import cadquery as cq
A = math.radians(20); ADD, DED, PLAY = 0.85, 1.3, 0.25
def gear_points(n, play=PLAY, add=ADD):
    r = n / 2; base = r * math.cos(A); root = r - DED; tip = r + add; inv = math.tan(A) - A; half = math.pi / (2 * n) - play / (2 * r); low = max(root, base)
    def w(q): a = math.acos(min(1, base / q)); return half + inv - (math.tan(a) - a)
    rr = ([root] if root < base else []) + [low + (tip - low) * k / 6 for k in range(7)]; pts = []
    for i in range(n):
        c = -math.pi / 2 + i * math.tau / n
        pts += [(q * math.cos(c - w(q)), q * math.sin(c - w(q))) for q in rr] + [(q * math.cos(c + w(q)), q * math.sin(c + w(q))) for q in reversed(rr)]
    return pts
def rack_points(x0, x1, back, play=PLAY):
    """Teeth that fit completely between x0 and x1, back face at Y = back."""
    p = math.pi; pts = [(x0, back), (x1, back), (x1, -DED)]; t = math.tan(A)
    ks = [k for k in range(-60, 60) if (k + .5) * p - 1.3 > x0 and (k + .5) * p + 1.3 < x1]
    for k in reversed(ks):
        for s, h in ((1, -DED), (1, ADD), (-1, ADD), (-1, -DED)): pts.append(((k + .5) * p + s * (p / 4 - h * t - play / 2), h))
    return pts + [(x0, -DED)]
