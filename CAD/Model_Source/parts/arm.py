"""Positions of one arm in its design frame: arm on the left, probe in the half y >= x, nose towards -45 degrees.
The left arm of the machine is this arm mirrored in Y (probe in the bottom left half),
the right arm is the left one turned 180 degrees (top right half)."""
import math
from .params import SHX, SHY, L1, L2, NOSE, PSI
_D = math.sqrt(L2**2 + NOSE**2 + 2 * L2 * NOSE * math.cos(PSI)); _B = math.atan2(NOSE * math.sin(PSI), L2 + NOSE * math.cos(PSI))
def _meet(p, r, q, s, side):
    dx, dy = q[0] - p[0], q[1] - p[1]; d = math.hypot(dx, dy); a = (r * r - s * s + d * d) / (2 * d); h2 = r * r - a * a
    if h2 <= 0: raise ValueError("Probe position is out of reach")
    h = side * math.sqrt(h2); return (p[0] + (a * dx - h * dy) / d, p[1] + (a * dy + h * dx) / d)
def solve(x, y):
    A, B = (-SHX, SHY), (-SHX, -SHY)
    E = _meet(A, L1, (x, y), _D, 1); f = math.atan2(y - E[1], x - E[0]) - _B
    M = (E[0] + L2 * math.cos(f), E[1] + L2 * math.sin(f)); F = _meet(B, L1, M, L2, -1)
    ang = lambda p, q: math.degrees(math.atan2(q[1] - p[1], q[0] - p[0]))
    return dict(E=E, F=F, M=M, rc=ang(A, E), fc=ang(B, F), rf=math.degrees(f), ff=ang(F, M), nose=math.degrees(f + PSI))
