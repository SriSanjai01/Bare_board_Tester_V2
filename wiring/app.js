// Wiring page of the Bare Board Tester V2: the breadboard plan, the circuit board and the same wires in the 3D model.
// wires.js holds every wire, board.js the places of the plugs on the circuit board. Nothing on this page talks to the tester.
const $ = id => document.getElementById(id), W = WIRING, COL = W.COL;
const STEPS = W.PARTS.flatMap(p => p.steps.map((s, i) => Object.assign(s, { part: p, i, id: s.a + '>' + s.b, text: W.text(s) })));
const FILES = '../Wiring_Board/', NBSP = '\u00a0';
let mode = 'bb', sel = null, step = 0, group = 'all';
let done = {}; try { done = JSON.parse(localStorage.getItem('v2wires')) || {}; } catch (e) {}
const save = () => { try { localStorage.setItem('v2wires', JSON.stringify(done)); } catch (e) {} };
const isDone = p => p.steps.every(s => done[s.id]), count = p => p.steps.filter(s => done[s.id]).length;
const partOf = id => W.PARTS.find(p => p.id === id), cableOf = ref => W.CABLES.find(c => c.ref === ref), current = () => (mode === 'bb' && sel ? sel.steps[step] : null);

// ---------- where things are, in hole steps of 2.54 mm: column 1..30 to the right, rows upwards from the gap in the middle
const ROW = { a: -5.5, b: -4.5, c: -3.5, d: -2.5, e: -1.5, f: 1.5, g: 2.5, h: 3.5, i: 4.5, j: 5.5 }, RAIL = { '3V3': -7.5, '0V': -8.5, '0Vu': 7.5, '5V': 8.5 };
// the ESP32 as it sits in its printed holder: USB on the left, you look at its pins
const ESP = [['3V3', 'GND', 'D15', 'D2', 'D4', 'RX2', 'TX2', 'D5', 'D18', 'D19', 'D21', 'RX0', 'TX0', 'D22', 'D23'], ['VIN', 'GND', 'D13', 'D12', 'D14', 'D27', 'D26', 'D25', 'D33', 'D32', 'D35', 'D34', 'VN', 'VP', 'EN']];
const espAt = n => (ESP[0].includes(n) ? [0, ESP[0].indexOf(n)] : [1, ESP[1].indexOf(n)]), hole = h => [+h.slice(1), ROW[h[0]]];
// every wire on a line gets a free hole of its own (the lines have no hole at 6, 12, 18, 24, 30)
const lineHole = {}; {
  const used = {}, want = (o, s) => {
    const [t, x, y] = o.split(':');
    if (t === 'B') return +x.slice(1) + (s.res ? (x === 'a17' ? -3 : 3) : 0);
    return { E: 1, L: 29, M: 28 }[t] || (t === 'A' ? 16 + 3 * x + (y === 'GND' ? 1 : 0) : x === 'L' ? 16 : 20);
  };
  for (const s of STEPS) for (const [k, o] of [['a', s.b], ['b', s.a]]) if (s[k][0] === 'L') {
    const l = s[k].slice(2), u = used[l] || (used[l] = new Set()), w = want(o, s), free = c => c > 0 && c < 30 && c % 6 && !u.has(c);
    for (let d = 0; d < 30; d++) { const c = [w + d, w - d].find(free); if (c) { u.add(c); lineHole[s.id + k] = c; break; } }
  }
}

// ---------- the drawing
const P = 18, X = c => 40 + P * c, Y = y => 196 - P * y, EX = 118, EY = [414, 482], RX = 652;
const esc = t => String(t).replace(/&/g, '&amp;').replace(/</g, '&lt;');
const BLOCKS = {
  P: () => ['5 V supply', 'about 10 A, mains side covered', [['+', '+V', COL.red], ['-', '−V', COL.black]]],
  C: () => ['Capacitor 1000 uF', '10 V or more', [['+', '+ long leg', COL.red], ['-', '− stripe', COL.black]]],
  M: () => ['Two screw strips', 'one for +5 V, one for GND', [['+', '+5 V strip', COL.red], ['-', 'GND strip', COL.black]]],
  S: g => ['Servo plug', W.SERVOS.find(s => s[0] === +g)[2], [['sig', 'orange: signal', COL.orange], ['+', 'red: +5 V', COL.red], ['-', 'brown: GND', '#7a4a22']]],
  A: c => ['Angle sensor ' + c, W.ANGLES[c][1] + '. OUT, GPO: free', [['VCC', 'VCC', COL.pink], ['GND', 'GND', COL.black], ['DIR', 'DIR', COL.black], ['SDA', 'SDA', COL.green], ['SCL', 'SCL', COL.teal]]],
  T: k => ['Touch sensor ' + (k === 'L' ? 'left' : 'right'), 'ITR9608', [['A', 'A (lamp +)', COL.orange], ['C', 'C (eye, signal)', COL.blue], ['K+E', 'K and E, joined', COL.black]]],
  N: k => ['Needle ' + (k === 'L' ? 'left' : 'right'), 'solder to the holder', [['', 'needle holder', COL.purple]]],
};
const blockKey = e => { const [t, x] = e.split(':'); return 'SATN'.includes(t) ? t + ':' + x : t; };
function blocks(steps, small) {   // the parts outside the breadboard, in a column on the right
  const keys = []; for (const s of steps) for (const e of [s.a, s.b]) if (!'EBL'.includes(e[0]) && !keys.includes(blockKey(e))) keys.push(blockKey(e));
  keys.sort((a, b) => 'PCMSATN'.indexOf(a[0]) - 'PCMSATN'.indexOf(b[0]));
  const at = {}, dy = small ? 12 : 24, head = small ? 17 : 44, foot = small ? 4 : 10, H = k => head + BLOCKS[k[0]](k.slice(2))[2].filter(p => !small || p[0] !== 'DIR').length * dy + foot;
  const total = keys.reduce((a, k) => a + H(k), 0) + (keys.length - 1) * (small ? 5 : 14), motor = steps.length < 9 && steps.some(s => s.a[0] === 'M' && s.b[0] === 'S'); let y = small ? 12 : motor ? 520 - total : Math.max(14, 196 - total / 2), out = '';
  for (const k of keys) {
    const [title, sub, all] = BLOCKS[k[0]](k.slice(2)), pins = all.filter(p => !small || p[0] !== 'DIR'), h = H(k);
    out += `<g class="blk"><rect x="${RX - 8}" y="${y}" width="216" height="${h}" rx="7"/><text x="${RX + 6}" y="${y + (small ? 12.5 : 19)}" class="${small ? 't2' : 't1'}">${esc(title)}</text>${small ? '' : `<text x="${RX + 6}" y="${y + 34}" class="t3">${esc(sub)}</text>`}`;
    pins.forEach(([p, name, color], i) => { const py = y + head + dy * (i + .5) - (small ? 1 : 2); at[k[0] + (k[1] || '') + (k.slice(2) || '') + (k[0] === 'N' ? '' : ':' + p)] = [RX, py]; out += `<circle cx="${RX}" cy="${py}" r="${small ? 3.6 : 5.5}" fill="${color}" stroke="var(--ink)" stroke-width=".8"/><text x="${RX + 13}" y="${py + (small ? 3.5 : 4.2)}" class="${small ? 't3' : 't2'}">${esc(small && k[0] === 'A' && p === 'GND' ? 'GND, joined with DIR' : name)}</text>`; });
    out += '</g>'; y += h + (small ? 5 : 14);
  }
  return { at, out };
}
const RES = { '1 kohm': ['#7a4a22', '#111', '#d93636', '#c9a227'], '100 ohm': ['#7a4a22', '#111', '#7a4a22', '#c9a227'], '10 kohm': ['#7a4a22', '#111', '#f08a1d', '#c9a227'] }, STRIPES = { '1 kohm': 'brown, black, red', '100 ohm': 'brown, black, brown', '10 kohm': 'brown, black, orange' };
function end2(s, k, at) {   // one end of a wire on the drawing: place and the direction in which the wire leaves
  const e = s[k], o = s[k === 'a' ? 'b' : 'a'], t = e[0], right = !'EBL'.includes(o[0]);
  if (t === 'E') { const [r, i] = espAt(e.slice(2)); return [EX + P * i, EY[r], 0, r ? 1 : -1]; }
  if (t === 'B' || t === 'L') { const [c, y] = t === 'B' ? hole(e.slice(2)) : [lineHole[s.id + k], RAIL[e.slice(2)]]; return [X(c), Y(y), right ? 1 : 0, right ? 0 : o[0] === 'E' ? 1 : 0]; }
  const p = at[e]; return p && [p[0], p[1], -1, 0];
}
function path2(s, at) {
  const p = end2(s, 'a', at), q = end2(s, 'b', at); if (!p || !q) return null;
  if (s.a === 'E:VIN') return { p, q, d: `M${p[0]} ${p[1]}C${p[0]} ${p[1] + 34} 18 ${p[1] + 34} 18 ${p[1] - 20}L18 ${q[1] + 22}C18 ${q[1]} 30 ${q[1]} ${q[0]} ${q[1]}` };
  if (s.a[0] === 'L' && s.b[0] === 'L') { const x = X(30) + 20; return { p, q, d: `M${p[0]} ${p[1]}C${x} ${p[1]} ${x} ${p[1]} ${x} ${p[1] - 30}L${x} ${q[1] + 30}C${x} ${q[1]} ${x} ${q[1]} ${q[0]} ${q[1]}` }; }
  const L = Math.hypot(p[0] - q[0], p[1] - q[1]), b = p[0] === RX && q[0] === RX ? 26 + L * .12 : Math.min(90, L * .42);
  return { p, q, d: `M${p[0]} ${p[1]}C${p[0] + p[2] * b} ${p[1] + p[3] * b} ${q[0] + q[2] * b} ${q[1] + q[3] * b} ${q[0]} ${q[1]}` };
}
function wire2(s, at, look) {   // look: '' normal, 'cur' the one to make now, 'pale'
  const w = path2(s, at); if (!w) return ''; const { p, q, d } = w, t = `<title>${esc(s.text)}</title>`;
  if (s.res) {
    const mx = (p[0] + q[0]) / 2, my = (p[1] + q[1]) / 2, a = Math.atan2(q[1] - p[1], q[0] - p[0]) * 180 / Math.PI, k = look === 'cur' ? 1.25 : 1;
    return `<g class="w ${look}">${t}<path d="M${p[0]} ${p[1]}L${q[0]} ${q[1]}" stroke="#8b9096" stroke-width="${look === 'cur' ? 3 : 2}"/><g transform="translate(${mx} ${my}) rotate(${a}) scale(${k})"><rect x="-14" y="-5" width="28" height="10" rx="4" fill="${COL.res}" stroke="#5c4a2c" stroke-width=".8"/>${RES[s.res].map((c, i) => `<rect x="${[-9.5, -4.5, .5, 7][i]}" y="-5" width="2.6" height="10" fill="${c}"/>`).join('')}</g></g>`;
  }
  const c = COL[s.color];
  return `<g class="w ${look}">${t}<path d="${d}" class="case" stroke-width="${look === 'cur' ? 9 : 5}"/><path d="${d}" stroke="${c}" stroke-width="${look === 'cur' ? 5 : 2.6}"/><circle cx="${p[0]}" cy="${p[1]}" r="${look === 'cur' ? 5 : 3}" fill="${c}"/><circle cx="${q[0]}" cy="${q[1]}" r="${look === 'cur' ? 5 : 3}" fill="${c}"/></g>`;
}
function board2() {   // the empty breadboard with the TCA9548A board, and the ESP32
  let o = `<rect x="${X(.2)}" y="${Y(9.4)}" width="${P * 30.6}" height="${P * 18.8}" rx="8" class="bb"/><rect x="${X(.2)}" y="${Y(.55)}" width="${P * 30.6}" height="${P * 1.1}" class="gap"/>`;
  for (const [l, y] of Object.entries(RAIL)) { const red = l === '3V3' || l === '5V', yy = Y(y) + (red ? -9 : 9); o += `<path d="M${X(.7)} ${yy}H${X(30.3)}" stroke="${red ? COL.red : COL.blue}" stroke-width="1.5"/>`; for (let c = 1; c < 30; c++) if (c % 6) o += `<rect x="${X(c) - 2.6}" y="${Y(y) - 2.6}" width="5.2" height="5.2" rx="1" class="hole"/>`; }
  for (const [r, y] of Object.entries(ROW)) { for (let c = 1; c <= 30; c++) o += `<rect x="${X(c) - 2.6}" y="${Y(y) - 2.6}" width="5.2" height="5.2" rx="1" class="hole"/>`; for (const x of [.2, 30.8]) o += `<text x="${X(x) + (x < 1 ? 6 : -6)}" y="${Y(y) + 3.6}" class="t4 m">${r}</text>`; }
  for (const c of [1, 5, 10, 15, 20, 25, 30]) for (const y of [6.35, -6.35]) o += `<text x="${X(c)}" y="${Y(y) + 3.6}" class="t4 m">${c}</text>`;
  for (const [l, t, y] of [['3V3', '3.3 V', -7.5], ['0V', 'GND', -8.5], ['0Vu', 'GND', 7.5], ['5V', '5 V', 8.5]]) o += `<text x="${X(30.8) + 6}" y="${Y(y) + 4}" class="t3" style="fill:${l[0] === '0' ? 'var(--acc)' : 'light-dark(#c22d2d,#ff7d7d)'}">${t}</text>`;
  const T = W.TCA, x0 = X(T.col - .7), x1 = X(T.col + 11.7);
  o += `<g><rect x="${x0}" y="${Y(4.75)}" width="${x1 - x0}" height="${P * 8}" rx="5" fill="#14407e" stroke="#0b2750"/><rect x="${X(8.5) - 26}" y="${Y(.95) - 9}" width="52" height="27" rx="2" fill="#1b1d21"/><text x="${X(8.5)}" y="${Y(.95) + 8}" class="t3 m" style="fill:#fff">TCA9548A</text>`;
  T.low.forEach((n, i) => { const x = X(T.col + i), y = Y(ROW.d); o += `<circle cx="${x}" cy="${y}" r="4" fill="#e8c65a" stroke="#6b5510" stroke-width=".7"/><text transform="translate(${x + 3.4} ${y - 8}) rotate(-90)" class="t4" style="fill:#fff">${n}</text>`; });
  T.up.forEach((n, i) => { const x = X(T.col + i), y = Y(4); o += `<circle cx="${x}" cy="${y}" r="4" fill="#e8c65a" stroke="#6b5510" stroke-width=".7"/><text transform="translate(${x + 3.4} ${y + 8}) rotate(-90)" text-anchor="end" class="t4" style="fill:#fff">${n}</text>`; });
  o += '</g>';
  o += `<rect x="${EX - 34}" y="${EY[0] - 11}" width="${P * 14 + 46}" height="${EY[1] - EY[0] + 22}" rx="6" fill="light-dark(#2a2d33,#33363c)"/><rect x="${EX - 48}" y="${(EY[0] + EY[1]) / 2 - 15}" width="26" height="30" rx="3" fill="#a9afb6"/><text transform="translate(${EX - 32} ${(EY[0] + EY[1]) / 2 + 11}) rotate(-90)" class="t4" style="fill:#111">USB</text>`;
  ESP.forEach((l, r) => l.forEach((n, i) => { const x = EX + P * i, y = EY[r]; o += `<rect x="${x - 3.6}" y="${y - 3.6}" width="7.2" height="7.2" rx="1.2" fill="#e8c65a"/><text transform="translate(${x + 3.6} ${y + (r ? -8 : 8)}) rotate(-90)" text-anchor="${r ? 'start' : 'end'}" class="t4" style="fill:#fff">${n}</text>`; }));
  return o + `<text x="${EX + P * 7}" y="${(EY[0] + EY[1]) / 2 + 3.4}" class="t4 m" style="fill:#ffd479">ESP32 in its holder: the pins point at you</text>`;
}
const pill = (x, y, t) => { const w = t.length * 7.2 + 14; return `<g class="pill"><rect x="${x - w / 2}" y="${y - 10}" width="${w}" height="20" rx="10"/><text x="${x}" y="${y + 4.4}" class="m">${esc(t)}</text></g>`; };
function drawPlan() {
  const box = $('plan'); document.body.dataset.mode = mode; if (sel) document.body.dataset.sel = 1; else delete document.body.dataset.sel; box.hidden = mode === 'all'; if (mode === 'all') return;
  if (mode === 'pcb') {
    if (!box.querySelector('.pic')) box.innerHTML = `<div class="pic"><img src="${window.BOARD_PICTURE || FILES + 'Wiring_Board_top.jpg?v=3'}" alt="The wiring board from the parts side, with the names of all plugs" width="1200" height="1200">${W.CABLES.map(c => { const b = BOARD.plugs[c.ref]; return `<button style="left:${100 * (b.x - b.w / 2) / BOARD.w}%;top:${100 * (b.y - b.h / 2) / BOARD.h}%;width:${100 * b.w / BOARD.w}%;height:${100 * b.h / BOARD.h}%" data-ref="${c.ref}" aria-label="${c.ref}: ${esc(c.title)}" title="${c.ref}: ${esc(c.title)}"></button>`; }).join('')}</div>`;
    for (const b of box.querySelectorAll('[data-ref]')) { b.setAttribute('aria-pressed', !!sel && sel.ref === b.dataset.ref); b.classList.toggle('ok', !!done[b.dataset.ref]); }
    return;
  }
  const cur = current(), at = blocks(sel ? sel.steps : STEPS.filter(s => s.part.id.match(/angle|touch|probe/)), !sel);
  let w = ''; for (const s of STEPS) if (!sel || (s.part !== sel && done[s.id])) w += wire2(s, at.at, sel ? 'pale' : '');
  if (sel) { for (const s of sel.steps) if (s !== cur) w += wire2(s, at.at, done[s.id] ? '' : 'todo'); w += wire2(cur, at.at, 'cur'); }
  let marks = ''; if (cur) for (const k of ['a', 'b']) { const e = cur[k], p = end2(cur, k, at.at); marks += `<circle cx="${p[0]}" cy="${p[1]}" r="10" class="mark"/>`; if (e[0] === 'B') marks += pill(p[0], p[1] + (ROW[e[2]] > 0 ? -21 : 22), e.slice(2)); if (e[0] === 'E') marks += pill(p[0], p[1] + (espAt(e.slice(2))[0] ? 23 : -23), e.slice(2)); }
  const kind = sel ? sel.id.replace(/[\dLR]+$/, '') : '', v = { servo: [66, 268, 800, 262], angle: [8, 6, 858, 376] }[kind] || [8, 6, 858, 520];
  box.innerHTML = `<svg viewBox="${v.join(' ')}" role="img" aria-label="${esc(cur ? 'Breadboard plan. Now: ' + cur.text : 'Breadboard plan with all wires of the sensors and probes')}" style="--r:${v[2] / v[3]}">${board2()}${at.out}${w}${marks}</svg>`;
  if (cur && box.scrollWidth > box.clientWidth + 4) { const p = end2(cur, 'b', at.at), k = box.firstChild.getBoundingClientRect().width / v[2]; box.scrollLeft = (p[0] - v[0]) * k - box.clientWidth / 2; }
}
$('plan').addEventListener('click', e => { const b = e.target.closest('[data-ref]'); if (b) pick(cableOf(b.dataset.ref)); });

// ---------- the 3D view: the machine from the CAD model, the parts beside it and the wires. Drawn only when something changes
let gl = null; const tips = [], V = (x, y, z) => new THREE.Vector3(x, y, z);
try { gl = start3D(); } catch (e) { console.warn('no 3D view', e); $('view').classList.add('off'); }
function start3D() {
  const view = $('view'), renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true }), scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(32, 1, 5, 6000); camera.up.set(0, 0, 1);
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2)); view.prepend(renderer.domElement);
  const controls = new THREE.OrbitControls(camera, renderer.domElement); controls.minDistance = 60; controls.maxDistance = 2600;
  scene.add(new THREE.HemisphereLight(0xf4f6fa, 0x6b7280, 2.1)); const sun = new THREE.DirectionalLight(0xffffff, 1.9); sun.position.set(-300, -420, 800); scene.add(sun);
  const g = { view, renderer, scene, camera, controls, dirty: true, parts: {}, meshes: [], wires: [], fade: .22, fly: null };
  controls.addEventListener('change', () => { g.dirty = true; }); controls.addEventListener('start', () => { g.fly = null; });
  // the parts beside the machine: breadboard, screw strips, capacitor, supply, circuit board
  const mat = (c, o = {}) => new THREE.MeshStandardMaterial({ color: c, roughness: .6, ...o }), box = (n, x, y, z, w, d, h, m, set) => { const b = new THREE.Mesh(new THREE.BoxGeometry(w, d, h), m); b.position.set(x, y, z + h / 2); b.name = n; set.add(b); return b; };
  g.sets = { bb: new THREE.Group(), pcb: new THREE.Group() }; for (const k in g.sets) scene.add(g.sets[k]);
  const face = (w, h, draw) => { const c = document.createElement('canvas'), k = 12; c.width = w * k; c.height = h * k; const x = c.getContext('2d'); x.scale(k, k); draw(x); const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t; };
  const M = 2.54, BB = g.BB = { x: -92, y: -262, z: 8.5 }, holes = face(84, 55, x => {
    x.fillStyle = '#f7f6f1'; x.fillRect(0, 0, 84, 55); x.fillStyle = '#dcdad2'; x.fillRect(0, 26, 84, 3); x.fillStyle = '#3a3d42';
    const dot = (c, y) => x.fillRect(42 + (c - 15.5) * M - .55, 27.5 - y * M - .55, 1.1, 1.1);
    for (const y of Object.values(ROW)) for (let c = 1; c <= 30; c++) dot(c, y); for (const y of Object.values(RAIL)) for (let c = 1; c < 30; c++) if (c % 6) dot(c, y);
    for (const [l, y] of Object.entries(RAIL)) { x.fillStyle = l[0] === '0' ? COL.blue : COL.red; x.fillRect(3, 27.5 - y * M + (l[0] === '0' ? 1.2 : -1.5), 78, .35); }
  });
  const side = mat(0xf2f1ec); box('BREADBOARD', BB.x, BB.y, 0, 84, 55, 8.5, [side, side, side, side, mat(0xffffff, { map: holes }), side], g.sets.bb);
  const names = face(32, 21, x => { x.fillStyle = '#14407e'; x.fillRect(0, 0, 32, 21); x.fillStyle = '#1b1d21'; x.fillRect(11, 7, 10, 6); x.fillStyle = '#fff'; x.font = '1.6px sans-serif'; W.TCA.low.forEach((n, i) => { x.save(); x.translate(2.6 + i * M, 16.5); x.rotate(-Math.PI / 2); x.fillText(n, 0, 0); x.restore(); }); x.fillStyle = '#e8c65a'; for (let i = 0; i < 12; i++) for (const y of [1.6, 18.6]) { x.beginPath(); x.arc(2.03 + i * M, y, .8, 0, 7); x.fill(); } });
  const blue = mat(0x14407e); box('TCA', BB.x + (8.5 - 15.5) * M, BB.y + .75 * M, 11, 32, 21, 1.6, [blue, blue, blue, blue, mat(0xffffff, { map: names }), blue], g.sets.bb);
  for (const s of STEPS) if (s.res) { const p = V(...hole3(s, 'a')), q = V(...hole3(s, 'b')), r = new THREE.Mesh(new THREE.CylinderGeometry(1.15, 1.15, 6.3, 14), mat(0xd9b98a)); r.position.copy(p).add(q).multiplyScalar(.5); r.position.z = BB.z + 2.6; r.quaternion.setFromUnitVectors(V(0, 1, 0), q.clone().sub(p).setZ(0).normalize()); g.sets.bb.add(r); }
  box('M:+', 60, -238, 0, 96, 12, 13, mat(0xc43a3a), g.sets.bb); box('M:-', 60, -262, 0, 96, 12, 13, mat(0x2a2e35), g.sets.bb);
  for (let i = 0; i < 13; i++) for (const y of [-238, -262]) { const c = new THREE.Mesh(new THREE.CylinderGeometry(2.2, 2.2, 1, 14), mat(0xc9ced4, { metalness: .5, roughness: .35 })); c.rotation.x = Math.PI / 2; c.position.set(17 + i * 7.2, y, 13.4); g.sets.bb.add(c); }
  const cap = new THREE.Mesh(new THREE.CylinderGeometry(5, 5, 16, 24), mat(0x1f4fa3)); cap.rotation.x = Math.PI / 2; cap.position.set(128, -222, 8); cap.name = 'C'; g.sets.bb.add(cap);
  for (const k in g.sets) { box('PSU', 196, -262, 0, 82, 99, 30, mat(0xa3abb4, { metalness: .4, roughness: .45 }), g.sets[k]); box('', 196, -218, 30, 60, 9, 3, mat(0x2a2e35), g.sets[k]); }
  const PC = g.PC = { x: 20, y: -268, z: 9.6 }, green = mat(0x2c4a35), pic = new THREE.TextureLoader().load(window.BOARD_PICTURE || FILES + 'Wiring_Board_top.jpg?v=3', () => { g.dirty = true; }); pic.colorSpace = THREE.SRGBColorSpace; pic.anisotropy = 8;
  box('PCB', PC.x, PC.y, 8, BOARD.w, BOARD.h, 1.6, [green, green, green, green, mat(0xffffff, { map: pic }), green], g.sets.pcb);
  for (const r in BOARD.plugs) { const b = BOARD.plugs[r]; box(r, ...board3(r), PC.z, b.w - .4, b.h - .4, r === 'J19' ? 10 : 8.5, mat(r === 'J19' ? 0x3f9d63 : 0x24272c), g.sets.pcb); }
  for (const x of [-45.5, 45.5]) for (const y of [-45.5, 45.5]) { const s = new THREE.Mesh(new THREE.CylinderGeometry(2.8, 2.8, 8, 6), mat(0xc9ced4)); s.rotation.x = Math.PI / 2; s.position.set(PC.x + x, PC.y + y, 4); g.sets.pcb.add(s); }
  function board3(r) { const b = BOARD.plugs[r]; return [PC.x + b.x - BOARD.w / 2, PC.y - b.y + BOARD.h / 2]; }
  function hole3(s, k) { const e = s[k], [c, y] = e[0] === 'B' ? hole(e.slice(2)) : [lineHole[s.id + k], RAIL[e.slice(2)]]; return [g.BB.x + (c - 15.5) * M, g.BB.y + y * M, g.BB.z]; }
  // one end of a wire: place and the direction in which it leaves
  const OFF = { sig: -3, '+': 0, '-': 3, VCC: -8, GND: -3, DIR: -5.5, SDA: 3, SCL: 8, A: -4, C: 0, 'K+E': 4 };
  g.end = (s, k) => {
    const e = s[k], [t, x, y] = e.split(':'), up = V(0, 0, 1), on = (n, dx = 0, dy = 0) => { const b = g.box(n), c = b.getCenter(V()); return [V(c.x + dx, c.y + dy, b.max.z), up]; };
    if (t === 'E') { const [r, i] = espAt(x); return [V(-121.78 + M * i, -174.1, r ? 27.55 : 52.95), V(0, -1, r ? -.1 : .1)]; }
    if (t === 'B' || t === 'L') return [V(...hole3(s, k)), up];
    if (t === 'M') { const n = STEPS.filter(q => q.a === e || q.b === e).indexOf(s); return [V(17 + n * 7.2, x === '+' ? -238 : -262, 13.8), up]; }
    if (t === 'P') return [V(196 + (x === '+' ? -12 : 12), -218, 33), up]; if (t === 'C') return [V(128 + (x === '+' ? -2 : 2), -222, 16), up];
    if (t === 'S' && +x >= 13 && [13, 25, 26, 27].includes(+x)) { const b = g.box(s.part.model), c = b.getCenter(V()); return [V(c.x + OFF[y], c.y, b.min.z), V(0, 0, -1)]; }   // clamp motors: from below, under the deck
    return on(s.part.model, OFF[y] || 0, t === 'A' ? ('SDA SCL DIR'.includes(y) ? -9 : 9) : 0);
  };
  g.plug = c => { const [x, y] = board3(c.ref), b = g.box(c.model === 'PSU' ? 'PSU' : c.model), m = b.getCenter(V()), low = /clamp/.test(c.model); return [[V(x, y, PC.z + 9), V(0, 0, 1)], c.model === 'PSU' ? [V(196, -218, 33), V(0, 0, 1)] : [V(m.x, m.y, low ? b.min.z : b.max.z), V(0, 0, low ? -1 : 1)]]; };
  g.box = n => { const o = g.parts[n] || g.parts[n.replace(/ /g, '_')] || g.sets.bb.getObjectByName(n) || g.sets.pcb.getObjectByName(n); if (!o) throw new Error('not in the 3D model: ' + n); return new THREE.Box3().setFromObject(o); };
  const tube = (p, q, r, color, lift, data) => {
    const L = p[0].distanceTo(q[0]), b = L < 30 ? 3 + L * .5 : Math.min(190, L * .5) * lift, c = new THREE.CubicBezierCurve3(p[0], p[0].clone().addScaledVector(p[1], b), q[0].clone().addScaledVector(q[1], b), q[0]);
    const m = new THREE.Mesh(new THREE.TubeGeometry(c, L < 30 ? 14 : 44, r, 7, false), mat(color, { emissive: color, emissiveIntensity: .18 })); m.userData = data; scene.add(m); g.wires.push(m); return m;
  };
  g.build = () => {
    STEPS.forEach((s, i) => { if (!s.res) tube(g.end(s, 'a'), g.end(s, 'b'), s.group === 'power' ? 1.15 : .8, COL[s.color], .8 + (i % 5) * .08, { mode: 'bb', step: s, group: s.group, text: s.text }); });
    W.CABLES.forEach((c, i) => tube(...g.plug(c), c.ref === 'J19' ? 2.2 : 1.6, COL[c.color], .8 + (i % 5) * .08, { mode: 'pcb', cable: c, group: c.group, text: `${c.ref}: ${c.title}` }));
    g.ready = true; update3D(true);
  };
  const ball = () => { const b = new THREE.Mesh(new THREE.SphereGeometry(1, 20, 14), new THREE.MeshBasicMaterial({ color: 0xff2d55, transparent: true, opacity: .85, depthTest: false })); b.renderOrder = 9; b.visible = false; scene.add(b); return b; }; g.balls = [ball(), ball()];
  const get = window.MODEL_B64 ? Promise.resolve(Uint8Array.from(atob(window.MODEL_B64), c => c.charCodeAt(0)).buffer) : fetch('../3D_Model/model.glb?v=7').then(r => { if (!r.ok) throw new Error('model ' + r.status); return r.arrayBuffer(); });
  get.then(buf => new THREE.GLTFLoader().parse(buf, '', m => {
    for (const n of m.scene.children[0].children) { g.parts[n.name] = n; n.traverse(o => { if (o.isMesh) { o.geometry.computeVertexNormals(); o.material = o.material.clone(); Object.assign(o.material, { side: THREE.DoubleSide, flatShading: true, roughness: .62, metalness: .04 }); o.userData.part = n.name; g.meshes.push(o); } else if (o.isLine || o.isLineSegments) { o.material = new THREE.LineBasicMaterial({ color: 0x1b2027, transparent: true, opacity: .2 }); o.userData.part = n.name; g.meshes.push(o); } }); }
    scene.add(m.scene); g.model = m.scene; m.scene.updateMatrixWorld(true); g.build();
  }, fail)).catch(fail);
  function fail(e) { console.error(e); const d = document.createElement('p'); d.className = 'nope'; d.textContent = 'The 3D model could not be loaded. The plan and the steps work without it.'; view.append(d); }
  const size = () => { const w = view.clientWidth, h = view.clientHeight; if (!w || !h) return; renderer.setSize(w, h); camera.aspect = w / h; camera.updateProjectionMatrix(); g.dirty = true; }; new ResizeObserver(size).observe(view); size();
  camera.position.set(-330, -1050, 760); controls.target.set(0, -70, 40); controls.update();
  const calm = matchMedia('(prefers-reduced-motion:reduce)').matches; g.to = (centre, radius) => { const dir = camera.position.clone().sub(controls.target).normalize(), dist = Math.max(130, radius / Math.sin(16 * Math.PI / 180) * Math.max(1, 1 / camera.aspect)); if (dir.z < .25) dir.setZ(.5).normalize(); g.fly = { t0: calm ? -1e9 : performance.now(), a: controls.target.clone(), b: centre, p: camera.position.clone(), q: centre.clone().addScaledVector(dir, dist) }; };
  (function loop() {
    requestAnimationFrame(loop); const f = g.fly; if (f) { const t = Math.min(1, (performance.now() - f.t0) / 600), k = t * t * (3 - 2 * t); controls.target.lerpVectors(f.a, f.b, k); camera.position.lerpVectors(f.p, f.q, k); controls.update(); if (t >= 1) g.fly = null; g.dirty = true; }
    if (!g.dirty || document.hidden) return; g.dirty = false; renderer.render(scene, camera); const w = view.clientWidth, h = view.clientHeight; for (const t of tips) { const p = t.at.clone().project(camera); t.el.style.transform = `translate(${(p.x + 1) / 2 * w + 8}px,${(1 - p.y) / 2 * h + t.dy}px)`; t.el.style.visibility = p.z < 1 ? 'visible' : 'hidden'; }
  })();
  // point at a wire: its name; click: go to it
  const ray = new THREE.Raycaster(), hit = e => { const r = renderer.domElement.getBoundingClientRect(); ray.setFromCamera(new THREE.Vector2((e.clientX - r.left) / r.width * 2 - 1, 1 - (e.clientY - r.top) / r.height * 2), camera); const h = ray.intersectObjects(g.wires.filter(w => w.visible), false)[0]; return h && h.object.userData; };
  let down = null; renderer.domElement.addEventListener('pointerdown', e => { down = [e.clientX, e.clientY]; });
  renderer.domElement.addEventListener('pointermove', e => { const h = e.buttons ? null : hit(e), t = $('tip'); t.style.display = h ? 'block' : 'none'; renderer.domElement.style.cursor = h ? 'pointer' : 'grab'; if (h) { t.textContent = h.text; t.style.left = Math.min(e.clientX + 14, innerWidth - 350) + 'px'; t.style.top = e.clientY + 16 + 'px'; } });
  renderer.domElement.addEventListener('pointerleave', () => { $('tip').style.display = 'none'; });
  renderer.domElement.addEventListener('pointerup', e => { if (!down || Math.hypot(e.clientX - down[0], e.clientY - down[1]) > 5) return; const h = hit(e); if (!h) return; if (h.step) { if (mode === 'all') setMode('bb'); pick(h.step.part, h.step.i); } else pick(h.cable); });
  return g;
}
const camera3 = () => $('view').clientWidth / $('view').clientHeight;
function label3(at, text, color, dy = -24) { const el = document.createElement('div'); el.className = 'lab'; el.style.setProperty('--c', color); el.textContent = text; $('labels').append(el); tips.push({ el, at, dy }); }
function update3D(move) {
  const g = gl; if (!g || !g.ready) return; const cur = current(), pcb = mode === 'pcb', wide = mode === 'all';
  g.sets.bb.visible = !pcb; g.sets.pcb.visible = pcb;
  const model = sel && sel.model, esp = 'ESP32';
  for (const o of g.meshes) {
    const n = o.userData.part.replace(/_/g, ' '), me = n === model || (!pcb && !!sel && n.startsWith(esp) && sel.steps.some(s => s.a[0] === 'E' || s.b[0] === 'E')), op = me ? 1 : g.fade; o.visible = op > 0 && !(pcb && n === 'ESP32 DevKit V1');
    if (o.isMesh) { const m = o.material; m.transparent = op < 1; m.opacity = op; m.depthWrite = op >= 1 || op > .6; m.emissive.set(n === model ? 0x1f6feb : 0); m.emissiveIntensity = n === model ? .35 : 0; m.needsUpdate = true; } else o.material.opacity = op < 1 ? .2 * op + .02 : .35;
  }
  for (const w of g.wires) { const d = w.userData; w.visible = wide ? d.mode === 'bb' && (group === 'all' || group === d.group) : d.mode === mode && (!sel || (pcb ? d.cable === sel : d.step.part === sel || (d.step === cur))); const hot = cur ? d.step === cur : pcb && d.cable === sel; w.material.emissiveIntensity = hot ? .7 : .18; w.material.transparent = !!cur && !hot; w.material.opacity = cur && !hot ? .45 : 1; w.material.needsUpdate = true; }
  tips.length = 0; $('labels').textContent = ''; let ends = null;
  if (cur) { ends = ['a', 'b'].map(k => g.end(cur, k)[0]); const s = e => W.name(e).replace(/^ESP32 pin /, '').replace(/ \(.*/, ''); label3(ends[0], s(cur.a), COL[cur.color], 6); label3(ends[1], s(cur.b), COL[cur.color], -30); }
  else if (pcb && sel) { ends = g.plug(sel).map(p => p[0]); label3(ends[0], sel.ref, COL[sel.color], 6); label3(ends[1], sel.title, COL[sel.color], -30); }
  else for (const [n, t] of pcb ? [['PCB', 'Your circuit board'], ['PSU', '5 V supply']] : [['BREADBOARD', 'Breadboard'], ...(g.view.clientWidth > 600 ? [['M:+', '+5 V strip'], ['M:-', 'GND strip']] : []), ['PSU', '5 V supply'], ['ESP32 DevKit V1', 'ESP32']]) { const b = g.box(n), c = b.getCenter(V()); c.z = b.max.z; label3(c, t, COL.blue, n === 'M:-' ? 10 : -24); }
  g.balls.forEach((b, i) => { b.visible = !!ends; if (ends) { b.position.copy(ends[i]); b.scale.setScalar(ends[0].distanceTo(ends[1]) < 60 ? 1.4 : 3.2); } });
  for (const b of document.querySelectorAll('[data-fade]')) b.setAttribute('aria-pressed', +b.dataset.fade === g.fade);
  if (move) { if (ends) { const c = ends[0].clone().add(ends[1]).multiplyScalar(.5), r = ends[0].distanceTo(ends[1]) / 2; g.to(c, r < 40 ? r * 1.25 + 30 : r * 1.15 + 60); } else g.to(V(10, -90, 40), camera3() > 1.7 ? 245 : 330); }
  g.dirty = true;
}
for (const b of document.querySelectorAll('[data-fade]')) b.onclick = () => { if (gl) { gl.fade = +b.dataset.fade; update3D(); } };

// ---------- the panel on the right
const dot = c => `<i class="dot" style="background:${COL[c]}"></i>`, NAME = { red: 'red', black: 'black', orange: 'orange', yellow: 'yellow', green: 'green', teal: 'turquoise', purple: 'purple', blue: 'blue', pink: 'pink' };
const link = (href, text) => `<a class="btn" href="${window.BOARD_PICTURE ? 'https://srisanjai01.github.io/Bare_board_Tester_V2/Wiring_Board/' + href : FILES + href}" target="_blank" rel="noopener">${text}</a>`;
function panel() {
  for (const b of document.querySelectorAll('[data-mode]')) if (b.tagName === 'BUTTON') b.setAttribute('aria-selected', b.dataset.mode === mode);
  const p = $('panel'); p.innerHTML = mode === 'all' ? panelAll() : mode === 'pcb' ? panelBoard() : sel ? panelPart() : panelList();
}
function panelList() {
  const n = STEPS.filter(s => done[s.id]).length; let kind = '', list = '';
  for (const p of W.PARTS) { if (p.kind !== kind) { kind = p.kind; list += `<h3>${kind}</h3>`; } const c = count(p); list += `<button class="comp ${isDone(p) ? 'full' : ''}" data-part="${p.id}"><span><b>${p.title}</b><small>${p.sub}</small></span><em>${isDone(p) ? '✓' : `${c}/${p.steps.length}`}</em></button>`; }
  return `<div class="box"><b>First:</b> USB cable out, 5 V supply unplugged from the mains. Keep it so until every wire is in.</div>
<div class="row"><button class="go grow" data-do="start">${n === 0 ? 'Start with wire 1' : n < STEPS.length ? 'Go on with the next wire' : 'All wires done: look again'}</button>${n ? '<button data-do="clear">Clear the ticks</button>' : ''}</div>
<div class="bar" role="progressbar" aria-valuemin="0" aria-valuemax="${STEPS.length}" aria-valuenow="${n}" aria-label="Wires done"><i style="width:${100 * n / STEPS.length}%"></i></div><p class="soft" style="margin:4px 0 12px">${n} of ${STEPS.length} wires done. Your ticks stay in this browser.</p>
<details><summary>What you need</summary><ul><li>Breadboard with 400 holes or more. The plan uses columns 1 to 30.</li><li>19 jumper wires female to male: from the ESP32 pins to the breadboard and to the servo plugs</li><li>6 short wires for the breadboard</li><li>2 screw strips with 13 places each, all places of a strip joined: one for +5 V, one for GND</li><li>Thick wire: 18 AWG from the supply, 22 AWG or thicker to the motors</li><li>Resistors: 2 × 1 kohm, 2 × 100 ohm, 2 × 10 kohm. Capacitor 1000 uF, 10 V or more</li><li>Soldering iron for the sensors and needle holders, and a multimeter</li></ul></details>
<details><summary>Why the motors do not run over the breadboard</summary><p class="soft">The small springs in a breadboard are good for <a href="https://forum.digikey.com/t/breadboard-current-limitations-with-terminal-block-alternatives/38009" target="_blank" rel="noopener">about 1 A</a>. The ten motors together can take several amperes. So red and brown go to the screw strips, and only the thin signal wires use the breadboard or the ESP32.</p></details>
<details><summary>Before you switch on</summary><ol><li>USB and supply still out. Set the multimeter to beep.</li><li>+5 V strip to GND strip: no lasting beep. One short beep is the capacitor.</li><li>Each red line to a blue line: no beep. Lower red to upper red line: no beep.</li><li>GND strip to a blue line: beep. This is the common ground, nothing works without it.</li><li>Plug in USB only. Put the firmware on with Flash &amp; test and check the sensors in the dashboard.</li><li>Only then switch on the 5 V supply, with a hand at its switch.</li></ol></details>${list}`;
}
function panelPart() {
  const s = current(), all = sel.steps, n = W.PARTS.indexOf(sel), next = W.PARTS[n + 1];
  const colour = s.res ? `${s.res}. Stripes: ${STRIPES[s.res]}, gold` : `${dot(s.color)}${NAME[s.color]}${s.b.endsWith(':sig') ? ' in the drawing. On the plug it is the orange wire' : s.b.startsWith('S:') && s.b.endsWith('-') ? ' in the drawing. On the plug it is the brown wire' : ', or any colour you have'}`;
  return `<div class="row"><button data-do="list">← All parts</button><span class="grow"></span><span class="soft">part ${n + 1} of ${W.PARTS.length}</span></div>
<div style="margin-top:12px"><h2>${sel.title}</h2><p class="soft" style="margin:2px 0 0">${sel.sub}</p></div>
<div class="now" role="status"><div class="n">Wire ${step + 1} of ${all.length}</div><dl><dt>From</dt><dd>${W.name(s.a)}</dd><dt>To</dt><dd>${W.name(s.b)}${s.pin ? `<br><small class="soft">this is ${s.pin} of the TCA9548A</small>` : ''}</dd><dt>${s.res ? 'Resistor' : 'Wire'}</dt><dd style="font-weight:450">${colour}</dd>${s.a[0] === 'L' || s.b[0] === 'L' ? '<dt></dt><dd class="soft" style="font-weight:400">Any free hole of the line is right.</dd>' : ''}</dl>
<div class="row" style="margin-top:10px"><button data-do="prev" ${step ? '' : 'disabled'}>Back</button><button class="go grow" data-do="next">${done[s.id] ? 'Next' : 'Done, next'}</button></div></div>
<div class="box info">${sel.tip}</div>
<ol class="steps">${all.map((q, i) => `<li class="${i === step ? 'cur' : ''} ${done[q.id] ? 'ok' : ''}"><input type="checkbox" data-tick="${i}" ${done[q.id] ? 'checked' : ''} aria-label="Done: ${esc(q.text)}"><button data-step="${i}">${dot(q.color)}${q.text}</button></li>`).join('')}</ol>
${next ? `<div class="row" style="margin-top:12px"><span class="grow"></span><button data-part="${next.id}">Next part: ${next.title} →</button></div>` : ''}`;
}
function panelBoard() {
  const n = W.CABLES.filter(c => done[c.ref]).length;
  return `${sel ? `<div class="now" role="status"><div class="n">Plug ${sel.ref}</div><h2>${sel.title}</h2><p class="soft" style="margin:4px 0 0">${sel.how}.</p><div class="row" style="margin-top:10px"><button data-do="list">Show all</button><button class="go grow" data-do="plugged">${done[sel.ref] ? 'Next plug' : 'Plugged in, next'}</button></div></div>` : ''}
<div class="box"><b>Not built yet.</b> KiCad reports 0 errors, and a program compared every connection with the breadboard plan and the firmware. Get the breadboard working first: then you know that your parts are good.</div>
<p>One board of 99 × 99 mm holds the ESP32, the TCA9548A board and all resistors. It has only one copper layer, so a college lab can make it. GND is one copper area without tracks. Every motor and sensor gets its own plug. It lies beside the machine on four M3 spacers, so the ESP32 moves out of its printed holder.</p>
<div class="row">${link('Copper_1to1.pdf', 'Copper sheet for the lab')}${link('Parts_Plan.pdf', 'Parts plan')}${link('Schematic.pdf', 'Schematic')}${link('Wiring_Board_Gerber.zip', 'Gerber zip')}${link('Parts_List.csv', 'Parts list')}${link('Wiring_Board_KiCad.zip', 'KiCad files')}</div>
<details style="margin-top:14px"><summary>Measure this before you make it</summary><ol><li>ESP32: distance between its two pin rows, middle to middle. The board takes 25.4 mm and 22.9 mm. ESP32 boards differ, and any other distance does not fit.</li><li>ESP32: with USB at the bottom and the chip up, the left row must read EN … VIN and the right row D23 … 3V3, as in the picture.</li><li>TCA9548A board: 12 pins in each row, rows 17.8 or 15.2 mm apart, VIN at the lower left.</li><li>The cable plugs: compare the order of the names on the board with your sensors before you make the cables.</li></ol></details>
<details><summary>Make it in the lab, or order it</summary><ul><li><b>Print</b> the copper sheet at 100 % and measure the frame: it must be 99 mm. Black is the copper that stays. The printed side goes onto the copper. If the print has to face up, take the <a href="${window.BOARD_PICTURE ? 'https://srisanjai01.github.io/Bare_board_Tester_V2/Wiring_Board/' : FILES}Copper_1to1_mirrored.pdf" target="_blank" rel="noopener">mirrored sheet</a>. On the finished copper you can read BARE BOARD TESTER V2.</li><li><b>Tracks</b> are at least 1 mm wide, gaps at least 0.6 mm.</li><li><b>Drill</b> 1.0 mm for all pins, 1.5 mm for D1 and J19, 3.2 mm for the four corners.</li><li><b>Names:</b> a board from the lab has none. Print the parts plan at 100 % and glue it on the side without copper before you drill.</li><li><b>Order</b> or mill it with the Gerber zip: 1 layer, copper on the bottom side, 99.06 × 99.06 mm, 1.6 mm thick.</li></ul></details>
<details><summary>Solder in this order</summary><ol><li>The only wire bridge, W1: a bare wire that lies flat under the ESP32</li><li>Resistors R1 to R6. Leave RN1 empty</li><li>Diode D1: its stripe points away from the edge of the board</li><li>Sockets for the ESP32 and the TCA9548A board. Use the pair of rows that fits</li><li>Pin rows J1 to J18, capacitor C1 (long leg away from the edge of the board), screw terminal J19</li><li>Multimeter: +5V to GND at J19 must not beep. A very short beep while C1 charges is fine. Then plug in the two boards</li></ol></details>
<h3>Plugs · ${n} of ${W.CABLES.length} done</h3>
${W.CABLES.map(c => `<div class="plug ${sel === c ? 'cur' : ''} ${done[c.ref] ? 'ok' : ''}"><input type="checkbox" data-plug="${c.ref}" ${done[c.ref] ? 'checked' : ''} aria-label="Done: ${c.ref} ${c.title}"><button data-cable="${c.ref}"><b>${c.ref}</b> ${c.title}<small>${c.how}</small></button></div>`).join('')}`;
}
function panelAll() {
  const row = (n, t) => `<tr><td><b>${n}</b></td><td>${t}</td></tr>`, use = {}; for (const s of STEPS) for (const [e, o] of [[s.a, s.b], [s.b, s.a]]) if (e[0] === 'E') (use[e.slice(2)] = use[e.slice(2)] || []).push(o);
  const to = o => { const [t, x, y] = o.split(':'); if (t === 'B') { const c = +x.slice(1), T = { a5: 'SDA of the TCA9548A', a6: 'SCL of the TCA9548A', c19: 'left touch sensor, leg C', c23: 'right touch sensor, leg C', a26: 'left needle, through 1 kohm', a28: 'right needle, through 1 kohm' }; return T[x] || 'hole ' + x; } return t === 'S' ? W.SERVOS.find(s => s[0] === +x)[2] + ', signal' : W.LINES[x]; };
  return `<p>Every wire of the breadboard version in one picture. Point at a wire to read its name, click it to see it on the breadboard.</p>
<div class="row" role="group" aria-label="Which wires">${[['all', 'All'], ...Object.entries(W.GROUPS)].map(([g, t]) => `<button data-group="${g}" aria-pressed="${g === group}">${t}</button>`).join('')}</div>
<h3>Every used pin of the ESP32</h3><table><tr><th>Pin</th><th>Goes to</th></tr>${ESP.flat().filter((n, i, a) => a.indexOf(n) === i && use[n]).map(n => row(n + (n === 'RX2' ? ' (GPIO16)' : n === 'TX2' ? ' (GPIO17)' : ''), use[n].map(to).join(', '))).join('')}</table>
<p class="soft">All other pins stay free. Do not put anything on D2, D5, D12, D15, TX0 or RX0: the ESP32 needs them itself when it starts and for the USB cable.</p>`;
}

// ---------- what the buttons do
function show(move = true) { drawPlan(); panel(); update3D(move); const h = '#' + mode + (sel ? '/' + (sel.id || sel.ref) + (mode === 'bb' ? '/' + (step + 1) : '') : ''); if (location.hash !== h) try { history.replaceState(null, '', h); } catch (e) {} }
function setMode(m) { if (m === mode) return; mode = m; sel = null; step = 0; $('plan').innerHTML = ''; show(); }
function pick(p, i) { sel = p; if (mode === 'bb' && p) { const open = p.steps.findIndex(s => !done[s.id]); step = i !== undefined ? i : Math.max(0, open); } show(); if (innerWidth <= 900) $(p ? 'plan' : 'panel').scrollIntoView({ block: 'start' }); }
const nextOpen = () => W.PARTS.find(p => !isDone(p));
document.addEventListener('click', e => {
  const b = e.target.closest('button'); if (!b || b.disabled) return; const d = b.dataset;
  if (d.mode) return setMode(d.mode); if (d.part) return pick(partOf(d.part)); if (d.step) { step = +d.step; return show(); } if (d.cable) return pick(cableOf(d.cable)); if (d.group) { group = d.group; return show(false); }
  switch (d.do) {
    case 'start': return pick(nextOpen() || W.PARTS[0]);
    case 'list': return pick(null);
    case 'clear': if (d.sure) { for (const s of STEPS) delete done[s.id]; save(); return show(false); } d.sure = 1; b.textContent = 'Press again to clear'; return;
    case 'prev': step--; return show();
    case 'next': done[current().id] = 1; save(); if (step < sel.steps.length - 1) { step++; return show(); } return pick(nextOpen() || null);
    case 'plugged': { done[sel.ref] = 1; save(); return pick(W.CABLES.find(c => !done[c.ref]) || null); }
  }
});
document.addEventListener('change', e => { const d = e.target.dataset, set = (k, on) => { if (on) done[k] = 1; else delete done[k]; save(); }; if (d.tick) { set(sel.steps[d.tick].id, e.target.checked); show(false); } if (d.plug) { set(d.plug, e.target.checked); show(false); } });
function fromHash() { const [m, a, n] = location.hash.slice(1).split('/'); if (['bb', 'pcb', 'all'].includes(m)) { mode = m; sel = (m === 'bb' ? partOf(a) : m === 'pcb' ? cableOf(a) : null) || null; step = sel && m === 'bb' ? Math.min(sel.steps.length - 1, Math.max(0, (+n || 1) - 1)) : 0; } $('plan').innerHTML = ''; show(); }
addEventListener('hashchange', fromHash); fromHash();
