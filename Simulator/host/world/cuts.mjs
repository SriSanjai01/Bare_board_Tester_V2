// node world/cuts.mjs <port> <seed> <moments> [board]   a test is broken off at random moments, in every way it can be, and the machine must get going again
import { client, closeClamp, kicadBoard } from './site/lab.mjs';
import fs from 'fs';
const [port = 8320, seed = 1, moments = 25, name = 'demo_100x100'] = process.argv.slice(2), c = client('http://127.0.0.1:' + port); c.speed = 60; c.clampSpeed = 5;
const rd = f => JSON.parse(fs.readFileSync(new URL(f, import.meta.url))), flash = rd('./calibrated.json'), B = kicadBoard(rd(`./site/boards/${name}.json`));
let s0 = (+seed * 2654435761) >>> 0 || 1; const r = () => { s0 ^= s0 << 13; s0 >>>= 0; s0 ^= s0 >>> 17; s0 ^= s0 << 5; s0 >>>= 0; return s0 / 2 ** 32; };
const HARM = ['collision', 'crash', 'drag', 'lip', 'beside'];
await c.post('reset', { seed: +seed, faults: {}, board: { w: B.w, h: B.h, pads: B.pads }, flash }); await c.post('speed', { speed: c.speed }); await new Promise(q => setTimeout(q, 80));
await c.do({ do: 'armson' }); let q = await c.cmd({ do: 'load', w: B.w, h: B.h, pads: B.pads }); if (!q.ok) throw Error('load: ' + q.error); const shut = async () => { for (let k = 0; k < 4; k++) if (await closeClamp(c, B.w, B.h) === 'closed') return; throw Error('the clamp does not close'); }; await shut(); q = await c.cmd({ do: 'test' }); if (!q.ok) throw Error('test: ' + q.error);
let n = 0, bad = 0, worst = 99; const count = {};
const up = side => c.post('lifthand', { side, h: 8 });   // whoever moves an arm by hand lifts its needle first
const say = (k, t) => { bad++; console.log('WRONG', k, t); };
const T0 = Date.now(), MAX = +(process.env.TIME || 60) * 1000;
for (let i = 0; i < +moments && Date.now() - T0 < MAX; i++) {
  await c.vsleep(i ? 300 + r() * 6000 : 45000 + r() * 60000); let s = await c.status(); if (!s.busy) { q = await c.cmd({ do: 'test' }); if (!q.ok) { say('test', q.error); break; } continue; }
  await c.post('snap?n=a'); const w0 = await c.world();
  for (const kind of ['power', 'off', 'stop', 'hand', 'close'].sort(() => r() - 0.5)) {
    if (Date.now() - T0 > MAX) break;
    let hand = null;
    await c.post('back?n=a'); await c.post('speed', { speed: c.speed }); const ev0 = (await c.events(0)).length; n++; let armed = false, at = '';
    if (kind === 'stop') { await c.cmd({ do: 'stop' }); await c.idle(); armed = true; }
    else {
      if (kind === 'power') { await c.post('power', { on: false }); await new Promise(q => setTimeout(q, 5)); await c.post('power', { on: true }); await c.vsleep(2500); }
      else { await c.cmd({ do: 'off' }); await c.idle(); }
      if (kind === 'hand') { const arm = +(r() < 0.5), t = [-75 + r() * 150, -75 + r() * 150]; if (t[0] + t[1] > -20) { const a = t[0]; t[0] = -t[1]; t[1] = -a; } if (t[0] + t[1] < -20) { at = 'arm ' + arm + ' to ' + t.map(v => v.toFixed(0)); await up(arm); await c.post('hand', hand = { arm, tip: t }); } }
      if (kind === 'close') { const w = await c.world(), o = [w.needle[1].x, w.needle[1].y], a = r() * 6.283, d = 14 + r() * 10, t = [o[0] + d * Math.cos(a), o[1] + d * Math.sin(a)]; at = 'left arm ' + d.toFixed(1) + ' mm from the right needle'; if (Math.abs(t[0]) < 80 && Math.abs(t[1]) < 80) { await up(0); await c.post('hand', { arm: 0, tip: t }); } }
      const g = (await c.world()).gap;
      const a = await c.cmd({ do: 'armson' }); if (!a.ok) { say(kind, 'arms on refused: ' + a.error); continue; } s = await c.idle();
      armed = s.armsOn; const key = kind + ': ' + (s.error ? s.error.replace(/[\d.]+/g, '#').slice(0, 90) : 'on'); count[key] = (count[key] || 0) + 1;
      if (!armed && !(kind === 'close' || kind === 'hand')) say(kind, 'arms do not come on: ' + s.error);
      if (!armed) continue; at += ` gap ${g}`;
    }
    s = await c.cmd({ do: 'park' }); if (!s.ok) { say(kind, 'park refused: ' + s.error); continue; } s = await c.idle();
    if (s.error) { const w = await c.world(); say(kind, `${s.error} (${at}; tips ${JSON.stringify(s.tip)}, needles ${w.needle.map(p => p.x + ',' + p.y).join(' ')}; before ${w0.needle.map(p => p.x + ',' + p.y).join(' ')})`); continue; }
    const p = Math.max(...s.tip.map((t, k) => Math.hypot(t[0] - (k ? 45 : -45), t[1] - (k ? 45 : -45)))); if (p > 0.6) say(kind, 'not parked: ' + JSON.stringify(s.tip));
    // once more from the same moment, but now Start is pressed without parking first
    await c.post('back?n=a'); await c.post('speed', { speed: c.speed });
    if (kind === 'stop') { await c.cmd({ do: 'stop' }); await c.idle(); } else if (kind !== 'close') {
      if (kind === 'power') { await c.post('power', { on: false }); await new Promise(q => setTimeout(q, 5)); await c.post('power', { on: true }); await c.vsleep(2500); await c.cmd({ do: 'load', w: B.w, h: B.h, pads: B.pads.map(p => p.slice(0, 3)) }); } else { await c.cmd({ do: 'off' }); await c.idle(); if (kind === 'hand' && hand) { await up(hand.arm); await c.post('hand', hand); } }
      await c.do({ do: 'armson' }); await shut();
    }
    if (kind !== 'close') { q = await c.cmd({ do: 'test' }); if (!q.ok) say(kind, 'Start refused: ' + q.error); else { for (;;) { s = await c.status(); if (!s.busy || s.done > 1) break; await new Promise(q => setTimeout(q, 15)); } if (s.error || s.done < 2) say(kind, `Start again: ${s.error} (${at} tips ${JSON.stringify(s.tip)}, before ${w0.needle.map(p => p.x + ',' + p.y).join(' ')})`); } }
    const h = (await c.events(0)).slice(ev0).filter(e => HARM.includes(e.kind)); if (h.length) say(kind, h[0].text + ' ' + at);
  }
  await c.post('back?n=a'); await c.post('speed', { speed: c.speed });
}
console.log(`cuts seed ${seed} ${name}: ${n} interruptions, ${bad} wrong`, JSON.stringify(count)); process.exit(bad ? 1 : 0);
