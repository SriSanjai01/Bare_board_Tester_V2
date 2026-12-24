// node world/matrix.mjs <port> <part 0..3>   every command with good, borderline and nonsense values, in every state of the machine.
// After each one the machine is put back, so every combination starts from the same place.
import { client, closeClamp, kicadBoard, lineUp } from './site/lab.mjs';
import fs from 'fs';
const port = process.argv[2] || 8320, part = +(process.argv[3] ?? -1), c = client('http://127.0.0.1:' + port); c.speed = 1e6;
const flash = JSON.parse(fs.readFileSync(new URL('./calibrated.json', import.meta.url)));
const demo = kicadBoard(JSON.parse(fs.readFileSync(new URL('./site/boards/demo_100x100.json', import.meta.url))));
const LO = Array(10).fill(600), HI = [2400, 2400, 2400, 2400, 2300, 2300, 2300, 2300, 2300, 2300];
const snap = n => c.post('snap?n=' + n), back = async n => { const r = await c.post('back?n=' + n); if (!r.ok) throw new Error(r.error); };
const round = kicadBoard(JSON.parse(fs.readFileSync(new URL('./site/boards/round_100.json', import.meta.url)))), rload = { do: 'load', w: 100, h: 100, eye: 1, id: 'round', pads: round.pads.map(p => p.slice(0, 3)) };   // no straight sides: lined up by eye
const few = demo.pads.slice(0, 12);
const load = { do: 'load', w: 100, h: 100, pads: demo.pads };

// ---------- the states ----------
async function states() {
  await c.post('reset', { seed: 9 + 1000 * +(process.env.SEED || 0), flash: 'clear', board: { w: 100, h: 100, pads: demo.pads } }); await c.post('speed', { speed: c.speed }); await new Promise(r => setTimeout(r, 80));
  await c.status(); await snap('new');
  await c.do({ do: 'lift', side: 0, x: 1 }); await c.cmd({ do: 'saveup', side: 0 }); await snap('half set up');
  await c.post('reset', { seed: 9 + 1000 * +(process.env.SEED || 0), flash, board: { w: 100, h: 100, pads: demo.pads } }); await new Promise(r => setTimeout(r, 80));
  await c.status(); await snap('calibrated, off');
  await c.do({ do: 'armson' }); await snap('arms on');
  await c.do({ do: 'over', n: 0 }).catch(() => 0);
  await c.cmd(load); if (await closeClamp(c, 100, 100) !== 'closed') throw new Error('clamp'); await snap('ready to test');
  await c.do({ do: 'probes', n: 1 }); await snap('probes down');
  await back('ready to test'); await c.cmd({ do: 'test' }); await c.vsleep(25000); await snap('testing');
  await back('ready to test'); await c.do({ do: 'test' }).catch(() => 0); await snap('test finished');
  await back('testing'); await c.cmd({ do: 'off' }); await c.idle(); await snap('after emergency stop');
  await back('testing'); await c.cmd({ do: 'stop' }); await c.idle(); await snap('after stop');
  await back('arms on'); await c.do({ do: 'open', w: 100, h: 100 }); await snap('clamp open');
  await back('ready to test'); await c.do({ do: 'cross', side: 0, n: 1 }); await snap('needle low');
  await back('arms on'); await c.post('fault', { sensorDead: [true, false, false, false] }); await snap('sensor unplugged');
  await back('ready to test'); await c.post('fault', { touchDead: [true, true] }); await snap('touch unplugged');
  await back('calibrated, off'); await c.do({ do: 'centre', n: 0 }); await snap('one motor centred');
  await back('arms on'); await c.post('board', { w: 100, h: 100, pads: round.pads, outline: round.outline, rot: 2 }); await c.cmd(rload); if (await closeClamp(c, 100, 100) !== 'closed') throw new Error('clamp'); await snap('round, clamp closed');
  await c.do({ do: 'topad', side: 0, n: round.eyePads[0] }); { const h = await c.cmd({ do: 'here', side: 0, n: round.eyePads[0] }); if (!h.ok) throw new Error(h.error); } await snap('round, one needle shown');
  { const u = await lineUp(c, round); if (!u.ok) throw new Error('line up: ' + u.error); } await snap('round, lined up');
  await c.cmd({ do: 'test' }); await c.vsleep(9000); await snap('round, testing');
}
// ---------- the commands ----------
const X = [undefined, 0, 1, -1, 5, -5, 5.01, 10, 10.01, 1e9, -1e9, 'a', null, true, [], {}], SIDE = [undefined, 0, 1, 2, -1, 'x'], N = [undefined, 0, 1, 4, 5, 9, 10, 99, -1, 'x', 1.5];
const list = [];
const add = (o) => list.push(o);
for (const d of ['armson', 'relearn', 'park', 'saveup', 'savedown', 'touchref', 'armdir', 'clearcross', 'clampdir', 'stop', 'off', 'keep', 'release', 'test', 'touch', '', 'nonsense', 'LOAD', 'test ']) for (const side of [undefined, 0, 1, 2]) add({ do: d, side });
for (const side of SIDE) { for (const x of X) add({ do: 'lift', side, x }); for (const n of N) { add({ do: 'cross', side, n }); add({ do: 'savecross', side, n }); } }
for (const side of [0, 1]) for (const x of X) for (const y of [undefined, 0, 5, -10, 11, 'q']) add({ do: 'jog', side, x, y });
for (const n of N) { add({ do: 'centre', n }); add({ do: 'over', n }); add({ do: 'probes', n }); }
for (const side of SIDE) for (const n of [...N, 27, 28]) { add({ do: 'topad', side, n }); add({ do: 'here', side, n }); }
for (const k of [0, 1]) for (const j of [0, 1]) for (const d of ['topad', 'here']) add({ do: d, side: k, n: round.eyePads[j] });
for (const o of [rload, { ...rload, all: 1 }, { ...rload, turn: 1 }, { ...rload, eye: 0 }, { ...rload, eye: 2 }, { ...rload, eye: 'x' }, { ...rload, eye: true }, { ...rload, id: 'other' }, { ...load, eye: 1 }]) add(o);
for (const pad of [undefined, 0, 1, 2, 3, 4, -1, 'x']) for (const x of [0, 0.5, -0.5, 4, 4.1, -1e9, 'x']) add({ do: 'trim', pad, x });
for (const d of ['open', 'close']) for (const [w, h] of [[100, 100], [60, 60], [40, 40], [39.9, 60], [39.9, 60.1], [25, 80], [20, 80], [160, 19.9], [160, 160], [160.1, 100], [60, 160], [undefined, 100], [0, 0], [-100, 100], ['a', 'b'], [1e9, 1e9], [99.9, 100.1]]) add({ do: d, w, h });
for (const o of [load, { ...load, turn: 1 }, { ...load, turn: 2 }, { ...load, turn: -1 }, { ...load, w: 40, h: 40 }, { ...load, w: 39 }, { ...load, w: 59, h: 39 }, { ...load, h: 19 }, { ...load, h: 161 }, { ...load, pads: [] }, { ...load, pads: null }, { ...load, pads: 'x' }, { ...load, pads: few.slice(0, 1) }, { ...load, pads: [[1, 2]] }, { ...load, pads: [[1, 2, 'a'], [1, 2, 3]] }, { ...load, pads: [[1, 2, -1], [3, 4, 0]] },
  { ...load, pads: [[1, 2, 400], [3, 4, 0]] }, { ...load, pads: [[1e30, 2, 0], [3, 4, 0]] }, { ...load, pads: Array.from({ length: 401 }, (_, i) => [i % 100, 50, i % 3]) }, { ...load, pads: Array.from({ length: 400 }, (_, i) => [i % 97 + 1, (i * 13) % 97 + 1, i]) }, { ...load, all: 1, pads: Array.from({ length: 400 }, (_, i) => [i % 97 + 1, (i * 13) % 97 + 1, i]) },
  { ...load, tests: [] }, { ...load, tests: [[0, 1, 1]] }, { ...load, tests: [[0, 999, 1]] }, { ...load, tests: [[0]] }, { ...load, tests: [[0, 0, 1]] }, { ...load, tests: Array.from({ length: 1501 }, () => [0, 1, 1]) }, { ...load, w: 160, h: 60, pads: [[0, 0, 0], [160, 60, 0]] }]) add(o);
for (const board of ['', 'x', 5, null, {}, 'a'.repeat(200)]) add({ do: 'test', board });
for (const id of ['', 'x', 5, null, [], 'a'.repeat(200)]) add({ ...load, id });
const RAW = ['', '{', '[]', 'null', '5', '"x"', '{"do":5}', '{"do":null}', '{"do":["test"]}', '{"do":"jog","x":NaN}', '{"do":"jog","x":1e999}', '\u0000\u0001', '{"do":"' + 'a'.repeat(3000) + '"}', '['.repeat(500)];

// ---------- what must always be true ----------
let bad = 0, n = 0, accepted = 0; const seen = new Set();
const FAIL = (st, o, t) => { bad++; const k = st + t; if (seen.size < 40 || seen.has(k)) { if (!seen.has(k)) console.log('FAIL', `[${st}]`, JSON.stringify(o).slice(0, 110), '->', t); seen.add(k); } };
const HARM = ['collision', 'crash', 'drag', 'lip', 'beside'];
async function one(st, o, raw) {
  n++; const body = raw !== undefined ? raw : JSON.stringify(o); if (raw !== undefined) o = { do: raw.slice(0, 40) };
  const isOff = o.do === 'off', X = await c.post('combo', { back: st, body, keep: o.do === 'close' ? 3 : 0, off: /testing/.test(st) && !isOff ? 1500 : 0, max: 400000 });
  if (X.error) throw new Error(X.error);
  const { r, s0, s, w0, w } = X, ev = X.ev.filter(e => HARM.includes(e.kind));
  if (!r || (r.ok !== true && typeof r.error !== 'string' && typeof r.connected !== 'boolean')) return FAIL(st, o, 'no proper answer: ' + JSON.stringify(r).slice(0, 80));
  if (r.error === '') FAIL(st, o, 'an empty reason');
  if (s.stuck) return FAIL(st, o, 'never finished');
  if (r.ok) accepted++;
  if (s0.busy === undefined || s.busy !== false || !Array.isArray(s.us) || s.us.length !== 10) FAIL(st, o, 'bad status');
  if (ev.length && o.do !== 'lift') FAIL(st, o, ev[0].kind + ': ' + ev[0].text);
  w.motors.forEach((m, i) => { if (m.us && (m.us < LO[i] || m.us > HI[i])) FAIL(st, o, `motor ${i} at ${m.us} us`); });
  if (r.error && !/testing/.test(st)) { if (w.motors.some((m, i) => m.on !== w0.motors[i].on || Math.abs(m.us - w0.motors[i].us) > 0)) FAIL(st, o, 'refused, but a motor changed'); }
  const num = v => typeof v === 'number', holds = num(o.w) && num(o.h) && Math.max(o.w, o.h) <= 160 && Math.min(o.w, o.h) >= (o.w + o.h >= 100 ? 20 : 40);
  if (['open', 'close', 'load'].includes(o.do) && r.ok && !holds) FAIL(st, o, 'accepted a board the clamp cannot hold');
  if (/^the board must be/.test(r.error || '') && holds) FAIL(st, o, 'refused a board the clamp can hold');
  if (o.do === 'here' && st !== 'testing' && st !== 'round, testing' && w.motors.some((m, i) => m.on !== w0.motors[i].on || Math.abs(m.us - w0.motors[i].us) > 0)) FAIL(st, o, 'confirming a pad moved a motor');
  if (['topad', 'here'].includes(o.do) && r.ok && !['round, clamp closed', 'round, one needle shown', 'round, lined up'].includes(st)) FAIL(st, o, 'accepted in this state');
  if (st.startsWith('round') && r.ok) { const both = v => v.seen[0] >= 0 && v.seen[1] >= 0, still = both(s0);   // when must the lining up be forgotten, when kept?
    if (['open', 'close'].includes(o.do) && s.seen.some(v => v >= 0)) FAIL(st, o, 'the clamp moved and the board still counts as lined up');
    if (o.do === 'load' && s.eye && st === 'round, lined up' && (s.seen[0] >= 0) !== (!o.turn && o.pads.length === rload.pads.length && o.w === 100 && o.h === 100)) FAIL(st, o, 'a new board keeps the old lining up, or the same board lost it: ' + s.seen);
    if (o.do === 'load' && !s.eye && (s.turned !== 0 || s.seen.some(v => v >= 0))) FAIL(st, o, 'a board with straight sides is lined up by eye');
    if (!['open', 'close', 'load', 'here'].includes(o.do) && still && !both(s)) FAIL(st, o, 'lost the lining up'); }
  if (o.do === 'cross' && r.ok && !s.error && !(w.needle[o.side === 1 ? 1 : 0].h > 0.6 && w.needle[o.side === 1 ? 1 : 0].h < 1.6)) FAIL(st, o, 'the needle is not close to the paper: ' + w.needle[o.side === 1 ? 1 : 0].h.toFixed(1));
  if (st === 'needle low' && r.ok && ['park', 'open', 'close', 'test', 'probes', 'over'].includes(o.do) && !(o.do === 'probes' && o.n) && w.needle[0].h < 6) FAIL(st, o, 'the needle stayed low: ' + w.needle[0].h.toFixed(1));
  if (isOff && w.motors.some(m => m.on)) FAIL(st, o, 'a motor still has a signal after off');
  if (o.do === 'test' && r.ok && !['ready to test', 'test finished', 'after stop', 'touch unplugged', 'probes down', 'needle low', 'round, lined up'].includes(st)) FAIL(st, o, 'a test started in this state');
  if (o.do === 'test' && r.ok && typeof o.board === 'string' && o.board) FAIL(st, o, 'a test started for another board');
  if (o.do === 'load' && r.ok && (s.board !== (typeof o.id === 'string' ? o.id.slice(0, 16) : '') || s.run !== 0 || s.done !== 0 || s.total !== r.opens + r.shorts)) FAIL(st, o, 'the status does not show the loaded board: ' + JSON.stringify([s.board, s.run, s.done, s.total]));
  if (o.do === 'load' && r.error && (s.board !== s0.board || s.total !== s0.total)) FAIL(st, o, 'refused, but the old board is gone');
  if (o.do === 'test' && r.ok && !/testing/.test(st) && !(s.run > 0)) FAIL(st, o, 'a run without a number');
  if (s.ready && !['armdir', 'clearcross'].includes(o.do) && (s.fit.some(v => !(v >= 0 && v < 1.6)) || s.sensorFit.some(v => !(v >= 0 && v <= 1.2)) || s.miss.some(v => !(v >= 0 && v <= 0.3)))) FAIL(st, o, 'ready with a bad fit');
}
await states();
const ST = ['new', 'half set up', 'calibrated, off', 'arms on', 'ready to test', 'probes down', 'testing', 'test finished', 'after emergency stop', 'after stop', 'clamp open', 'needle low', 'sensor unplugged', 'touch unplugged', 'one motor centred', 'round, clamp closed', 'round, one needle shown', 'round, lined up', 'round, testing'];
const jobs = []; for (const st of ST) { for (const o of list) jobs.push([st, o]); for (const r of RAW) jobs.push([st, null, r]); }
const mine = (part < 0 ? jobs : jobs.filter((_, i) => i % +(process.env.PARTS || 4) === part)).filter(j => !process.env.ONLY || (j[2] ?? JSON.stringify(j[1])).includes(process.env.ONLY)), t0 = Date.now(), limit = +(process.env.LIMIT || 1e9) * 1000, from = +(process.env.FROM || 0);
let i = from;
for (; i < mine.length && Date.now() - t0 < limit; i++) { const [st, o, raw] = mine[i]; try { await one(st, o, raw); } catch (e) { FAIL(st, o || raw, 'threw ' + e.message); } }
console.log(`part ${part}: ${n} combinations (${from}..${i} of ${mine.length}), ${accepted} accepted, ${bad} wrong`);
process.exit(0);
