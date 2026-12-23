// node world/bugs.mjs <port>   proves or clears the suspects of the firmware review, on the real firmware in the emulator
import { client, closeClamp, kicadBoard } from './site/lab.mjs';
import fs from 'fs';
const c = client('http://127.0.0.1:' + (process.argv[2] || 8320)); c.speed = 30;
const only = process.argv.slice(3);
const flash = JSON.parse(fs.readFileSync(new URL('./calibrated.json', import.meta.url)));
const demo = kicadBoard(JSON.parse(fs.readFileSync(new URL('./site/boards/demo_100x100.json', import.meta.url))));
const T = { w: demo.w, h: demo.h, pads: demo.pads };
let bad = 0; const ok = (n, v, x = '') => { bad += !v; console.log(v ? 'ok  ' : 'BUG ', n, x); };
async function fresh(faults, extra) { await c.post('reset', { seed: 5 + 1000 * +(process.env.SEED || 0), faults: faults || {}, board: T, flash, ...extra }); await c.post('speed', { speed: c.speed }); await new Promise(r => setTimeout(r, 60)); }
const off = async side => { const w = await c.world(), s = await c.status(); return Math.hypot(w.needle[side].x - s.tip[side][0], w.needle[side].y - s.tip[side][1]); };
const on = async () => (await c.world()).motors.filter(m => m.on).length;
const A = {
  async estop() {   // what the red button sends today
    await fresh(); await c.do({ do: 'armson' }); await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads }); await closeClamp(c, 100, 100); await c.cmd({ do: 'test' }); await c.vsleep(3000);
    await c.cmd({ do: 'stop' }); await c.idle(); console.log('     after "stop":', await on(), 'motors still have a signal');
    await c.cmd({ do: 'off' }); await c.idle(); ok('"off" cuts every motor', await on() === 0);
  },
  async learn() {   // corrections learnt while running, then the arm is calibrated again
    await fresh({ extraPlay: 2 }); await c.do({ do: 'armson' });
    await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads });
    for (let i = 0; i < 6; i++) { const r = await c.cmd({ do: 'over', n: i * 9 }); if (r.ok) await c.idle(); }
    let s = await c.do({ do: 'cross', side: 0, n: 0 });
    console.log('     tip off before saving:', (await off(0)).toFixed(2), 'mm');
    const r = await c.cmd({ do: 'savecross', side: 0, n: 0 }); console.log('     save:', JSON.stringify(r));
    for (let n = 1; n < 5; n++) { s = await c.do({ do: 'cross', side: 0, n }); if (s.error) break; const q = await c.cmd({ do: 'savecross', side: 0, n }); if (!q.ok) { console.log('     ', q.error); break; } }
    ok('all five crosses can be saved again after a run', !s.error, s.error || '');
  },
  async clearcross() {   // delete the crosses after a run, then start the arms again parked by hand
    await fresh({ extraPlay: 2 }); await c.do({ do: 'armson' }); await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads });
    for (let i = 0; i < 8; i++) { const r = await c.cmd({ do: 'over', n: i * 9 }); if (r.ok) await c.idle(); }
    await c.cmd({ do: 'off' }); await c.cmd({ do: 'clearcross', side: 0 }); await c.cmd({ do: 'clearcross', side: 1 });
    for (const arm of [0, 1]) await c.post('hand', { arm, tip: [-45, -45] });
    await c.do({ do: 'armson' }); const u = (await c.status()).us.slice(0, 4);
    ok('a fresh start puts all arm motors in their middle (1500)', u.every(v => v === 1500), u.join(' '));
  },
  async relearn() {   // corrections learnt, then a horn slips and Relearn is pressed
    await fresh({ extraPlay: 2 }); await c.do({ do: 'armson' }); await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads });
    for (let i = 0; i < 8; i++) { const r = await c.cmd({ do: 'over', n: i * 9 }); if (r.ok) await c.idle(); }
    await c.do({ do: 'park' }); await c.cmd({ do: 'off' }); await c.post('fault', { slip: [14.4, 0, 0, 0] });
    let s = await c.do({ do: 'relearn' }); if (s.error) return ok('relearn', false, s.error);
    s = await c.do({ do: 'over', n: 3 }); ok('the first move after Relearn works', !s.error, `${s.error || ''} largest lag ${s.lag.toFixed(2)} deg`);
  },
  async glitch() {   // one lost I2C answer in the middle of a test
    for (const [name, f] of [['one lost answer', { i2cLost: 1 }], ['one wrong reading', { i2cWrong: 1 }]]) {
      await fresh(); await c.do({ do: 'armson' }); await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads }); await closeClamp(c, 100, 100); await c.cmd({ do: 'test' }); await c.vsleep(20000);
      await c.post('fault', f); await c.vsleep(1500); const s = await c.status(); ok(`${name} does not end the test`, s.busy, s.error || ''); await c.cmd({ do: 'off' }); await c.idle();
    }
  },
  async dragjog() {   // the needle is on the board (lowered by hand) and the arrows are pressed
    await fresh(); await c.do({ do: 'armson' }); await c.do({ do: 'open', w: 100, h: 100 }); await closeClamp(c, 100, 100); await c.do({ do: 'cross', side: 0, n: 4 });
    for (let i = 0; i < 22 && (await c.world()).needle[0].h > -0.8; i++) await c.do({ do: 'lift', side: 0, x: 5 });
    const n0 = (await c.events(0)).filter(e => e.kind === 'drag').length; const r = await c.cmd({ do: 'jog', side: 0, x: 5 }); await c.idle();
    ok('an arrow press does not drag a needle that is down', (await c.events(0)).filter(e => e.kind === 'drag').length === n0, r.error || 'the arm moved');
  },
  async afterpower() {   // heights are saved, the power was off, Measure touch is pressed
    await fresh(); const r = await c.cmd({ do: 'touchref', side: 0 }); const s = await c.idle(); console.log('     says:', r.error || s.error || 'nothing');
    ok('Measure touch after a power cut says something true', !/set the probe heights first/.test(r.error || s.error || ''));
  },
  async together() {   // a command and the emergency stop reach the tester in the same moment: nothing may start any more
    const base = 'http://127.0.0.1:' + (process.argv[2] || 8320), left = [];
    for (const o of [...[0, 1, 2, 3, 4, 5, 6, 7, 8, 9].map(n => ({ do: 'centre', n })), { do: 'lift', side: 0, x: 1 }, { do: 'lift', side: 1, x: 1 }, { do: 'open', w: 100, h: 100 }, { do: 'touchref', side: 0 }, { do: 'armson' }, { do: 'relearn' }]) {
      await fresh(); await c.idle(); await fetch(base + '/ser', { method: 'POST', body: `1 /cmd ${JSON.stringify(o)}\n2 /cmd {"do":"off"}\n` });
      await c.vsleep(1500); await c.idle(); const n = await on(); if (n) left.push(`${o.do}${o.n ?? ''}: ${n}`);
    }
    ok('the emergency stop also holds for a command that has not begun yet', !left.length, left.join(', '));
  },
  async oldreason() {   // a test that was skipped in one run and is good in the next has no reason any more (on the shifted board the first pad lies in the other half)
    const b = { w: 100, h: 100, pads: [[49.2, 49.2, 0], [70, 70, 0]] }; await fresh(); await c.do({ do: 'armson' }); await c.cmd({ do: 'load', ...b, tests: [[0, 1, 1]] }); await closeClamp(c, 100, 100);
    const run = async off => { await c.post('board', { ...b, dx: off, dy: off }); await c.cmd({ do: 'test' }); const s = await c.idle(); return (await c.results(0)).results[0] || [s.error]; };
    const x = await run(1.5), y = await run(0); console.log('     first', JSON.stringify(x), 'then', JSON.stringify(y));
    ok('a reason from the run before is gone', x[4] === 3 && !!x[5] && y[4] === 1 && !y[5]);
  },
  async silent() {   // another device connects over Wi-Fi and says nothing: the emergency stop must not wait for it
    await fresh(); await c.do({ do: 'armson' }); await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads }); await closeClamp(c, 100, 100); await c.cmd({ do: 'test' }); await c.vsleep(5000);
    await c.post('speed', { speed: 1 });   // or the answer's own way counts too much
    const b = await c.status(), t0 = (await c.info()).vt; await c.post('silent'); await c.vsleep(20); let there = false; const p = c.cmd({ do: 'off' }).then(() => { there = true; }); while (!there) { await c.info(); await new Promise(r => setTimeout(r, 40)); } await p; const ms = (await c.info()).vt - t0; await c.idle();
    ok('the emergency stop does not wait for a silent device', b.busy && ms < 1300 && await on() === 0, `${(ms / 1000).toFixed(1)} s`);
  },
  async unplugged() {   // Measure touch with a touch sensor that is not connected: the reason has to be the sensor, not the height
    const said = []; for (const side of [0, 1]) { await fresh({ touchStuck: side ? [false, true] : [true, false] }); await c.cmd({ do: 'touchref', side }); said.push((await c.idle()).error || 'nothing'); }
    ok('Measure touch without a sensor names the sensor', said.every(t => /its cable is off/.test(t)), said.join(' | '));
  },
  async swapped() {   // two angle sensors plugged into each other's channels, first set-up: found at the second cross, and the message says so
    const said = []; for (const map of [[1, 0, 2, 3], [2, 1, 0, 3], [0, 3, 2, 1]]) {
      await fresh({ sensorSwap: map }); for (const side of [0, 1]) await c.cmd({ do: 'clearcross', side }); for (const arm of [0, 1]) await c.post('hand', { arm, tip: [-45, -45] });
      let s = await c.do({ do: 'armson' }), t = s.error || ''; for (let n = 0; n < 5 && !t; n++) { s = await c.do({ do: 'cross', side: 0, n }); t = s.error || (await c.cmd({ do: 'savecross', side: 0, n })).error || ''; } said.push(t || 'nothing'); }
    ok('swapped angle sensors are found while saving the crosses', said.every(t => /swapped on the TCA9548A/.test(t)), [...new Set(said)].join(' | '));
  },
  async stoparms() {   // Stop right after "switch the arms on", with the needles on the board: what the tester says about them must be true
    const wrong = [];
    for (const ms of [0, 20, 60, 120, 250, 420, 500, 700]) { await fresh(); for (const side of [0, 1]) await c.post('lifthand', { side, h: -1 });
      await c.cmd({ do: 'armson' }); if (ms) await c.vsleep(ms); await c.cmd({ do: 'stop' }); const s = await c.idle(), w = await c.world(); if (s.probes === 'up' && w.needle.some(n => n.h < 0.5)) wrong.push(`${ms} ms: ${w.needle.map(n => n.h.toFixed(1)).join(' / ')} mm`); }
    ok('Stop while the arms are switched on: probes said to be up are up', !wrong.length, wrong.join(', '));
  },
  async closedown() {   // after a power cut a needle can still stand on the board: the clamp must not push the board under it
    const bad = []; for (const side of [0, 1]) { await fresh(); await c.post('lifthand', { side, h: -1 }); await c.cmd({ do: 'open', w: 100, h: 100 }); let s = await c.idle(); const r = await c.cmd({ do: 'close', w: 100, h: 100 }); if (r.ok) bad.push(side); await c.cmd({ do: 'off' }); await c.idle(); console.log('     says:', r.error || s.error || 'nothing'); }
    ok('closing the clamp is refused while a needle stands on the board', !bad.length);
  },
  async wrongcross() {   // a calibrated arm, then one cross is saved 5 mm beside its place: the tester must notice, name it, and be content again when it is saved right
    const missed = [], named = [], again = [], other = []; let n = 0, small = 0;
    for (const far of [1, 0.5]) for (const side of [0, 1]) for (const k of [0, 1, 2, 3, 4]) {   // 5 mm, then 2.5 mm: this passes the first check while saving more often, and the page has to say which cross it is
      await fresh(); await c.do({ do: 'armson' }); await c.do({ do: 'cross', side, n: k }); const d = [[3, 4], [-4, 3], [3, -4], [-4, -3]][(k + 2 * side) % 4].map(v => v * far); const j = await c.cmd({ do: 'jog', side, x: d[0], y: d[1] }); if (!j.ok) { missed.push(`jog ${j.error}`); continue; } await c.idle();
      const r = await c.cmd({ do: 'savecross', side, n: k }), s = await c.status(); if (far === 1) n++; else small++;
      if (r.ok && s.ready) (far === 1 ? missed : other).push(`${side ? 'right' : 'left'} cross ${k + 1}: ${s.miss[side].toFixed(2)} mm`); if (r.ok && !s.ready) named.push(s.worst[side] === k); if (!r.ok || s.ready) continue;
      const t = await c.cmd({ do: 'test' }); if (t.ok) missed.push('a test started');
      await c.cmd({ do: 'off' }); for (const arm of [0, 1]) await c.post('hand', { arm, tip: [-45, -45] }); await c.do({ do: 'armson' }); await c.do({ do: 'cross', side, n: k });
      for (let i = 0; i < 40; i++) { const { needle } = await c.world(), g = [[-45, -45], [-70, -70], [-70, 60], [60, -70], [-20, -20]][k], e = [0, 1].map(q => (side ? -1 : 1) * g[q] - (q ? needle[side].y : needle[side].x)); if (Math.hypot(...e) < 0.25) break; await c.do({ do: 'jog', side, x: Math.max(-5, Math.min(5, +e[0].toFixed(1))), y: Math.max(-5, Math.min(5, +e[1].toFixed(1))) }); }
      const q = await c.cmd({ do: 'savecross', side, n: k }); if (!q.ok || !(await c.status()).ready) again.push(`${side}/${k + 1}: ${q.error || 'not ready'}`);
    }
    ok(`a cross saved 5 mm beside its place is noticed (${n} tried)`, n === 10 && !missed.length, missed.join(' | ')); ok('a cross saved 2.5 mm beside its place is noticed too', small === 10 && other.length <= 2, `${small - other.length} of ${small}; not noticed: ${other.join(' | ') || 'none'}`); ok('the page names the cross that is wrong', named.length >= 4 && named.filter(Boolean).length >= named.length * 0.7, `${named.filter(Boolean).length} of ${named.length} right`); ok('saved again in the right place: ready', !again.length, again.join(' | '));
  },
  async nearpaper() {   // at a cross the needle comes down close to the paper, lifts itself for every arrow, and goes up before anything else moves
    await fresh(); await c.do({ do: 'armson' }); await c.do({ do: 'open', w: 100, h: 100 }); await closeClamp(c, 100, 100); const h = [], up = []; const H = async k => (await c.world()).needle[k].h;
    for (const side of [0, 1]) for (const what of ['cross', 'park', 'open', 'over']) {
      await c.do({ do: 'cross', side, n: 1 }); h.push(await H(side)); for (const [x, y] of [[2, 0], [0, 2], [-5, 5], [0.2, -0.2]]) { const r = await c.cmd({ do: 'jog', side, x: side ? -x : x, y: side ? -y : y }); if (r.ok) await c.idle(); h.push(await H(side)); }
      if (what === 'over') { await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads }); } const e0 = (await c.events(0)).length; await c.do(what === 'cross' ? { do: 'cross', side, n: 3 } : what === 'over' ? { do: 'over', n: 2 } : what === 'open' ? { do: 'open', w: 100, h: 100 } : { do: 'park' }); (what === 'cross' ? h : up).push(await H(side)); if (what === 'open') await closeClamp(c, 100, 100);
    }
    const ev = (await c.events(0)).filter(e => e.kind !== 'fault'); ok('at a cross the needle hangs 0.7 to 1.5 mm above the paper, also after every arrow', h.every(v => v > 0.7 && v < 1.5), `${Math.min(...h).toFixed(1)} to ${Math.max(...h).toFixed(1)} mm`); ok('anything else raises it first', up.every(v => v > 6) && !ev.length, `at least ${Math.min(...up).toFixed(1)} mm; ${ev.map(e => e.text).slice(0, 2).join(', ') || 'nothing touched'}`);
  },
  async lowup() {   // an up height that is too low would drag the needle over the clamp lips
    await fresh(); await c.do({ do: 'open', w: 100, h: 100 }); await closeClamp(c, 100, 100); await c.do({ do: 'lift', side: 0, x: 1 }); const h = async () => (await c.world()).needle[0].h; for (let i = 0; i < 40 && await h() > 3.4; i++) await c.do({ do: 'lift', side: 0, x: Math.max(1, Math.min(5, Math.round((await h() - 3.2) / 0.14))) });
    const at = await h(); await c.cmd({ do: 'saveup', side: 0 }); const s = await c.do({ do: 'touchref', side: 0 }); ok('an up height that is too low is refused', /up height is only/.test(s.error || '') && !s.touchRef[0] && !s.ready, `${at.toFixed(1)} mm: ${s.error || 'accepted'}`);
  },
  async oldsettings() {   // crosses saved by an older firmware belong to the old cross sheet: they must not be used
    const old = { ...flash }, b = Buffer.from(old.v2, 'base64'); b.writeUInt32LE(4, 0); old.v2 = b.toString('base64'); await c.post('reset', { seed: 5, flash: old, board: T }); await new Promise(r => setTimeout(r, 80)); const s = await c.status();
    ok('settings of an older firmware are not used', !s.ready && !s.heights && s.cross.flat().every(v => !v) && await on() === 0);
  },
};
for (const k of Object.keys(A)) if (!only.length || only.includes(k)) { console.log(k); try { await A[k](); } catch (e) { ok(k, false, 'threw: ' + e.message); } }
console.log('bugs shown:', bad);
