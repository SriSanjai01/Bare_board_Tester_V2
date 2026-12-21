// Real-world scenarios for the V2 firmware. Runs in the browser (index.html) and in Node (run.mjs).
// The firmware runs unchanged in the emulator; the machine around it is world.js.
// The "person" in here uses only what a careful person could see: where a tip is over a cross, how high a needle is.

export const CROSS = [[-45, -45], [-70, -70], [-70, 40], [40, -70], [-20, -20]];

export function client(base = '') {
  const J = async (p, o) => { const r = await fetch(base + p, o); const t = await r.text(); try { return JSON.parse(t); } catch { return { raw: t, code: r.status }; } };
  const c = {
    speed: 20,
    status: () => J('/status'),
    cmd: o => J('/cmd', { method: 'POST', headers: { 'X-V2': '1' }, body: JSON.stringify(o) }),
    results: f => J('/results?from=' + f),
    world: d => J('/world' + (d ? '?draw=1' : '')),
    events: f => J('/world/events?from=' + (f || 0)),
    measures: f => J('/world/measures?from=' + (f || 0)),
    info: () => J('/world/info'),
    post: (p, o) => J('/world/' + p, { method: 'POST', body: JSON.stringify(o || {}) }),
    flash: () => J('/world/flash'),
    // waits for the firmware's virtual time, so it is the same at any speed
    async vsleep(ms) { const a = (await c.info()).vt; for (;;) { await new Promise(r => setTimeout(r, 4)); if ((await c.info()).vt - a >= ms) return; } },
    async idle(max = 900000) {   // max: virtual ms
      const a = (await c.info()).vt;
      for (;;) {
        const s = await c.status();
        if (s && s.busy === false) return s;
        if (s && s.code === 503) return s;
        if ((await c.info()).vt - a > max) throw new Error('the firmware never finished');
        await new Promise(r => setTimeout(r, 15));
      }
    },
    async do(o) { const r = await c.cmd(o); if (!r.ok) throw new Error(`${o.do} refused: ${r.error || JSON.stringify(r)}`); return c.idle(); },
  };
  return c;
}

const flipP = p => [-p[0], -p[1]];

// ---------- the set-up, as a careful person does it ----------
export async function setup(c, say) {
  for (const side of [0, 1]) {
    const name = side ? 'right' : 'left';
    await c.do({ do: 'lift', side, x: 1 });
    const h = async () => (await c.world()).needle[side].h;
    for (let i = 0; i < 30 && await h() < 8.5; i++) await c.do({ do: 'lift', side, x: -5 });
    let r = await c.cmd({ do: 'saveup', side }); if (!r.ok) throw new Error(r.error);
    for (let i = 0; i < 60; i++) {   // down until the needle is pushed up about 1.5 mm
      const v = await h(); if (Math.abs(v + 1.5) < 0.3) break;
      const deg = Math.max(-5, Math.min(5, Math.round((v + 1.5) / 0.1396 * 2) / 2 || (v > -1.5 ? 0.5 : -0.5)));
      await c.do({ do: 'lift', side, x: deg });
    }
    r = await c.cmd({ do: 'savedown', side }); if (!r.ok) throw new Error(r.error);
    for (let i = 0; i < 30 && await h() < 8; i++) await c.do({ do: 'lift', side, x: -5 });
    say(`${name} probe heights saved (needle ${(await h()).toFixed(1)} mm up)`);
  }
  for (const side of [0, 1]) await c.do({ do: 'touchref', side });   // the touch sensors learn where the board is
  { const s = await c.status(); if (s.error) throw new Error('touch: ' + s.error); }
  say('touch sensors: board height measured under both probes');
  await c.do({ do: 'armson' });
  let presses = 0;
  for (const arm of [0, 1]) {
    for (let i = 0; i < CROSS.length; i++) {
      await c.do({ do: 'cross', side: arm, n: i });
      const want = arm ? flipP(CROSS[i]) : CROSS[i];
      let best = 1e9;
      for (let k = 0; k < 40; k++) {
        const w = await c.world(), t = [w.needle[arm].x, w.needle[arm].y], d = [want[0] - t[0], want[1] - t[1]], e = Math.hypot(...d);
        best = Math.min(best, e);
        if (e < 0.35) break;
        const q = v => Math.max(-5, Math.min(5, Math.round(v * 2) / 2 || (v > 0.15 ? 0.5 : v < -0.15 ? -0.5 : 0)));
        const r = await c.cmd({ do: 'jog', side: arm, x: q(d[0] * 0.8), y: q(d[1] * 0.8) }); presses++;
        if (!r.ok) throw new Error('jog refused: ' + r.error);
        await c.idle();
      }
      const r = await c.cmd({ do: 'savecross', side: arm, n: i });
      if (!r.ok) throw new Error(`cross ${i + 1} of the ${arm ? 'right' : 'left'} arm: ${r.error}`);
    }
  }
  // the clamp: open it for a 100 mm board, measure each pad face with a ruler, and trim it
  await c.do({ do: 'open', w: 100, h: 100 });
  const faces = (await c.world()).clamp;
  await c.cmd({ do: 'off' }); await c.idle();
  for (let k = 0; k < 4; k++) { const x = Math.round(-(faces[k] - 53) * 10) / 10; if (x) { const r = await c.cmd({ do: 'trim', pad: k, x }); if (!r.ok) throw new Error('trim: ' + r.error); } }
  await c.do({ do: 'armson' }); await c.do({ do: 'open', w: 160, h: 160 });   // and again open for 160 mm: each servo's gain
  const far = (await c.world()).clamp;
  await c.cmd({ do: 'off' }); await c.idle();
  for (let k = 0; k < 4; k++) { const x = Math.round(-(far[k] - 83) * 10) / 10; if (x) { const r = await c.cmd({ do: 'trim', pad: k, x }); if (!r.ok) throw new Error('trim 160: ' + r.error); } }
  await c.do({ do: 'armson' }); await c.do({ do: 'open', w: 160, h: 160 });
  say(`at 160 mm the pads were ${far.map(v => (v - 83).toFixed(1)).join(' / ')} mm off, trimmed; now ${(await c.world()).clamp.map(v => (v - 83).toFixed(1)).join(' / ')}`);
  await c.do({ do: 'open', w: 100, h: 100 });
  say(`clamp pads measured ${faces.map(v => (v - 53).toFixed(1)).join(' / ')} mm off, trimmed; now ${(await c.world()).clamp.map(v => (v - 53).toFixed(1)).join(' / ')}`);
  const s = await c.status();
  say(`arms calibrated with ${presses} arrow presses; motor fit ${s.fit.map(v => v.toFixed(2)).join(' / ')}°, angle sensor fit ${(s.sensorFit || []).map(v => v.toFixed(2)).join(' / ')}°; ready: ${s.ready}`);
  if (!s.ready) throw new Error('not ready after the set-up');
  await c.do({ do: 'park' });
}

export async function closeClamp(c, w, h) {
  for (let i = 0; i < 5; i++) { const s = await c.status(); if (s.clamp === 'open') break; await c.do({ do: 'open', w, h }); }
  await c.post('speed', { speed: 1 });   // the page sends 'keep' every 300 ms of real time: keep that honest
  const r = await c.cmd({ do: 'close', w, h }); if (!r.ok) throw new Error('close: ' + r.error);
  for (let i = 0; i < 200; i++) { await c.cmd({ do: 'keep' }); await new Promise(r => setTimeout(r, 120)); const s = await c.status(); if (globalThis.process?.env?.DEBUG) console.log('    keep', i, s.busy, s.clamp, s.us.slice(6), s.error || ''); if (!s.busy) break; }
  await c.post('speed', { speed: c.speed });
  await c.cmd({ do: 'release' });
  const s = await c.idle();
  if (s.clamp !== 'closed' && globalThis.process) console.log('    clamp:', s.clamp, s.error || '', JSON.stringify((await c.world()).clamp));
  return s.clamp;
}

// ---------- boards ----------
export function kicadBoard(b) {   // reader output -> pads [x, y, net]
  const nets = []; b.pads.forEach(p => { if (!nets.includes(p.net)) nets.push(p.net); });
  return { w: b.w, h: b.h, pads: b.pads.map(p => [+p.x.toFixed(2), +p.y.toFixed(2), nets.indexOf(p.net)]), names: b.pads.map(p => p.name), nets };
}
function rnd(seed) { let s = seed >>> 0 || 1; return () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; }; }
// pads in pairs right next to the middle line, the hardest case for two probe heads
export function nearLineBoard(seed, n = 40) {
  const r = rnd(seed), pads = [], tests = [];
  for (let i = 0; i < n; i++) {
    const q = -70 + 140 * r(), a = 2 + 8 * r(), b = 2 + 8 * r(), along = (r() - 0.5) * 50;
    const p1 = [80 + q * 0.7071 - a * 0.7071 - along * 0.7071, 80 - q * 0.7071 - a * 0.7071 + along * 0.7071];
    const p2 = [80 + q * 0.7071 + b * 0.7071, 80 - q * 0.7071 + b * 0.7071];
    if ([...p1, ...p2].some(v => v < 6 || v > 154)) continue;
    if (pads.some(p => Math.hypot(p[0] - p1[0], p[1] - p1[1]) < 4 || Math.hypot(p[0] - p2[0], p[1] - p2[1]) < 4)) continue;   // no pads on top of each other
    pads.push([+p1[0].toFixed(2), +p1[1].toFixed(2), 2 * i], [+p2[0].toFixed(2), +p2[1].toFixed(2), 2 * i]);
    tests.push([pads.length - 2, pads.length - 1, 1]);
  }
  return { w: 160, h: 160, pads, tests };
}
// pads right at the board edge, in front of the clamp pads and beside them
export function edgeBoard() {
  const pads = [], tests = [], w = 120, h = 100;
  const spots = [[-17, -h / 2 + 0.8], [17, h / 2 - 0.8], [-w / 2 + 0.8, -17], [w / 2 - 0.8, 17], [-17, -h / 2 + 3], [-w / 2 + 3, -17], [-45, -h / 2 + 0.8], [45, h / 2 - 0.8]];
  spots.forEach(([x, y], i) => { const o = x + y < 0 ? 1 : -1, px = o * (15 + 4 * i), py = o * 20; pads.push([+(x + w / 2).toFixed(2), +(y + h / 2).toFixed(2), i], [w / 2 + px, h / 2 + py, i]); tests.push([2 * i, 2 * i + 1, 1]); });   // each partner pad on its own spot
  return { w, h, pads, tests };
}

// ---------- one scenario ----------
// sc: { name, seed, board: {w,h,pads,tests?}, world: {faults, realW, dx, ...}, firmware: {turn}, before(c), during(c, s), after(c) }
export async function runScenario(c, sc, flash, say) {
  const B = sc.board;
  const truthBoard = { w: B.w, h: B.h, pads: B.pads, open: sc.open || [], short: sc.short || [], r: sc.r || 0.8, turn: sc.realTurn || 0, ...(sc.world || {}) };
  await c.post('reset', { seed: sc.seed, faults: sc.faults || {}, board: truthBoard, flash });
  await c.post('speed', { speed: c.speed });
  await new Promise(r => setTimeout(r, 50));
  const s0 = await c.status();
  if (!s0.ready) throw new Error('the saved set-up was not read back');
  if (sc.before) await sc.before(c, say);
  const on = await c.cmd({ do: 'armson' }); const so = await c.idle();
  const out0 = { armsOnSaid: so.error || null };
  if (so.error) {
    say('switching the arms on said: ' + so.error);
    if (!sc.relearn) return grade(c, sc, { name: sc.name, ...out0, refused: so.error });
    await sc.relearn(c, say);   // what the person does about it
    await c.do({ do: 'relearn' });
    const s2 = await c.status(); if (s2.error) throw new Error('relearn: ' + s2.error);
    say('relearned: the motor offsets now agree with the angle sensors');
  }
  const load = { do: 'load', w: B.w, h: B.h, pads: B.pads, turn: sc.turn || 0 };
  if (B.tests) load.tests = B.tests;
  const L = await c.cmd(load);
  if (!L.ok) throw new Error('load: ' + L.error);
  const bw = sc.turn ? B.h : B.w, bh = sc.turn ? B.w : B.h;
  const clamp = await closeClamp(c, bw, bh);
  const r = await c.cmd({ do: 'test' });
  const out = { name: sc.name, ...out0, clamp, loaded: L, refused: r.ok ? null : r.error };
  if (r.ok) {
    if (sc.during) await sc.during(c, say);
    const s = await c.idle(3600000);
    out.stoppedWith = s.error || null;
    out.done = s.done; out.total = s.total;
  }
  if (sc.after) Object.assign(out, await sc.after(c, say) || {});
  return grade(c, sc, out);
}

function groupOf(sc, i) {
  let g = (sc.open || []).includes(i) ? 100000 + i : sc.board.pads[i][2];
  for (const [x, y] of sc.short || []) if (g === y) g = x;
  return g;
}

export async function grade(c, sc, out) {
  const w = await c.world(), ev = await c.events(0), ms = await c.measures(0);
  const R = [];
  for (let f = 0; f < (out.done || 0);) { const r = (await c.results(f)).results || []; if (!r.length) break; R.push(...r); f += r.length; }
  let falseOpen = 0, falseShort = 0, found = 0, skipped = 0, faults = 0;
  for (const [a, b, exp, conn, res] of R) {
    if (res === 3) { skipped++; continue; }
    const truth = groupOf(sc, a) === groupOf(sc, b);
    if (exp && !truth) faults++;
    if (!exp && truth) faults++;
    if (conn && !truth) falseShort++;
    if (!conn && truth) falseOpen++;
    if (res === 2 && !!conn === truth) found++;
  }
  let missed = 0, worst = 0;
  for (const m of ms) if (m.l.down && m.r.down) for (const n of [m.l, m.r]) { worst = Math.max(worst, n.d); if (n.d > (sc.r || 0.8)) missed++; }   // touches with the probes up are the wire check
  const kinds = {}; for (const e of ev) if (e.kind !== 'fault') (kinds[e.kind] = kinds[e.kind] || []).push(e);
  Object.assign(out, { results: R.length, skipped, falseOpen, falseShort, realFaultsFound: found, realFaults: faults, touches: ms.length, needleMissedPad: missed,
    worstNeedleMm: +worst.toFixed(2), pushedMs: w.pushMs, closestArmsMm: w.minGap, closestAt: w.minGapAt, peakCurrentA: w.peakCurrent, events: kinds });
  const problems = [];
  if (out.refused && !sc.refuseOk) problems.push('the test was refused: ' + out.refused);
  if (out.stoppedWith && !sc.expect) problems.push('the test stopped: ' + out.stoppedWith);
  for (const k of ['collision', 'crash', 'drag', 'lip', 'beside', 'blocked']) if (kinds[k] && kinds[k].length > ((sc.allow || {})[k] || 0)) problems.push(`${kinds[k].length}× ${kinds[k][0].text}`);
  if (sc.expect) problems.push(...sc.expect(out));
  else {
    if (falseOpen) problems.push(`${falseOpen} good connections reported as open`);
    if (falseShort) problems.push(`${falseShort} separate nets reported as shorted`);
    if (missed) problems.push(`a needle missed its pad ${missed} times (worst ${worst.toFixed(2)} mm off)`);
  }
  if (w.minGap !== null && w.minGap < 2 && !kinds.collision) problems.push(`arms came within ${w.minGap} mm of each other`);
  out.problems = problems; out.pass = problems.length === 0;
  return out;
}
