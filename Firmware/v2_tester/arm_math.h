// Arm maths of the 300 mm tester (V2). No Arduino code in here, so it can also be tested on a PC.
// Millimetres, origin = centre of the board, x to the right, y away from you, seen from above.
// The left probe tests the half X + Y <= 0, the right probe the half X + Y >= 0.
// The right arm is the left arm turned half a turn: use (-x, -y) for it and everything else is the same.
#pragma once
#include <math.h>

struct Pt { float x, y; };

// From the 3D model. Change these only together with the model.
const float SHX = 246, SHY = 54;   // motor shafts of the left arm: (-246, -54) steering, (-246, 54) second
const float LEN1 = 120, LEN2 = 196, NOSE = 48;   // crank, long arm, wrist to probe tip
const float REACH = 75;
const Pt PARK = { -45, -45 };      // left arm; the right arm parks at (45, 45)

// Distances that keep the two probe heads apart
const float TIP_GAP = 22, LINE_GAP = 4, FAR_GAP = 40;   // with the touch sensor hood on each head (checked in the simulator with the 3D model)

const float DEG = 57.2957795f;

inline Pt flip(Pt p) { return { -p.x, -p.y }; }
inline float dist(Pt a, Pt b) { return hypotf(a.x - b.x, a.y - b.y); }

// Where two circles meet. side picks one of the two points.
inline bool meet(Pt p, float r, Pt q, float s, float side, Pt &out) {
  float dx = q.x - p.x, dy = q.y - p.y, d = hypotf(dx, dy);
  if (d < 1) return false;
  float a = (r * r - s * s + d * d) / (2 * d), h2 = r * r - a * a;
  if (h2 <= 0) return false;
  float h = side * sqrtf(h2);
  out = { p.x + (a * dx - h * dy) / d, p.y + (a * dy + h * dx) / d };
  return true;
}

// Crank angles in degrees for a tip position of the left arm: j[0] steering, j[1] second. Anticlockwise is positive.
inline bool armJoints(Pt t, float j[2]) {
  const Pt A = { -SHX, -SHY }, B = { -SHX, SHY };
  Pt e, f;
  if (!meet(A, LEN1, t, LEN2 + NOSE, -1, e)) return false;   // long arm, wrist and tip are one straight line
  float k = LEN2 / (LEN2 + NOSE);
  Pt m = { e.x + (t.x - e.x) * k, e.y + (t.y - e.y) * k };
  if (!meet(B, LEN1, m, LEN2, 1, f)) return false;
  j[0] = atan2f(e.y - A.y, e.x - A.x) * DEG;
  j[1] = atan2f(f.y - B.y, f.x - B.x) * DEG;
  return true;
}

// The other way: tip of a left arm from its crank angles (degrees), as measured by the angle sensors. false = not possible
inline bool armTip(const float j[2], Pt &t) {
  const Pt A = { -SHX, -SHY }, B = { -SHX, SHY };
  Pt e = { A.x + LEN1 * cosf(j[0] / DEG), A.y + LEN1 * sinf(j[0] / DEG) }, f = { B.x + LEN1 * cosf(j[1] / DEG), B.y + LEN1 * sinf(j[1] / DEG) }, m, m2;
  if (!meet(e, LEN2, f, LEN2, 1, m) || !meet(e, LEN2, f, LEN2, -1, m2)) return false;
  if (m2.x > m.x) m = m2;   // the wrist is on the board side
  float k = (LEN2 + NOSE) / LEN2;
  t = { e.x + (m.x - e.x) * k, e.y + (m.y - e.y) * k };
  return true;
}
inline float wrapDeg(float a) { while (a > 180) a -= 360; while (a <= -180) a += 360; return a; }

// Distance of a left tip from the diagonal, positive inside its own half
inline float fromLine(Pt left) { return -(left.x + left.y) / sqrtf(2); }

inline bool inReach(Pt left) { return fabsf(left.x) <= REACH + 0.01f && fabsf(left.y) <= REACH + 0.01f && fromLine(left) >= -0.01f; }

// l, r: real positions on the board
inline bool tipsSafe(Pt l, Pt r) {
  float d = dist(l, r), line = fminf(fromLine(l), fromLine(flip(r)));
  return d >= FAR_GAP || (d >= TIP_GAP && line >= LINE_GAP);
}

// Both tips on straight lines, checked every half millimetre
inline bool pathSafe(Pt l0, Pt r0, Pt l1, Pt r1) {
  int n = (int)(fmaxf(dist(l0, l1), dist(r0, r1)) * 2) + 1;
  for (int i = 0; i <= n; i++) {
    float u = (float)i / n;
    if (!tipsSafe({ l0.x + (l1.x - l0.x) * u, l0.y + (l1.y - l0.y) * u }, { r0.x + (r1.x - r0.x) * u, r0.y + (r1.y - r0.y) * u })) return false;
  }
  return true;
}

struct Leg { Pt l, r; };

// A safe way from (l0, r0) to (l1, r1): direct, or one arm goes to its parking place while the other moves. 0 = none.
inline int planMove(Pt l0, Pt r0, Pt l1, Pt r1, Leg out[3]) {
  if (pathSafe(l0, r0, l1, r1)) { out[0] = { l1, r1 }; return 1; }
  const Pt pl = PARK, pr = flip(PARK);
  Leg a[3] = { { pl, r0 }, { pl, r1 }, { l1, r1 } }, b[3] = { { l0, pr }, { l1, pr }, { l1, r1 } };
  for (Leg *w : { a, b }) {
    if (pathSafe(l0, r0, w[0].l, w[0].r) && pathSafe(w[0].l, w[0].r, w[1].l, w[1].r) && pathSafe(w[1].l, w[1].r, w[2].l, w[2].r)) {
      for (int i = 0; i < 3; i++) out[i] = w[i];
      return 3;
    }
  }
  return 0;
}

// The four clamp pads hold the board with a 1.5 mm lip over its edge, each 26 mm wide (from the 3D model).
// A needle there comes down on plastic. w, h: the board as it lies in the clamp, 0 = not known.
const float LIP_IN = 2.5f;   // lip plus how far a tip can be off
inline bool underLip(Pt p, float w, float h) {
  if (w <= 0 || h <= 0) return false;
  auto along = [](float v, float lo, float hi) { return v >= lo - 1 && v <= hi + 1; };
  return (p.y <= -h / 2 + LIP_IN && along(p.x, -30, -4)) || (p.y >= h / 2 - LIP_IN && along(p.x, 4, 30)) ||
         (p.x <= -w / 2 + LIP_IN && along(p.y, -30, -4)) || (p.x >= w / 2 - LIP_IN && along(p.y, 4, 30));
}

// Chooses the probe for each pad. nullptr = fine, otherwise the reason why this pair cannot be tested.
inline const char *choosePads(Pt a, Pt b, Pt &l, Pt &r, float w = 0, float h = 0) {
  bool straight = fromLine(a) >= 0 && fromLine(flip(b)) >= 0, crossed = fromLine(b) >= 0 && fromLine(flip(a)) >= 0;
  if (!straight && !crossed) return "both pads are in the same half: turn the board a quarter turn";
  l = straight ? a : b;
  r = straight ? b : a;
  if (!inReach(l) || !inReach(flip(r))) return "a pad is too close to the board edge";
  if (underLip(a, w, h) || underLip(b, w, h)) return "a pad is under the lip of a clamp pad: turn the board a quarter turn";
  if (!tipsSafe(l, r)) return "the pads are too close together for two probe heads";
  return nullptr;
}

// Motor pulse = a + b * crank angle, from the crosses saved so far (pulse in microseconds).
// One cross sets the offset, crosses far enough apart also set the slope. err = worst miss in degrees.
inline bool fitMotor(int n, const float *angle, const float *us, float usual, float &a, float &b, float &err) {
  if (n < 1) return false;
  float ma = 0, mu = 0, lo = angle[0], hi = angle[0];
  for (int i = 0; i < n; i++) { ma += angle[i] / n; mu += us[i] / n; lo = fminf(lo, angle[i]); hi = fmaxf(hi, angle[i]); }
  b = usual;
  if (n >= 3 && hi - lo >= 25) {
    float xy = 0, xx = 0;
    for (int i = 0; i < n; i++) { xy += (angle[i] - ma) * (us[i] - mu); xx += (angle[i] - ma) * (angle[i] - ma); }
    b = xy / xx;
  }
  a = mu - b * ma;
  err = 0;
  if (fabsf(b) > 1) for (int i = 0; i < n; i++) err = fmaxf(err, fabsf((us[i] - a) / b - angle[i]));
  return b / usual > 0.6f && b / usual < 1.5f;   // anything else is a wrong cross or a wrong direction
}

// Clamp: distance of one pad's slide from the middle of its way, for the board's size along that pad's axis and an extra opening
const float CLAMP_R = 20, CLAMP_MAX = 23;   // gear radius, largest distance from the middle (the way is -18.5 .. +16.5, plus trim)
inline float clampShift(float size, float open) {
  const float mid = (100 / 2 + 8 + 160 / 2 + 3 + 8) / 2.0f;   // the model's (U0 + U1) / 2: middle of the slide key's way
  return size / 2 + open + (size < 100 ? 28 : 8) - mid;      // small pads below 100 mm, large pads from 100 mm
}
