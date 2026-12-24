// The physical tester around the emulated firmware: servos with their real speed, play and fitting errors,
// both five-bar arms with the outlines of every moving part from the CAD model, the probe lifts, the clamp
// and the board. Everything that goes wrong is written to `events`.
// Millimetres and degrees. Board frame: origin = board centre, x right, y away from you, seen from above.
'use strict';
const G = require('./bodies.json');
const R2D = 180 / Math.PI;

// ---- arm geometry (same numbers as arm_math.h) ----
const A = [-246, -54], B = [-246, 54], LEN1 = 120, LEN2 = 196, NOSE = 48;
const DRAWN = { A, B, ra: LEN1, rb: LEN1, la: LEN2, lb: LEN2, n: NOSE, w: 0 };   // one arm exactly as in the drawing; w: tip beside the line of its long arm
const PARK = [-45, -45];
const PINS = [16, 17, 18, 19, 21, 22, 25, 26, 27, 13];
const ARM_US = 11.11, SMALL_US = 10.56, CLAMP_R = 20, LIFT_MM_PER_DEG = 8 / R2D;
const NEEDLE_R = 0.65;   // the needle's head: a cone 1.3 mm wide
const within = (x, y, L) => { let c = false; for (const [p, q] of L) if ((p[1] > y) !== (q[1] > y) && x < p[0] + (q[0] - p[0]) * (y - p[1]) / (q[1] - p[1])) c = !c; return c; };   // inside these lines?
const capDist = (x, y, [ax, ay, bx, by]) => { const dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy, t = l ? Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / l)) : 0; return Math.hypot(x - ax - t * dx, y - ay - t * dy); };
const LIP = 1.5, LIP_H = 2.3, SPRING = 4.5;   // clamp lip over the board edge and its height above the board; stroke of the floating receptacle (2.5) and the pogo pin (2)
const CLAMP_MID = (100 / 2 + 8 + 160 / 2 + 3 + 8) / 2;

function rng(seed) { let s = seed >>> 0 || 1; return () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; }; }
const flip = p => [-p[0], -p[1]];
const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
function meet(p, r, q, s, side) {
  const dx = q[0] - p[0], dy = q[1] - p[1], d = Math.hypot(dx, dy);
  if (d < 1) return null;
  const a = (r * r - s * s + d * d) / (2 * d), h2 = r * r - a * a;
  if (h2 <= 0) return null;
  const h = side * Math.sqrt(h2);
  return [p[0] + (a * dx - h * dy) / d, p[1] + (a * dy + h * dx) / d];
}
function ik(t, g = DRAWN) {   // crank angles for a left tip
  const e = meet(g.A, g.ra, t, Math.hypot(g.la + g.n, g.w), -1); if (!e) return null;
  const a = Math.atan2(t[1] - e[1], t[0] - e[0]) - Math.atan2(g.w, g.la + g.n), m = [e[0] + g.la * Math.cos(a), e[1] + g.la * Math.sin(a)];
  const f = meet(g.B, g.rb, m, g.lb, 1); if (!f) return null;
  return [Math.atan2(e[1] - g.A[1], e[0] - g.A[0]) * R2D, Math.atan2(f[1] - g.B[1], f[0] - g.B[0]) * R2D];
}
function fk(j, g = DRAWN) {   // joints of a left arm from its crank angles. null = the arm would come apart
  const e = [g.A[0] + g.ra * Math.cos(j[0] / R2D), g.A[1] + g.ra * Math.sin(j[0] / R2D)];
  const f = [g.B[0] + g.rb * Math.cos(j[1] / R2D), g.B[1] + g.rb * Math.sin(j[1] / R2D)];
  let m = meet(e, g.la, f, g.lb, 1), m2 = meet(e, g.la, f, g.lb, -1);
  if (!m) return null;
  if (m2[0] > m[0]) m = m2;   // the wrist is on the board side
  const dx = (m[0] - e[0]) / g.la, dy = (m[1] - e[1]) / g.la, L = g.la + g.n;
  return { A: g.A, B: g.B, e, f, m, tip: [e[0] + dx * L - dy * g.w, e[1] + dy * L + dx * g.w] };
}
// An arm from an old printer: shafts up to 0.5 mm away from the drawing, lengths up to 0.3 mm + 0.3 %, the tip up to 0.3 mm beside
// the line of its long arm. k = 0: exactly as drawn, 2: twice as bad
function printedArm(r, k) {
  const e = v => (r() * 2 - 1) * v * k, s = 1 + e(0.003), len = v => v * s + e(0.3);
  return { A: [A[0] + e(0.5), A[1] + e(0.5)], B: [B[0] + e(0.5), B[1] + e(0.5)], ra: len(LEN1), rb: len(LEN1), la: len(LEN2), lb: len(LEN2), n: len(NOSE), w: e(0.3) };
}

// ---- outlines ----
function place(poly, p, q) {   // local outline (x along p->q) to the board frame
  const d = dist(p, q), ux = (q[0] - p[0]) / d, uy = (q[1] - p[1]) / d;
  return poly.map(([x, y]) => [p[0] + x * ux - y * uy, p[1] + x * uy + y * ux]);
}
const BODY_REF = { crank0: ['A', 'e'], crank1: ['B', 'f'], head: ['e', 'tip'], follower1: ['f', 'm'], bridge: null };
const NAMES = { crank0: 'steering crank', crank1: 'second crank', head: 'head and steering arm', follower1: 'second arm', bridge: 'second motor bridge' };
// pairs inside one arm that are not joined by a pin (joined parts sit at different heights by design)
const SELF = [['crank0', 'crank1'], ['crank0', 'follower1'], ['crank1', 'head'], ['bridge', 'crank0'], ['bridge', 'head'], ['bridge', 'follower1']];
function bodiesOf(J, right) {   // every slice of every part of one arm, in the board frame
  const pts = { A: J.A, B: J.B, e: J.e, f: J.f, m: J.m, tip: J.tip }, dx = J.B[0] - B[0], dy = J.B[1] - B[1], out = {};
  for (const [k, sl] of Object.entries(G.bodies)) {
    const r = BODY_REF[k];
    out[k] = sl.map(poly => {
      if (!poly.length) return null;
      let P = r ? place(poly, pts[r[0]], pts[r[1]]) : poly.map(([x, y]) => [x + dx, y + dy]);   // the bridge comes with its motor
      if (right) P = P.map(flip);
      let x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
      for (const [x, y] of P) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
      return { P, box: [x0, y0, x1, y1] };
    });
  }
  return out;
}
function sepAxis(P, Q) {   // true = the convex outlines do not overlap
  for (const S of [P, Q]) for (let i = 0; i < S.length; i++) {
    const a = S[i], b = S[(i + 1) % S.length], nx = a[1] - b[1], ny = b[0] - a[0];
    let p0 = 1e18, p1 = -1e18, q0 = 1e18, q1 = -1e18;
    for (const v of P) { const d = v[0] * nx + v[1] * ny; p0 = Math.min(p0, d); p1 = Math.max(p1, d); }
    for (const v of Q) { const d = v[0] * nx + v[1] * ny; q0 = Math.min(q0, d); q1 = Math.max(q1, d); }
    if (p1 < q0 || q1 < p0) return true;
  }
  return false;
}
function segDist(p, a, b) {
  const dx = b[0] - a[0], dy = b[1] - a[1], l = dx * dx + dy * dy, t = l ? Math.max(0, Math.min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l)) : 0;
  return Math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy);
}
function polyGap(P, Q) {   // 0 if they overlap, else the smallest distance
  if (!sepAxis(P, Q)) return 0;
  let g = 1e9;
  for (const [S, T] of [[P, Q], [Q, P]]) for (const v of S) for (let i = 0; i < T.length; i++) g = Math.min(g, segDist(v, T[i], T[(i + 1) % T.length]));
  return g;
}
function bodiesGap(X, Y, near) {   // smallest gap between two parts over all height slices
  let g = 1e9;
  for (let i = 0; i < X.length; i++) {
    const a = X[i], b = Y[i];
    if (!a || !b) continue;
    const bx = Math.max(a.box[0] - b.box[2], b.box[0] - a.box[2], a.box[1] - b.box[3], b.box[1] - a.box[3]);
    if (bx > near) { g = Math.min(g, bx); continue; }   // far apart: the boxes' gap is close enough
    g = Math.min(g, polyGap(a.P, b.P));
    if (g === 0) return 0;
  }
  return g;
}

class World {
  constructor() { this.flash = {}; this.reset({}); }

  // machine: picks the machine's fitting and printing errors. print: how badly it is printed (1 = old printer, 0 = exact).
  // seed: the noise. faults: see the list in `fault`. board: the true board
  reset(o) {
    const r = rng(o.machine || 1), u = (a, b) => a + (b - a) * r();   // the machine's own fitting errors: the same machine every time unless asked
    this.r = rng((o.seed || 1) * 7919 + 1);
    this.t = 0; this.events = []; this.measures = []; this.minGap = 1e9; this.minGapAt = null; this.current = 0; this.peakCurrent = 0;
    this.lastCheck = -1e9; this.lastArms = null; this.drive = 0; this.stall = false; this.armsGapNow = 1e9; this.pushMs = 0; this.okPos = null;
    const p = rng((o.machine || 1) * 104729 + 17); for (let i = 0; i < 4; i++) p();   // its own numbers: the other errors stay as they were
    this.geo = [0, 1].map(() => printedArm(p, o.print ?? (o.ideal ? 0 : 1)));
    const park = [0, 1].map(k => ik(PARK, this.geo[k]));
    this.m = PINS.map((pin, i) => {
      const arm = i < 4, lift = i === 4 || i === 5;
      const spec = arm ? { speed: 300, gain: u(10.4, 11.8), off: u(-7.2, 7.2), dead: 0.4, play: 0.6, bow: u(-1.2, 1.2) }   // MG995: 0.2 s / 60 deg, one spline tooth = 14.4 deg
        : { speed: 600, gain: u(10.0, 11.2), off: u(-4, 4), dead: 0.5, play: 1.0, bow: u(-1, 1) };                         // MG90S
      const zero = arm ? park[i >> 1][i % 2] : 0;   // angle at 1500 us: the arms were fitted with the motor in its middle and the tip on cross 1
      if (o.ideal) Object.assign(spec, { dead: 0, play: 0, bow: 0 });
      return { pin, i, on: false, us: 0, horn: zero, out: zero, zero, ...spec };
    });
    // the lifts: where the needle touches the board, in horn degrees. up near -40, down near +45
    this.touchAt = [u(35, 50), u(35, 50)];
    for (const k of [0, 1]) { const mm = this.m[4 + k]; mm.horn = mm.out = this.touchAt[k] - 9 / LIFT_MM_PER_DEG; }
    // where the arms are at switch-on: pushed by hand onto cross 1, give or take
    for (const k of [0, 1]) { const j = ik([PARK[0] + u(-1, 1), PARK[1] + u(-1, 1)], this.geo[k]); for (const n of [0, 1]) { const mm = this.m[k * 2 + n]; mm.horn = mm.out = j[n]; } }
    // angle sensors on the cranks: the magnet is pressed in at any angle, the sensor may look either way, a magnet a little off
    // its axis gives a small error that goes round once per turn
    this.sensor = [0, 1, 2, 3].map(() => ({ dir: r() < .5 ? -1 : 1, off: u(0, 360), ecc: u(0.05, 0.3), ph: u(0, 6.283) }));
    this.mux = 0; this.reg = 0;
    // the clamp: each pinion fitted to the nearest tooth (40 teeth = 9 deg)
    for (let k = 0; k < 4; k++) { const mm = this.m[6 + k]; mm.zero = 0; mm.horn = mm.out = u(-20, 20); }
    this.faults = Object.assign({ dirty: 0, noise: 0, senseStuck: false, speed: 1, slip: [0, 0, 0, 0], clampTooth: [0, 0, 0, 0], liftStuck: [false, false], extraPlay: 0, sensorDead: [false, false, false, false], touchStuck: [false, false], touchDead: [false, false], touchShort: [false, false], block: null }, o.faults || {});
    this.board = null;
    if (o.board) this.setBoard(o.board);
    this.calc();
  }

  // the true board: w, h, pads [[x, y, net]] from its front left corner (as for the firmware), r = pad radius,
  // open: [pad numbers broken off their net], short: [[net, net]], dx, dy, turn (deg): how it really lies before the clamp closes
  setBoard(b) {
    const w = b.w, h = b.h;
    this.board = { w: b.realW || w, h: b.realH || h, r: b.r || 0.8, cx: b.dx || 0, cy: b.dy || 0, rot: b.rot || 0,
      pads: b.pads.map(p => [p[0] - w / 2, p[1] - h / 2, p[2]]), open: new Set(b.open || []), short: b.short || [] };
    // pads may bring their real copper and hole, each a line with a round end: [ax, ay, bx, by, r]
    const cap = c => c && [c[0] - w / 2, c[1] - h / 2, c[2] - w / 2, c[3] - h / 2, c[4]], lie = c => c && (b.turn ? [-c[1], c[0], -c[3], c[2], c[4]] : c);
    this.board.copper = b.pads.some(p => p[3]) ? b.pads.map(p => lie(cap(p[3]))) : null;
    this.board.holes = b.pads.map(p => lie(cap(p[4]))).filter(c => c && c[4] > NEEDLE_R);
    if (b.turn) this.board.pads = this.board.pads.map(([x, y, n]) => [-y, x, n]);
    if (b.turn) [this.board.w, this.board.h] = [this.board.h, this.board.w];
    this.board.outline = b.outline ? b.outline.map(g => g.map(q => { const x = q[0] - w / 2, y = q[1] - h / 2; return b.turn ? [-y, x] : [x, y]; })) : null;   // lines round a board that is no rectangle
    this.board.back = [this.board.w, this.board.h].map(v => v < 60 ? 48 : v < 100 ? 28 : 8);   // the pad set the person fits for each direction: extra small, small, large. How far its slide is behind its face
  }

  fault(f) { Object.assign(this.faults, f); this.event('fault', 'set by the test: ' + JSON.stringify(f)); }

  event(kind, text, extra) {
    if (this.events.length > 400) return;
    const last = this.events[this.events.length - 1];
    if (last && last.kind === kind && last.text === text && this.t - last.t < 300) { last.t2 = this.t; return; }
    this.events.push({ t: Math.round(this.t), kind, text, ...extra });
  }

  // ---- what the firmware does ----
  attach(pin) { const m = this.m.find(x => x.pin === pin); if (m) { m.on = true; } }
  detach(pin) { const m = this.m.find(x => x.pin === pin); if (m) { m.on = false; m.us = 0; } }
  write(pin, duty) { const m = this.m.find(x => x.pin === pin); if (m && m.on) m.us = duty * 20000 / 65536; }
  digitalWrite(pin, v) { if (pin === 32) { if (v && !this.drive) this.measureStart(); this.drive = v; } }
  digitalRead(pin) {
    if (pin === 34 || pin === 35) {   // probe touch sensors: HIGH = the needle landed and lifted its receptacle 0.3 mm into the beam
      const k = pin - 34, n = this.needle[k];
      if (this.faults.touchStuck[k] || this.faults.touchDead[k]) return 1;   // stuck up, or the cable is out (the pull-up reads high)
      if (this.faults.touchShort[k]) return 0;
      const [, top] = this.board ? this.surface(n.xy) : ['board', 0];
      return n.h <= top - 0.3 ? 1 : 0;
    }
    if (pin !== 33 || !this.board) return -1;
    if (!this.drive) return 0;
    let v = this.faults.senseStuck ? 1 : this.connected();
    if (v && this.faults.dirty && this.r() < this.faults.dirty) v = 0;
    if (this.faults.noise && this.r() < this.faults.noise) v = 1 - v;
    return v;
  }

  // I2C: a TCA9548A (0x70) with an AS5600 (0x36) on each of its channels 0..3
  i2cWrite(addr, bytes) {
    if (addr === 0x70) { if (bytes.length) this.mux = bytes[0]; return 0; }
    const ch = [0, 1, 2, 3].filter(i => this.mux >> i & 1);
    if (addr !== 0x36 || ch.length !== 1 || this.faults.sensorDead[ch[0]]) return 2;   // nobody answers
    if (bytes.length) this.reg = bytes[0];
    return 0;
  }
  i2cRead(addr, n) {
    const ch = [0, 1, 2, 3].filter(i => this.mux >> i & 1);
    if (addr !== 0x36 || ch.length !== 1 || this.faults.sensorDead[ch[0]]) return null;
    if (this.faults.i2cLost > 0) { this.faults.i2cLost--; return null; }   // a servo's noise pulse on the bus: one answer lost
    const i = this.faults.sensorSwap ? this.faults.sensorSwap[ch[0]] : ch[0], S = this.sensor[i],   // sensorSwap: plugged into the wrong channels
      j = this.m[i].out + this.faults.slip[i];
    let a = S.dir * j + S.off + S.ecc * Math.sin(j / R2D + S.ph) + (this.r() + this.r() + this.r() - 1.5) * 0.08;
    if (this.faults.i2cWrong > 0) { this.faults.i2cWrong--; a += 40; }   // ... or one answer with a flipped bit
    a = ((a % 360) + 360) % 360;
    const raw = Math.round(a / 360 * 4096) & 4095, regs = { 0x0B: 0x20, 0x0C: raw >> 8, 0x0D: raw & 255 };
    const out = [];
    for (let k = 0; k < n; k++) out.push(regs[this.reg + k] || 0);
    return out;
  }

  // ---- the machine ----
  target(m) {   // where the servo horn wants to be for its pulse
    const s = (m.us - 1500) / m.gain;
    return m.zero + m.off + s + m.bow * Math.sin(Math.max(-1, Math.min(1, (m.us - 1500) / 900)) * Math.PI);
  }
  step(t) {   // advance to time t (ms)
    while (this.t < t) {
      const dt = Math.min(2, t - this.t);
      this.t += dt;
      const before = this.m.slice(0, 4).map(m => m.out);
      let moved = false;
      for (const m of this.m) {
        if (!m.on || !m.us) continue;
        if ((m.i === 4 || m.i === 5) && this.faults.liftStuck[m.i - 4]) continue;
        const err = this.target(m) - m.horn;
        // the servo slows down over its last few degrees and stops at the edge of its dead band, like a real one
        if (Math.abs(err) > m.dead) m.horn += Math.sign(err) * Math.min(Math.abs(err) - m.dead * 0.98, m.speed * this.faults.speed * dt / 1000 * Math.min(1, Math.abs(err) / 4) + 0.002);
        const play = m.play + (m.i < 4 ? this.faults.extraPlay : 0);
        const o = m.out;
        if (m.horn - m.out > play / 2) m.out = m.horn - play / 2;
        if (m.out - m.horn > play / 2) m.out = m.horn + play / 2;
        if (m.i < 4 && m.out !== o) moved = true;
      }
      this.calc();
      if ((moved && this.t - this.lastCheck >= 10) || this.t - this.lastCheck > 100) {   // every 10 ms while the arms move
        if (this.checkArms()) this.okPos = this.m.slice(0, 4).map(m => m.out);
        else if (moved && this.okPos) {   // they hit: the arms stop where they were last free, the motors stall and push
          for (let i = 0; i < 4; i++) { this.m[i].out = this.okPos[i]; this.m[i].horn = this.okPos[i]; }
          this.calc();
        }
      }
      this.checkProbes();
      this.clampPhysics();
    }
  }
  calc() {
    this.arms = [0, 1].map(k => {
      const j = [this.m[k * 2].out + this.faults.slip[k * 2], this.m[k * 2 + 1].out + this.faults.slip[k * 2 + 1]];
      const J = fk(j, this.geo[k]);
      return J ? { ...J, j } : null;
    });
    this.needle = [0, 1].map(k => {
      const J = this.arms[k], mm = this.m[4 + k];
      const xy = J ? (k ? flip(J.tip) : J.tip) : [0, 0];
      return { xy, h: (this.touchAt[k] - mm.out) * LIFT_MM_PER_DEG };
    });
  }
  checkArms() {
    this.lastCheck = this.t;
    if (!this.arms[0] || !this.arms[1]) { this.event('collision', 'an arm was driven past its dead point'); return false; }
    const L = bodiesOf(this.arms[0], false), R = bodiesOf(this.arms[1], true);
    let ok = true, gap = 1e9, where = '';
    for (const a of Object.keys(L)) for (const b of Object.keys(R)) {
      const g = bodiesGap(L[a], R[b], 30);
      if (g < gap) { gap = g; where = `left ${NAMES[a]} and right ${NAMES[b]}`; }
    }
    for (const [side, X] of [['left', L], ['right', R]]) for (const [a, b] of SELF) {
      const g = bodiesGap(X[a], X[b], 3);
      if (g === 0) { ok = false; this.event('collision', `${side} ${NAMES[a]} hits its own ${NAMES[b]}`); }
    }
    const bl = this.faults.block;   // something left on the machine: a round thing [x, y, r] as high as the arms
    if (bl) {
      const P = Array.from({ length: 16 }, (_, i) => [bl[0] + bl[2] * Math.cos(i * Math.PI / 8), bl[1] + bl[2] * Math.sin(i * Math.PI / 8)]);
      for (const [side, X] of [['left', L], ['right', R]]) for (const a of Object.keys(X)) {
        const sl = X[a].filter(Boolean);
        if (sl.some(q => polyGap(q.P, P) === 0)) { ok = false; this.event('blocked', `${side} ${NAMES[a]} pushes against the thing left on the machine`); if (this.m.slice(0, 4).some(m => m.on && m.us)) this.pushMs = (this.pushMs || 0) + 10; }
      }
    }
    this.armsGapNow = gap;
    if (gap < this.minGap) { this.minGap = gap; this.minGapAt = { t: Math.round(this.t), where, left: this.needle[0].xy.map(v => +v.toFixed(1)), right: this.needle[1].xy.map(v => +v.toFixed(1)) }; }
    if (gap === 0) { ok = false; this.event('collision', `the arms hit: ${where}`, { left: this.needle[0].xy.map(v => +v.toFixed(1)), right: this.needle[1].xy.map(v => +v.toFixed(1)) }); }
    return ok;
  }
  // board pads in the board frame, as the board now lies
  padXY(p) { const b = this.board, c = Math.cos(b.rot / R2D), s = Math.sin(b.rot / R2D); return [b.cx + p[0] * c - p[1] * s, b.cy + p[0] * s + p[1] * c]; }
  surface(xy) {   // what is under a needle: 'lip', 'board' or 'air', and its height above the board top
    const b = this.board;
    if (!b) return ['air', -50];
    const d = this.clampD || [99, 99, 99, 99];
    const inLip = (v, lo, hi) => v >= lo && v <= hi;
    if ((xy[0] <= -d[0] + LIP && xy[0] >= -d[0] && inLip(xy[1], -30, -4)) || (xy[0] >= d[1] - LIP && xy[0] <= d[1] && inLip(xy[1], 4, 30)) ||
        (xy[1] <= -d[2] + LIP && xy[1] >= -d[2] && inLip(xy[0], -30, -4)) || (xy[1] >= d[3] - LIP && xy[1] <= d[3] && inLip(xy[0], 4, 30))) return ['lip', LIP_H];
    const c = Math.cos(-b.rot / R2D), s = Math.sin(-b.rot / R2D), x = xy[0] - b.cx, y = xy[1] - b.cy, lx = x * c - y * s, ly = x * s + y * c;
    if (Math.abs(lx) <= b.w / 2 && Math.abs(ly) <= b.h / 2 && (!b.outline || within(lx, ly, b.outline))) {
      for (const h of b.holes) if (capDist(lx, ly, h) < h[4] - NEEDLE_R) return ['hole', -50];   // the needle's head drops into a large drilled hole
      return ['board', 0];
    }
    return ['air', -50];
  }
  padUnder(xy) {
    const b = this.board; let best = -1, bd = 1e9;
    if (b.copper) {   // real pads: on the copper or not, and how far from the middle of what the needle can use
      const c = Math.cos(-b.rot / R2D), s = Math.sin(-b.rot / R2D), x = xy[0] - b.cx, y = xy[1] - b.cy, lx = x * c - y * s, ly = x * s + y * c;
      b.copper.forEach((p, i) => { const d = capDist(lx, ly, p) - p[4]; if (d < bd) { bd = d; best = i; } });
      return { pad: best, d: best < 0 ? 1e9 : dist(this.padXY(b.pads[best]), xy), on: bd <= 0 };
    }
    b.pads.forEach((p, i) => { const d = dist(this.padXY(p), xy); if (d < bd) { bd = d; best = i; } });
    return { pad: best, d: bd, on: bd <= b.r };
  }
  checkProbes() {
    for (const k of [0, 1]) {
      const n = this.needle[k], [what, top] = this.surface(n.xy), side = k ? 'right' : 'left';
      const touching = n.h <= top;
      if (touching && what === 'lip') this.event('lip', `${side} probe came down on a clamp pad's lip`, { xy: n.xy.map(v => +v.toFixed(1)) });
      if (touching && what === 'air' && n.h < -20) this.event('beside', `${side} probe went down beside the board`);
      if (n.h < top - SPRING) this.event('crash', `${side} probe head pressed onto the board: spring fully squashed`);
      if (touching && this.lastNeedle && dist(this.lastNeedle[k], n.xy) > 0.05) this.event('drag', `${side} probe dragged across the board while down`, { xy: n.xy.map(v => +v.toFixed(1)) });
    }
    this.lastNeedle = this.needle.map(n => n.xy.slice());
  }
  onPad(k) {
    const n = this.needle[k], [what] = this.surface(n.xy);
    if (what !== 'board' || n.h > 0) return null;
    const p = this.padUnder(n.xy);
    return p.on ? p.pad : null;
  }
  group(i) {
    const b = this.board; let g = b.open.has(i) ? 100000 + i : b.pads[i][2];
    for (const [x, y] of b.short) if (g === y) g = x;
    return g;
  }
  connected() {
    const a = this.onPad(0), b = this.onPad(1);
    return a !== null && b !== null && this.group(a) === this.group(b) ? 1 : 0;
  }
  measureStart() {   // the firmware switched the sense line on: note where both needles really are
    if (!this.board) return;
    const s = this.needle.map((n, k) => { const p = this.padUnder(n.xy), [what] = this.surface(n.xy); return { pad: p.pad, d: +p.d.toFixed(2), down: n.h <= 0, what }; });
    const truth = s[0].pad >= 0 && s[1].pad >= 0 ? this.group(s[0].pad) === this.group(s[1].pad) : null;
    this.measures.push({ t: Math.round(this.t), l: s[0], r: s[1], truth });
    if (this.measures.length > 5000) this.measures.shift();
  }
  clampPhysics() {
    const b = this.board, d = [];
    for (let k = 0; k < 4; k++) {
      const m = this.m[6 + k], turn = k < 2 ? 1 : -1;
      const shift = (m.out * turn - this.faults.clampTooth[k] * 9) / R2D * CLAMP_R;   // a tooth off = 9 deg = 3.1 mm
      d.push(shift + CLAMP_MID - (b ? b.back[k < 2 ? 0 : 1] : 8));
    }
    let cur = 0;
    if (b && !b.placed && this.m.slice(6).every(m => m.on) && d[0] + d[1] >= b.w && d[2] + d[3] >= b.h) b.placed = true;   // put in once the clamp is open wide enough
    if (b && b.placed) {
      for (const [lo, hi, size, key] of [[0, 1, b.w, 'cx'], [2, 3, b.h, 'cy']]) {
        if (d[lo] + d[hi] < size) {   // both pads on the board: it goes to their middle, the pads stop at its edges
          const sq = size - d[lo] - d[hi];
          b[key] = (d[hi] - d[lo]) / 2;
          for (const k of [lo, hi]) { const err = sq / 2 / CLAMP_R * R2D; cur += Math.min(1, err / 8) * 0.7; }
          if (sq > 3) this.event('clamp', `clamp presses ${sq.toFixed(1)} mm into the board ${key === 'cx' ? 'left to right' : 'front to back'}: motors stalled`);
          d[lo] = size / 2 + b[key]; d[hi] = size / 2 - b[key];
          d[lo] = size / 2 + b[key];
        } else {   // a pad pushes the board along
          if (b[key] - size / 2 < -d[lo]) b[key] = -d[lo] + size / 2;
          if (b[key] + size / 2 > d[hi]) b[key] = d[hi] - size / 2;
        }
      }
    }
    this.clampD = d;
    // supply current: moving servos and stalled ones
    for (const m of this.m) if (m.on && m.us && Math.abs(this.target(m) - m.horn) > m.dead) cur += m.i < 4 ? 0.5 : 0.25;
    this.current = cur; this.peakCurrent = Math.max(this.peakCurrent, cur);
  }

  state(draw) {
    const s = {
      t: Math.round(this.t),
      motors: this.m.map(m => ({ on: m.on, us: Math.round(m.us), deg: +m.out.toFixed(2) })),
      needle: this.needle.map(n => ({ x: +n.xy[0].toFixed(2), y: +n.xy[1].toFixed(2), h: +n.h.toFixed(2) })),
      clamp: (this.clampD || []).map(v => +v.toFixed(2)),
      board: this.board && { cx: +this.board.cx.toFixed(2), cy: +this.board.cy.toFixed(2), w: this.board.w, h: this.board.h, rot: this.board.rot },
      gap: this.armsGapNow > 1e8 ? null : +this.armsGapNow.toFixed(1), minGap: this.minGap > 1e8 ? null : +this.minGap.toFixed(1), minGapAt: this.minGapAt,
      pushMs: this.pushMs || 0,
      current: +this.current.toFixed(2), peakCurrent: +this.peakCurrent.toFixed(2), faults: this.faults, events: this.events.length, measures: this.measures.length,
    };
    if (draw) {
      s.arms = this.arms.map((J, k) => J && Object.fromEntries(Object.entries(bodiesOf(J, k === 1)).map(([n, sl]) => {
        const all = sl.filter(Boolean).flatMap(x => x.P); return [n, hull2(all)];
      })));
      s.pads = this.board ? this.board.pads.map(p => this.padXY(p).map(v => +v.toFixed(2))) : [];
    }
    return s;
  }
}
function hull2(P) {
  P = P.map(p => [+p[0].toFixed(1), +p[1].toFixed(1)]).sort((a, b) => a[0] - b[0] || a[1] - b[1]);
  if (P.length < 3) return P;
  const cr = (o, a, b) => (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]), lo = [], up = [];
  for (const p of P) { while (lo.length >= 2 && cr(lo[lo.length - 2], lo[lo.length - 1], p) <= 0) lo.pop(); lo.push(p); }
  for (const p of P.reverse()) { while (up.length >= 2 && cr(up[up.length - 2], up[up.length - 1], p) <= 0) up.pop(); up.push(p); }
  return lo.slice(0, -1).concat(up.slice(0, -1));
}
module.exports = { World, ik, fk, PARK };
