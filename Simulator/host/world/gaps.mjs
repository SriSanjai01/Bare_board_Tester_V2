// node world/gaps.mjs <part> <parts> <step mm>   every pair of probe positions the firmware calls safe, checked against the outlines of the 3D model
import { createRequire } from 'module'; const { World, ik, fk } = createRequire(import.meta.url)('./world.js');
import { REACH, spare, flip } from './rule.mjs';
const [part, parts, step] = process.argv.slice(2).map(Number), W = new World(); W.reset({});
const safe = (l, r) => spare(l, r) >= 0;
const L = []; for (let x = -REACH; x <= REACH; x += step) for (let y = -REACH; y <= REACH; y += step) if (x + y <= 0.01) L.push([x, y]);
const arm = p => { const j = ik(p); return { ...fk(j), j }; }, A = L.map(arm);
let n = 0, hit = 0, min = 1e9, at = '', hist = [0, 0, 0, 0];
for (let i = part; i < L.length; i += parts) for (let k = 0; k < L.length; k++) {
  const l = L[i], r = flip(L[k]); if (!safe(l, r)) continue; n++;
  W.arms = [A[i], A[k]]; W.needle = [{ xy: l }, { xy: r }]; W.events.length = 0; const ok = W.checkArms(), g = W.armsGapNow;
  if (!ok) { hit++; if (hit < 4) console.log('FAIL', l, r, W.events[0] && W.events[0].text); }
  if (g < min) { min = g; at = JSON.stringify([l, r]); } hist[g < 2 ? 0 : g < 4 ? 1 : g < 8 ? 2 : 3]++;
}
console.log(`part ${part}: ${n} safe pairs, ${hit} hits, smallest gap ${min.toFixed(1)} mm at ${at}; under 2/4/8 mm: ${hist.slice(0, 3)}`);
