// node world/worst.mjs <part> <parts> [print]   the smallest distance between the two arms if EVERY printing error adds up in the bad
// direction at the same time: both arms, all their sizes, both needles off, at the tightest places of what the firmware allows. Nothing random.
import { createRequire } from 'module';
import { at, partner, inside, flip } from './rule.mjs';
const { World, ik, fk } = createRequire(import.meta.url)('./world.js');
const [part = 0, parts = 1, print = 1] = process.argv.slice(2).map(Number), OFF = 0.35;
const W = new World(); W.reset({ print: 0 });
const X = W.geo[0], LIM = [0.5, 0.5, 0.5, 0.5, 0.003, 0.3, 0.3, 0.3, 0.3, 0.3, 0.3], K = LIM.length, NAME = ['Ax', 'Ay', 'Bx', 'By', 'scale', 'ra', 'rb', 'la', 'lb', 'nose', 'side'];   // as in printedArm (world.js)
const arm = e => ({ A: [X.A[0] + e[0], X.A[1] + e[1]], B: [X.B[0] + e[2], X.B[1] + e[3]], ra: X.ra * (1 + e[4]) + e[5], rb: X.rb * (1 + e[4]) + e[6], la: X.la * (1 + e[4]) + e[7], lb: X.lb * (1 + e[4]) + e[8], n: X.n * (1 + e[4]) + e[9], w: e[10] });
let n = 0;
function gap(e, l, q) {   // e: the errors of both arms, one after the other. -1 = something touches, null = this machine cannot stand there
  W.geo = [arm(e.slice(0, K)), arm(e.slice(K))]; n++;
  const d = Math.hypot(q[0] - l[0], q[1] - l[1]), u = [(q[0] - l[0]) / d * OFF, (q[1] - l[1]) / d * OFF];
  const A = [[l[0] + u[0], l[1] + u[1]], flip([q[0] - u[0], q[1] - u[1]])].map((p, k) => { const j = ik(p, W.geo[k]); return j && { ...fk(j, W.geo[k]), j }; });
  if (!A[0] || !A[1]) return null;
  W.arms = A; W.needle = [{ xy: A[0].tip }, { xy: flip(A[1].tip) }]; W.events.length = 0;
  return W.checkArms() ? W.armsGapNow : -1;
}
const lim = [...LIM, ...LIM].map(v => v * print), G = [0, 1.5, 3, 4.5, 6, 8, 10, 12, 15, 20], zero = lim.map(() => 0), all = [];
for (let L = -106; L <= 106; L += 4) for (const s of [-1, 1]) for (const a of G) for (const b of G) {
  if (b < a) continue; const l = at(L, a), q = partner(L, a, b, s); if (!inside(l) || !inside(q)) continue;
  const g = gap(zero, l, q); if (g !== null) all.push({ g, l, q, deep: a + b });
}
all.sort((x, y) => x.g - y.g);
const pick = [...new Set([...all.slice(0, 90), ...[[0, 4], [4, 9], [9, 14], [14, 99]].flatMap(([lo, hi]) => all.filter(x => x.deep >= lo && x.deep < hi).slice(0, 25))])].filter((_, i) => i % parts === part);
let min = { g: 1e9 }, hits = 0, bad = new Set();
for (const x of pick) {
  let e = zero.slice(), g = x.g;
  for (let round = 0; round < 6; round++) {   // each error goes to the end of its range that brings the arms nearer, until nothing changes any more
    let changed = false;
    for (let i = 0; i < e.length; i++) {
      let best = [g, e[i]];
      for (const v of [-lim[i], lim[i]]) if (v !== e[i]) { const t = e.slice(); t[i] = v; const h = gap(t, x.l, x.q); if (h !== null && h < best[0] - 1e-9) best = [h, v]; }
      if (best[1] !== e[i]) { [g, e[i]] = best; changed = true; }
    }
    if (!changed) break;
  }
  bad.add(JSON.stringify(e)); bad.add(JSON.stringify([...e.slice(K), ...e.slice(0, K)]));   // the same with both arms exchanged
  hits += g < 0; if (g < min.g) min = { ...x, g, e, was: x.g };
}
const share = all.filter((_, i) => i % parts === part);   // these bad combinations once more at every place, not only at the tightest
for (const x of share) for (const t of bad) { const e = JSON.parse(t), g = gap(e, x.l, x.q); if (g === null) continue; hits += g < 0; if (g < min.g) min = { ...x, g, e, was: x.g }; }
const f = p => p.map(v => +v.toFixed(1));
console.log(`worst: ${pick.length} tightest places, then ${share.length} of ${all.length} places with the ${bad.size} worst combinations of all ${lim.length} errors, print ${print}: ${hits} hits, smallest gap ${min.g.toFixed(2)} mm at ${JSON.stringify([f(min.l), f(min.q)])}, there ${min.was.toFixed(2)} mm with exact arms (${n} checks)`);
if (process.env.SHOW) console.log(min.e.map((v, i) => (i < K ? 'L ' : 'R ') + NAME[i % K] + ' ' + (v > 0 ? '+' : '') + +v.toFixed(3)).join(', '));
