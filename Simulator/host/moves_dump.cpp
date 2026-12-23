// prints what the firmware's own planner says for random places, for the fast copy in moves.mjs to be compared with
#include "Arduino.h"
#include "v2_tester/arm_math.h"
#include "plan_seed.h"
static uint32_t s0 = SEED * 2654435761u | 1;
static float rnd() { s0 ^= s0 << 13; s0 ^= s0 >> 17; s0 ^= s0 << 5; return (s0 % 1000003) / 1000003.0f; }
int main() {
  for (int k = 0; k < N; k++) {
    Pt a = { rnd() * 156 - 78, rnd() * 156 - 78 }, b = { rnd() * 156 - 78, rnd() * 156 - 78 }, c = { rnd() * 156 - 78, rnd() * 156 - 78 }, d = { rnd() * 156 - 78, rnd() * 156 - 78 };
    if (k % 3 && fromLine(a) < 0) a = flip(a); if (k % 3 && fromLine(flip(b)) < 0) b = flip(b); if (fromLine(c) < 0) c = flip(c); if (fromLine(flip(d)) < 0) d = flip(d);
    if (k % 4 == 1) b = { a.x + rnd() * 50 - 10, a.y + rnd() * 50 - 10 };
    Leg g[3]; int n = planMove(a, b, c, d, g); float j[2]; bool r = armJoints(a, j);
    printf("%d %d %d %d %d %d %d %d %d %d %d %ld\n", (int)lroundf(a.x * 1000), (int)lroundf(a.y * 1000), (int)lroundf(b.x * 1000), (int)lroundf(b.y * 1000), (int)lroundf(c.x * 1000), (int)lroundf(c.y * 1000), (int)lroundf(d.x * 1000), (int)lroundf(d.y * 1000), n, tipsSafe(a, b), canStart(a, b), lroundf(spare(a, b) * 1000));
  }
  fflush(stdout); return 0;
}
