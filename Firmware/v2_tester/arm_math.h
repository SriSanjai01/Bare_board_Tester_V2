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

// Distances that keep the two arms apart. LINE_GAP: both tips on the middle line, in the middle of the board. Towards the ends of that line
// the arms lie side by side and need more: + (distance from the middle)^2 / LINE_BEND. Away from the line they need less, evenly down to
// TIP_GAP, where the two tips together are DEEP away from it.
// Air left between the arms (Simulator: border, worst): about 5 mm with exact arms, 3 mm on 960 random machines from an old printer, and
// still 2 mm if every printing error of both arms adds up the wrong way.
const float TIP_GAP = 24.5f, LINE_GAP = 35, LINE_BEND = 480, DEEP = 13.5f;

// The crosses on the printed sheet (cross_sheet.pdf), for the left arm. The right arm has the same ones, turned half a turn.
const int CROSSES = 5;
const Pt CROSS[CROSSES] = { { -45, -45 }, { -70, -70 }, { -70, 60 }, { 60, -70 }, { -20, -20 } };

const float DEG = 57.2957795f;

// The sizes of one arm, seen as a left arm: motor shafts, both cranks, both long arms, wrist to tip. A printed arm is never
// exactly like the drawing: fitArm below works out its real sizes from the crosses.
struct Arm { float ax = -SHX, ay = -SHY, bx = -SHX, by = SHY, ra = LEN1, rb = LEN1, la = LEN2, lb = LEN2, nose = NOSE; };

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
inline bool armJoints(Pt t, float j[2], const Arm &g = Arm()) {
  const Pt A = { g.ax, g.ay }, B = { g.bx, g.by };
  Pt e, f;
  if (!meet(A, g.ra, t, g.la + g.nose, -1, e)) return false;   // long arm, wrist and tip are one straight line
  float k = g.la / (g.la + g.nose);
  Pt m = { e.x + (t.x - e.x) * k, e.y + (t.y - e.y) * k };
  if (!meet(B, g.rb, m, g.lb, 1, f)) return false;
  j[0] = atan2f(e.y - A.y, e.x - A.x) * DEG;
  j[1] = atan2f(f.y - B.y, f.x - B.x) * DEG;
  return true;
}

// The other way: tip of a left arm from its crank angles (degrees), as measured by the angle sensors. false = not possible
inline bool armTip(const float j[2], Pt &t, const Arm &g = Arm()) {
  Pt e = { g.ax + g.ra * cosf(j[0] / DEG), g.ay + g.ra * sinf(j[0] / DEG) }, f = { g.bx + g.rb * cosf(j[1] / DEG), g.by + g.rb * sinf(j[1] / DEG) }, m, m2;
  if (!meet(e, g.la, f, g.lb, 1, m) || !meet(e, g.la, f, g.lb, -1, m2)) return false;
  if (m2.x > m.x) m = m2;   // the wrist is on the board side
  float k = (g.la + g.nose) / g.la;
  t = { e.x + (m.x - e.x) * k, e.y + (m.y - e.y) * k };
  return true;
}
inline float wrapDeg(float a) { while (a > 180) a -= 360; while (a <= -180) a += 360; return a; }

// Distance of a left tip from the diagonal, positive inside its own half
inline float fromLine(Pt left) { return -(left.x + left.y) / sqrtf(2); }

inline bool inReach(Pt left) { return fabsf(left.x) <= REACH + 0.01f && fabsf(left.y) <= REACH + 0.01f && fromLine(left) >= -0.01f; }

// l, r: real positions on the board. How many mm more apart they are than they have to be, below 0 = too close
inline float spare(Pt l, Pt r) {
  float out = fmaxf(fabsf(l.x - l.y), fabsf(r.x - r.y)) / sqrtf(2);   // along the middle line, 0 = middle of the board
  float deep = fromLine(l) + fromLine(flip(r));                        // how far the two tips are away from that line, together
  return dist(l, r) - TIP_GAP - (LINE_GAP + out * out / LINE_BEND - TIP_GAP) * fmaxf(0, 1 - deep / DEEP);
}
inline bool tipsSafe(Pt l, Pt r) { return spare(l, r) >= 0; }

// Arms that were let go (power cut, emergency stop) may be found a little closer than that. They may still move apart.
const float CLOSE_BY = 3;

// Both tips on straight lines, checked every half millimetre. A way that starts too close must never get closer.
inline bool pathSafe(Pt l0, Pt r0, Pt l1, Pt r1) {
  int n = (int)(fmaxf(dist(l0, l1), dist(r0, r1)) * 2) + 1;
  float need = fminf(0, spare(l0, r0));
  if (need < -CLOSE_BY) return false;
  for (int i = 0; i <= n; i++) {
    float u = (float)i / n;
    float s = spare({ l0.x + (l1.x - l0.x) * u, l0.y + (l1.y - l0.y) * u }, { r0.x + (r1.x - r0.x) * u, r0.y + (r1.y - r0.y) * u });
    if (s < need - 0.001f) return false;
    need = fminf(0, fmaxf(need, s));
  }
  return spare(l1, r1) >= 0;
}

struct Leg { Pt l, r; };

// The same place, pulled straight back from the middle line. Two places pulled back like this are always at least TIP_GAP apart.
inline Pt pulledBack(Pt l) {
  float t = fmaxf(0, TIP_GAP / 2 + 0.2f - fromLine(l)) / sqrtf(2);
  return { fmaxf(l.x - t, -REACH), fmaxf(l.y - t, -REACH) };
}

// A safe way from (l0, r0) to (l1, r1): direct, or one arm goes to its parking place while the other moves, or both pull back,
// go across and come in again. 0 = none.
inline int planMove(Pt l0, Pt r0, Pt l1, Pt r1, Leg out[3]) {
  if (pathSafe(l0, r0, l1, r1)) { out[0] = { l1, r1 }; return 1; }
  const Pt pl = PARK, pr = flip(PARK);
  Leg a[3] = { { pl, r0 }, { pl, r1 }, { l1, r1 } }, b[3] = { { l0, pr }, { l1, pr }, { l1, r1 } },
      c[3] = { { pulledBack(l0), flip(pulledBack(flip(r0))) }, { pulledBack(l1), flip(pulledBack(flip(r1))) }, { l1, r1 } };
  for (Leg *w : { a, b, c }) {
    if (pathSafe(l0, r0, w[0].l, w[0].r) && pathSafe(w[0].l, w[0].r, w[1].l, w[1].r) && pathSafe(w[1].l, w[1].r, w[2].l, w[2].r)) {
      for (int i = 0; i < 3; i++) out[i] = w[i];
      return 3;
    }
  }
  return 0;
}

// May the arms be switched on where they stand? Each has to be in its own half and needs a safe way to its parking place.
inline bool canStart(Pt l, Pt r) {
  Leg way[3];
  return fromLine(l) >= -CLOSE_BY && fromLine(flip(r)) >= -CLOSE_BY && planMove(l, r, PARK, flip(PARK), way) > 0;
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

// The real sizes of one arm and the zeros of its two angle sensors, from n crosses: at = where they are, read = the sensors'
// angles with the tip above them (degrees), zero = what has to be added to these angles. Five crosses alone cannot tell every
// size apart, so each size stays as close to the drawing as the crosses allow (least squares, Gauss-Newton).
// Returns how well everything fits: the usual miss at a cross in mm, sizes far from the drawing count as misses too.
// worst = the cross that fits worst. -1 = no result, then g is the drawing again.
inline float fitArm(int n, const Pt *at, const float (*read)[2], float zero[2], Arm &g, int &worst) {
  const int N = 11;                                   // 2 zeros and 9 sizes
  const float EYE = 0.15f, SIZE = 0.3f, H = 0.02f;    // mm: how exactly a cross is set by eye, how far off a printed size usually is, step for the slopes
  float q[N] = { 0 };
  auto arm = [](const float *q) {
    Arm a;
    float *size[] = { &a.ax, &a.ay, &a.bx, &a.by, &a.ra, &a.rb, &a.la, &a.lb, &a.nose };
    for (int i = 0; i < N - 2; i++) *size[i] += q[i + 2];
    return a;
  };
  auto miss = [&](const float *q, int i, Pt &d) {     // from the cross to where these sizes put the tip
    const float j[2] = { read[i][0] + q[0], read[i][1] + q[1] };
    if (!armTip(j, d, arm(q))) return false;
    d = { d.x - at[i].x, d.y - at[i].y };
    return true;
  };
  g = Arm();
  zero[0] = zero[1] = 0;
  worst = 0;
  for (int turn = 0; turn < 6; turn++) {
    float M[N][N + 1] = { { 0 } };
    for (int k = 2; k < N; k++) { M[k][k] = 1 / (SIZE * SIZE); M[k][N] = -q[k] / (SIZE * SIZE); }
    for (int i = 0; i < n; i++) {
      Pt d, e;
      float J[N][2];
      if (!miss(q, i, d)) return -1;
      for (int k = 0; k < N; k++) {
        const float keep = q[k];
        q[k] += H;
        bool ok = miss(q, i, e);
        q[k] = keep;
        if (!ok) return -1;
        J[k][0] = (e.x - d.x) / H;
        J[k][1] = (e.y - d.y) / H;
      }
      for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) M[r][c] += (J[r][0] * J[c][0] + J[r][1] * J[c][1]) / (EYE * EYE);
        M[r][N] -= (J[r][0] * d.x + J[r][1] * d.y) / (EYE * EYE);
      }
    }
    for (int k = 0; k < N; k++) {                     // solve it
      if (!(M[k][k] > 1e-6f)) return -1;
      for (int r = k + 1; r < N; r++) {
        const float f = M[r][k] / M[k][k];
        for (int c = k; c <= N; c++) M[r][c] -= f * M[k][c];
      }
    }
    for (int k = N - 1; k >= 0; k--) {
      for (int c = k + 1; c < N; c++) M[k][N] -= M[k][c] * M[c][N];
      M[k][N] /= M[k][k];
      q[k] += M[k][N];
    }
  }
  float sum = 0, most = -1;
  for (int k = 2; k < N; k++) sum += q[k] * q[k] / (SIZE * SIZE);
  for (int i = 0; i < n; i++) {
    Pt d;
    if (!miss(q, i, d)) return -1;
    const float m = d.x * d.x + d.y * d.y;
    sum += m / (EYE * EYE);
    if (m > most) { most = m; worst = i; }
  }
  if (!(sum < 1e6f)) return -1;
  g = arm(q);
  zero[0] = q[0];
  zero[1] = q[1];
  return EYE * sqrtf(sum / (2 * n));
}

// Clamp: distance of one pad's slide from the middle of its way, for the board's size along that pad's axis and an extra opening
const float CLAMP_R = 20, CLAMP_MAX = 23;   // gear radius, largest distance from the middle (the way is -18.5 .. +16.5, plus trim)
inline float clampShift(float size, float open) {
  const float mid = (100 / 2 + 8 + 160 / 2 + 3 + 8) / 2.0f;   // the model's (U0 + U1) / 2: middle of the slide key's way
  return size / 2 + open + (size < 60 ? 48 : size < 100 ? 28 : 8) - mid;   // extra small pads below 60 mm, small ones below 100 mm, large ones from 100 mm
}
// Boards the clamp can hold. One side may be narrower than 40 mm if the other one is long: else the pads of a corner would meet.
inline bool clampHolds(float w, float h) { return fmaxf(w, h) <= 160 && fminf(w, h) >= 20 && (fminf(w, h) >= 40 || w + h > 99.95f); }
