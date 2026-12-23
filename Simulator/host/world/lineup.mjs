// node world/lineup.mjs <port> <seed> <boards> (env TIME: seconds, then it stops after the board it is at)   lining up by eye: random round boards, random places, random pads. The firmware must work out how the board really lies,
// refuse what cannot be right, and forget the lining up as soon as the board can have moved.
import { client, closeClamp } from './site/lab.mjs';
import fs from 'fs';
const [port, seed, boards] = [process.argv[2], +process.argv[3] || 1, +process.argv[4] || 12], c = client('http://127.0.0.1:' + port); c.speed = 1e6;
const flash = JSON.parse(fs.readFileSync(new URL('./calibrated.json', import.meta.url))); let s0 = seed * 7919 + 1; const r = () => (s0 = (s0 * 48271) % 2147483647) / 2147483647, u = (a, b) => a + (b - a) * r();
const T0 = Date.now(), TIME = +(process.env.TIME || 50) * 1000; let done = 0; const best = [], any = [];
let bad = 0, n = 0, worst = [0, 0, 0]; const ok = (v, t, x = '') => { n++; if (!v) { bad++; console.log('FAIL', t, x); } return v; };
const ring = (w, h) => Array.from({ length: 72 }, (_, i) => [0, 1].map(k => { const t = (i + k) * Math.PI / 36; return [w / 2 + w / 2 * Math.cos(t), h / 2 + h / 2 * Math.sin(t)]; }));
const seen = async () => (await c.status()).seen.join();
for (let b = 0; b < boards && Date.now() - T0 < TIME; b++) {
  const pages = b % 2 === 0;   // every second board: the two pads the page would pick, the furthest apart. The others: any two pads, and all the ways to get it wrong
  const D = Math.round(u(60, 160)), w = D, h = D, R = Math.min(D / 2 - 3, 70), pads = [];
  while (pads.length < 24) { const a = u(0, 6.2832), q = R * Math.sqrt(r()), x = q * Math.cos(a), y = q * Math.sin(a), side = pads.length % 2 ? 1 : -1; if (side * (x + y) / Math.SQRT2 >= 8 && Math.abs(x) <= 70 && Math.abs(y) <= 70 && !pads.some(p => Math.hypot(p[0] - w / 2 - x, p[1] - h / 2 - y) < 2.54)) pads.push([+(x + w / 2).toFixed(2), +(y + h / 2).toFixed(2), pads.length >> 1]); }
  const rot = u(-4.4, 4.4), B = { w, h, pads, outline: ring(w, h), rot, dx: u(-0.5, 0.5), dy: u(-0.5, 0.5) }, load = { do: 'load', w, h, eye: 1, id: 'b' + b, all: 0, pads };
  await c.post('reset', { seed: seed * 100 + b, flash, board: B, faults: {} }); await c.post('speed', { speed: c.speed }); await new Promise(q => setTimeout(q, 30));
  await c.do({ do: 'armson' }); const l = await c.cmd(load); if (!ok(l.ok, 'load', l.error)) continue;
  let e = await c.cmd({ do: 'topad', side: 0, n: 0 }); ok(e.error === 'close the clamp first', 'topad with an open clamp', e.error);
  if (!ok(await closeClamp(c, w, h) === 'closed', 'clamp')) continue;
  // two pads, one on each side, more than 25 mm apart
  const far = (x, y) => Math.hypot(pads[x][0] - pads[y][0], pads[x][1] - pads[y][1]); let i, j; do { i = 2 * Math.floor(r() * 12); j = 2 * Math.floor(r() * 12) + 1; } while (far(i, j) < Math.min(40, D * 0.45));
  if (pages) for (let x = 0; x < 24; x += 2) for (let y = 1; y < 24; y += 2) if (far(x, y) > far(i, j)) [i, j] = [x, y];
  const world = await c.world(), T = world.board.rot * Math.PI / 180, truth = p => { const x = p[0] - w / 2, y = p[1] - h / 2; return [world.board.cx + x * Math.cos(T) - y * Math.sin(T), world.board.cy + x * Math.sin(T) + y * Math.cos(T)]; };
  // moves the needle over a pad as well as a person can: 0.5 mm steps, at the end 0.2 mm, until it looks right
  const press = v => Math.abs(v) >= 0.4 ? Math.max(-5, Math.min(5, Math.round(v * 2) / 2)) : Math.abs(v) >= 0.15 ? 0.2 * Math.sign(v) : 0;
  const over = async (k, p, off = [0, 0]) => { const t = truth(pads[p]); for (let g = 0; g < 80; g++) { const q = (await c.world()).needle[k], d = [t[0] + off[0] - q.x, t[1] + off[1] - q.y].map(press); if (!d[0] && !d[1]) return true; const z = await c.cmd({ do: 'jog', side: k, x: d[0], y: d[1] }); if (!z.ok) return z; const v = await c.idle(); if (v.error) return { error: 'jog: ' + v.error }; if (process.env.DEBUG) { const e = (await c.world()).needle[k]; console.log('   jog', k, d.join(), 'was', (q.x - t[0]).toFixed(2), (q.y - t[1]).toFixed(2), 'now', (e.x - t[0]).toFixed(2), (e.y - t[1]).toFixed(2), 'firmware thinks', v.tip[k].map(x => x.toFixed(2)).join(' ')); } } return false; };
  const show = async (k, p, off) => { const a = await c.cmd({ do: 'topad', side: k, n: p }); if (!a.ok) return a; const s = await c.idle(); if (s.error) return s; const o = await over(k, p, off); if (o !== true) return o || { error: 'never there' }; return c.cmd({ do: 'here', side: k, n: p }); };
  e = await c.cmd({ do: 'here', side: 0, n: i }); ok(e.error || Math.hypot(pads[i][0] - w / 2 + 45, pads[i][1] - h / 2 + 45) < 14, 'confirmed without being there', JSON.stringify(e));
  e = await show(0, i); ok(e.ok, 'first needle', e.error); ok(await seen() === `${i},-1`, 'one needle seen', await seen());
  e = await c.cmd({ do: 'test' }); ok(/line up/.test(e.error || ''), 'test with one needle shown', JSON.stringify(e));
  e = await show(1, j); if (!ok(e.ok, 'second needle', e.error)) continue;
  let s = await c.status(); ok(s.seen.join() === `${i},${j}`, 'both seen', s.seen.join());
  // where does the firmware now expect every pad, and where is it?
  const t = s.turned * Math.PI / 180; let miss = 0; for (const p of pads) { const x = p[0] - w / 2, y = p[1] - h / 2, a = truth(p); miss = Math.max(miss, Math.hypot(s.boardOff[0] + x * Math.cos(t) - y * Math.sin(t) - a[0], s.boardOff[1] + x * Math.sin(t) + y * Math.cos(t) - a[1])); }
  const apart = Math.hypot(pads[i][0] - pads[j][0], pads[i][1] - pads[j][1]), dt = Math.abs(s.turned - world.board.rot); worst = [Math.max(worst[0], dt), Math.max(worst[1], miss), Math.max(worst[2], dt * apart)];
  ok(dt * apart < 75 && miss < 1.6, 'how the board lies', `turned ${s.turned.toFixed(2)}, really ${world.board.rot.toFixed(2)}, pads ${apart.toFixed(0)} mm apart, a pad is up to ${miss.toFixed(2)} mm off`);
  if (!pages) {   // ---- when it must be kept, and when forgotten ----
  // only a setting changed: kept. Another board, or the clamp opened: forgotten.
  await c.cmd({ ...load, all: 1, id: 'x' }); ok(await seen() === `${i},${j}`, 'a changed setting must keep it', await seen());
  await c.post('snap?n=lined'); const again = async () => { await c.post('back?n=lined'); };
  await c.cmd({ ...load, pads: pads.map((p, q) => q ? p : [p[0] + 0.3, p[1], p[2]]) }); ok(await seen() === '-1,-1', 'another board must forget it', await seen()); await again();
  await c.cmd({ do: 'open', w, h }); await c.idle(); ok(await seen() === '-1,-1', 'opening the clamp must forget it', await seen()); e = await c.cmd({ do: 'test' }); ok(e.error, 'test after opening'); await again();
  await c.cmd({ do: 'off' }); await c.do({ do: 'armson' }); e = await c.cmd({ do: 'test' }); ok(/clamp/.test(e.error || ''), 'after motors off the clamp has to be closed again', JSON.stringify(e)); await again();
  await c.do({ do: 'park' }); ok(await seen() === `${i},${j}`, 'parking keeps it', await seen());
  // a wrong place: 3 mm off along the line between the pads
  { const a = truth(pads[i]), q = truth(pads[j]), L = Math.hypot(q[0] - a[0], q[1] - a[1]), z = await show(1, j, [(q[0] - a[0]) / L * 3.2, (q[1] - a[1]) / L * 3.2]); ok(z.error && (/not as far apart/.test(z.error) || /end of this arm|reach/.test(z.error)), 'a needle 3 mm beside its pad', JSON.stringify(z)); if (/not as far/.test(z.error || '')) ok(await seen() === '-1,-1', 'then it starts again', await seen()); } await again();
  }
  e = await c.cmd({ do: 'test' }); ok(e.ok, 'test', e.error); const f = await c.idle(3600000), got = []; for (let g = 0; g < f.done;) { const q = (await c.results(g)).results; if (!q.length) break; got.push(...q); g += q.length; }
  ok(f.done === f.total && !f.error, 'the test runs to its end', f.error);
  let off = 0; for (const m of await c.measures(0)) if (m.l.down && m.r.down) off = Math.max(off, m.l.d, m.r.d);
  (pages ? best : any).push(off); ok(off < miss + 0.65, 'the needles land where the lining up says', `worst ${off.toFixed(2)} mm, lining up ${miss.toFixed(2)} mm`); ok(off > 0.8 || got.every(q => q[4] !== 2), 'a good board has no faults', JSON.stringify(got.filter(q => q[4] === 2).slice(0, 3))); done++;
  const harm = (await c.events(0)).filter(q => ['collision', 'crash', 'drag', 'lip', 'beside'].includes(q.kind)); ok(!harm.length, 'nothing collided', harm.map(q => q.text).join(' | '));
}
const top = a => a.length ? a.sort((x, y) => x - y).map(v => v.toFixed(2)).join(' ') : '-';
console.log(`lining up: ${n} checks on ${done} round boards, ${bad} wrong; worst: ${worst[0].toFixed(2)} degrees; needles off by at most, per board: the page's pads ${top(best)} mm, any two pads ${top(any)} mm`); process.exit(0);
