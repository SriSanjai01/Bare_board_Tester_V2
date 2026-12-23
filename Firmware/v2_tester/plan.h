// Makes the test list from the pads of the board. No Arduino code in here.
//   OPEN test:  two pads of the same net must be connected. Enough pairs are tested to tie the whole net together.
//   SHORT test: two pads of different nets must not be connected. One pair is tested for each two nets.
#pragma once
#include <vector>
#include "arm_math.h"

struct Pad { Pt p; int net; };   // position from the centre of the board, as it lies in the clamp
struct Test { uint16_t a, b; bool expectConnected, connected; uint8_t result; const char *reason; };   // a, b: numbers of the pads
enum { TEST_WAITING, TEST_GOOD, TEST_BAD, TEST_SKIPPED };

struct Plan { int opens, shorts, opensLeft, shortsLeft; };   // left = cannot be reached in this or an earlier position

inline Pt quarterTurn(Pt p) { return { -p.y, p.x }; }   // to the left, seen from above
// slack: also with the board lying turned that far (radians) to either side. off: also with it lying that far (mm) off the middle.
inline bool canTest(Pt a, Pt b, float w, float h, float slack = 0, float off = 0) {
  Pt l, r;
  if (choosePads(a, b, l, r, w, h)) return false;
  if (slack <= 0 && off <= 0) return true;
  const float c = slack > 0 ? cosf(slack) : 1, s = slack > 0 ? sinf(slack) : 0;
  for (int k = 0; k < (slack > 0 ? 4 : 2); k++) {   // off the middle: the two ways straight across the middle line are the worst ones
    const float t = k & 2 ? -s : s, o = k & 1 ? -off : off;
    auto lying = [&](Pt p) { return Pt{ p.x * c - p.y * t + o, p.x * t + p.y * c + o }; };
    if (choosePads(lying(a), lying(b), l, r, w, h)) return false;
  }
  return true;
}

// w, h: the board as drawn. pads: not turned. turn = 0: board as drawn, 1: the board was turned a quarter turn, only what is still missing is tested.
// nearMm: short tests only for nets that come this close to each other, 0 = all nets. false = more than maxTests.
// slack, off: a board without straight sides can lie turned up to this angle, and any board this far off the middle: pairs that can be
// tested anyhow are taken first, so fewer are skipped.
inline bool makePlan(const std::vector<Pad> &pads, int turn, float w, float h, float nearMm, size_t maxTests, std::vector<Test> &out, Plan &plan, float slack = 0, float off = 0) {
  const int n = pads.size();
  int nets = 0;
  for (const Pad &p : pads) nets = std::max(nets, p.net + 1);
  std::vector<uint16_t> group(n);   // pads that are tied together by open tests
  for (int i = 0; i < n; i++) group[i] = i;
  auto root = [&](int i) { while (group[i] != i) i = group[i] = group[group[i]]; return i; };
  std::vector<bool> todo(nets * nets, false);   // short tests still to do, one for each two nets
  auto two = [&](int i, int j) { int a = pads[i].net, b = pads[j].net; return a < b ? a * nets + b : b * nets + a; };
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
      if (pads[i].net != pads[j].net && (nearMm <= 0 || dist(pads[i].p, pads[j].p) <= nearMm)) todo[two(i, j)] = true;

  plan = {};
  out.clear();
  for (int t = 0; t <= turn; t++) {
    std::vector<Pt> at(n);
    for (int i = 0; i < n; i++) at[i] = t ? quarterTurn(pads[i].p) : pads[i].p;
    for (int same = 1; same >= 0; same--)   // all opens first, then the shorts
      for (int any = slack > 0 || off > 0 ? 0 : 1; any <= 1; any++)   // first the pairs that can be tested however the board lies
        for (int i = 0; i < n; i++)
          for (int j = i + 1; j < n; j++) {
            if ((pads[i].net == pads[j].net) != (same == 1)) continue;
            if (same ? root(i) == root(j) : !todo[two(i, j)]) continue;   // already covered
            if (!canTest(at[i], at[j], t ? h : w, t ? w : h, any ? 0 : slack, any ? 0 : off)) continue;
            if (same) group[root(j)] = root(i); else todo[two(i, j)] = false;
            if (t < turn) continue;
            if (out.size() >= maxTests) return false;
            out.push_back({ (uint16_t)i, (uint16_t)j, same == 1, false, TEST_WAITING, nullptr });
            if (same) plan.opens++; else plan.shorts++;
          }
  }
  std::vector<bool> seen(nets, false);
  for (int i = 0; i < n; i++) if (root(i) == i) { if (seen[pads[i].net]) plan.opensLeft++; seen[pads[i].net] = true; }
  for (bool b : todo) plan.shortsLeft += b;
  return true;
}
