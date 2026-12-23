// node world/gapsprint.mjs <first machine> <machines> <pairs each> [print]   random pairs that the firmware only just allows, with arms as an
// old printer makes them and tips up to 0.5 mm off
import { createRequire } from 'module';
import { spare, at, partner, inside, flip } from './rule.mjs';
const { World, ik, fk } = createRequire(import.meta.url)('./world.js');
const [first, count, pairs, print = 1] = process.argv.slice(2).map(Number);
let s = first * 7919 + 3;
const r = () => { s = (s * 48271) % 2147483647; return s / 2147483647; };
function near() {   // a pair that is only just allowed
  for (;;) {
    const L = 212 * r() - 106, a = 22 * r() * r(), b = 22 * r() * r(), l = at(L, a), q = partner(L, a, b, r() < 0.5 ? -1 : 1, 2 * r() * r());
    if (inside(l) && inside(q) && spare(l, q) >= 0) return [l, q];
  }
}
let n = 0, hit = 0, min = 1e9, where = '';
const hist = [0, 0, 0, 0, 0], W = new World(), round = p => p.map(v => +v.toFixed(1));
for (let m = first; m < first + count; m++) {
  W.reset({ machine: m, print });
  for (let i = 0; i < pairs; i++) {
    const [l, q] = near(), e = () => (r() * 2 - 1) * 0.35;
    const A = [l, flip(q)].map((p, k) => { const j = ik([p[0] + e(), p[1] + e()], W.geo[k]); return j && { ...fk(j, W.geo[k]), j }; });
    if (!A[0] || !A[1]) continue;
    n++;
    W.arms = A; W.needle = [{ xy: A[0].tip }, { xy: flip(A[1].tip) }]; W.events.length = 0;
    const ok = W.checkArms(), g = W.armsGapNow;
    if (!ok && ++hit < 3) console.log('FAIL', m, l, q, W.events[0]?.text);
    if (g < min) { min = g; where = JSON.stringify([m, round(l), round(q)]); }
    hist[g < 1 ? 0 : g < 2 ? 1 : g < 3 ? 2 : g < 5 ? 3 : 4]++;
  }
}
console.log(`${count} machines, print ${print}: ${n} close pairs, ${hit} hits, smallest gap ${min.toFixed(1)} mm at ${where}; under 1/2/3/5 mm: ${hist.slice(0, 4)}`);
