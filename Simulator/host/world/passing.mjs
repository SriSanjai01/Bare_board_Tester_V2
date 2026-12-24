// node world/passing.mjs <seed> <seconds> [smallest side] [largest side]   how near the two arms pass each other on the move: random moves between
// two pairs of pads, planned like the firmware (planner.mjs) and driven like slideTips does it, through servos with their real speed, play and
// dead band, every board on another machine from an old printer. gaps.mjs, border.mjs and worst.mjs look at arms that stand still, this at moving ones.
import { createRequire } from 'module'; import fs from 'fs';
import { REACH, P, flip, dist, fromLine, spare, mix, plan } from './planner.mjs';
const { World, ik } = createRequire(import.meta.url)('./world.js'), [seed = 1, secs = 30, lo = 40, hi = 160] = process.argv.slice(2).map(Number);
const ino = fs.readFileSync(['../../v2_tester/v2_tester.ino', '../../../Firmware/v2_tester/v2_tester.ino'].map(f => new URL(f, import.meta.url)).find(f => fs.existsSync(f)), 'utf8'), C = n => +new RegExp('\\b' + n + '\\s*=\\s*([\\d.]+)').exec(ino)[1];
const SPEED = C('TIP_SPEED'), TICK = C('TICK_MS'), STEP = C('US_PER_TICK'), DIP = +(process.env.DIP ?? C('APPROACH_US'));
let s0 = (seed * 2654435761) >>> 0 | 1; const r = () => { s0 ^= s0 << 13; s0 >>>= 0; s0 ^= s0 >>> 17; s0 ^= s0 << 5; s0 >>>= 0; return s0 / 2 ** 32; };
const W = new World(), full = W.checkArms.bind(W); W.checkProbes = W.clampPhysics = () => {};
W.checkArms = () => { const [a, b] = W.needle.map(n => n.xy); if (W.arms[0] && W.arms[1] && Math.hypot(a[0] - b[0], a[1] - b[1]) > 45) { W.lastCheck = W.t; W.armsGapNow = 1e9; return true; } return full(); };   // far apart: nothing to measure
// the pulse that brings a crank to angle j, arriving from below: this is what the calibration learns
const pulse = (m, j) => { const T = j + 0.98 * m.dead + m.play / 2 - m.zero - m.off; let us = 1500 + m.gain * T; for (let k = 0; k < 12; k++) us = 1500 + m.gain * (T - m.bow * Math.sin(Math.max(-1, Math.min(1, (us - 1500) / 900)) * Math.PI)); return us; };
const pulses = (l, q) => { const f = flip(q), J = [ik([l.x, l.y], W.geo[0]), ik([f.x, f.y], W.geo[1])]; return J[0] && J[1] ? [0, 1, 2, 3].map(i => pulse(W.m[i], J[i >> 1][i % 2])) : null; };
const T0 = Date.now(), gaps = []; let n = 0, corner = 0, none = 0, hits = 0, least = { g: 1e9 }, machine = seed * 1000, at;
const drive = (to, step) => { let moving = false; for (let m = 0; m < 4; m++) { const d = to[m] - at[m]; if (Math.abs(d) < 0.5) continue; at[m] += Math.max(-step, Math.min(step, d)); W.m[m].us = at[m]; moving = true; } return moving; };
const glide = to => { while (drive(to, STEP)) W.step(W.t + TICK); };
while (Date.now() - T0 < secs * 1000) {
  W.reset({ machine: ++machine, print: 1 }); let w, h; do { w = lo + (hi - lo) * r(); h = lo + (hi - lo) * r(); } while (Math.min(w, h) < 40 && w + h < 100);
  const spot = () => ({ x: (r() - 0.5) * (w - 3), y: (r() - 0.5) * (h - 3) }), ok = p => Math.abs(p.x) <= REACH && Math.abs(p.y) <= REACH && fromLine(p) >= 0;
  const pair = () => { for (let k = 0; k < 4000; k++) { let a = spot(), b = spot(); if (!ok(a) || !ok(flip(b))) [a, b] = [b, a]; if (ok(a) && ok(flip(b)) && spare(a, b) >= 0) return [a, b]; } };
  for (let k = 0; k < 60 && Date.now() - T0 < secs * 1000; k++) {
    const from = pair(), to = pair(); if (!from || !to) break; const legs = plan(...from, ...to); n++; if (!legs) { none++; continue; } corner += legs.length > 1;
    let a = from, near = false; for (const b of legs) { for (let i = 0; i <= 40 && !near; i++) near = spare(mix(a[0], b[0], i / 40), mix(a[1], b[1], i / 40)) < 8; a = b; } if (!near) continue;   // only moves on which they come near each other
    at = pulses(...from); if (!at) continue; for (let i = 0; i < 4; i++) { const m = W.m[i]; m.on = true; m.us = at[i]; m.horn = W.target(m) - 0.98 * m.dead; m.out = m.horn - m.play / 2; } W.calc(); W.okPos = null; W.minGap = 1e9; W.events.length = 0; a = from;
    for (const b of legs) {   // slideTips: down first, low on the whole way, up at the end
      const N = Math.max(1, Math.ceil(Math.max(dist(a[0], b[0]), dist(a[1], b[1])) * 1.5 / SPEED * 1000 / TICK)); let p; glide(pulses(...a).map(v => v - DIP));
      for (let i = 1; i <= N; i++) { let u = i / N; u = u * u * (3 - 2 * u); p = pulses(mix(a[0], b[0], u), mix(a[1], b[1], u)); drive(p.map(v => v - DIP), 2 * STEP); W.step(W.t + TICK); }
      glide(p); a = b;
    }
    W.step(W.t + 100); gaps.push(W.minGap); hits += W.events.some(e => e.kind === 'collision'); if (W.minGap < least.g) least = { g: W.minGap, machine, from, to, legs: legs.length };
  }
}
const f = p => `${p.x.toFixed(1)}, ${p.y.toFixed(1)}`, bad = hits + none + gaps.filter(g => g < 2).length;
console.log(`passing seed ${seed}, boards ${lo} to ${hi} mm: ${n} moves (${corner} by the corner), ${gaps.length} of them near each other and driven: ${hits} hits, smallest gap ${least.g.toFixed(1)} mm (machine ${least.machine}, ${f(least.from[0])} / ${f(least.from[1])} to ${f(least.to[0])} / ${f(least.to[1])}), under 2/3/4 mm: ${[2, 3, 4].map(v => gaps.filter(g => g < v).length)}; ${bad} wrong`); process.exit(bad ? 1 : 0);
