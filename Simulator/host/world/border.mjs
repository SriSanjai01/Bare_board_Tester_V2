// node world/border.mjs <first machine> <machines> [print]   the smallest distance between the two arms along the whole border of what the
// firmware allows. Nothing random: every place along the middle line and every depth into both halves, first on an exact machine, then the
// worst places on machines as an old printer makes them (print 1). Both tips stand 0.35 mm nearer to each other than they should.
import { createRequire } from 'module';
import { at, partner, inside, flip } from './rule.mjs';
const { World, ik, fk } = createRequire(import.meta.url)('./world.js');
const [first, count, print = 1] = process.argv.slice(2).map(Number), OFF = 0.35;
function gap(W, l, q) {   // -1 = something touches, null = this machine cannot stand there
  const d = Math.hypot(q[0] - l[0], q[1] - l[1]), u = [(q[0] - l[0]) / d * OFF, (q[1] - l[1]) / d * OFF];
  const A = [[l[0] + u[0], l[1] + u[1]], flip([q[0] - u[0], q[1] - u[1]])].map((p, k) => { const j = ik(p, W.geo[k]); return j && { ...fk(j, W.geo[k]), j }; });
  if (!A[0] || !A[1]) return null;
  W.arms = A; W.needle = [{ xy: A[0].tip }, { xy: flip(A[1].tip) }]; W.events.length = 0;
  return W.checkArms() ? W.armsGapNow : -1;
}
const E = new World(), all = [], G = [0, 1.5, 3, 4.5, 6, 8, 10, 12, 15, 20];
E.reset({ print: 0 });
for (let L = -106; L <= 106; L += 4) for (const s of [-1, 1]) for (const a of G) for (const b of G) {
  if (b < a) continue;   // the other way round is the same machine turned half a turn
  const l = at(L, a), q = partner(L, a, b, s); if (!inside(l) || !inside(q)) continue;
  const g = gap(E, l, q); if (g !== null) all.push({ g, l, q, deep: a + b });
}
all.sort((x, y) => x.g - y.g);
const say = x => `${x.g.toFixed(2)} mm at ${JSON.stringify([x.l, x.q].map(p => p.map(v => +v.toFixed(1))))}`;
const worst = [...all.slice(0, 90), ...[[0, 4], [4, 9], [9, 14], [14, 99]].flatMap(([lo, hi]) => all.filter(x => x.deep >= lo && x.deep < hi).slice(0, 25))];
let n = 0, hits = all.filter(x => x.g < 0).length, min = { g: 1e9 };
for (let m = first; m < first + count; m++) {
  const W = new World(); W.reset({ machine: m, print });
  for (const x of worst) { const g = gap(W, x.l, x.q); if (g === null) continue; n++; hits += g < 0; if (g < min.g) min = { ...x, g, m }; }
}
console.log(`border: exact machine ${all.length} places, smallest gap ${say(all[0])}; ${count} machines from ${first}, print ${print}: ${n} checks, ${hits} hits, smallest gap ${say(min)}, machine ${min.m}`);
