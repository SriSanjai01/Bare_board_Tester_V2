// Assembly page of the Bare Board Tester V2. steps.js holds every step, the parts come from the CAD model of the 3D page.
// Grab the orange part and push it in, press the button, or let the whole build run. Nothing on this page talks to the tester.
const $ = id => document.getElementById(id), A = ASSEMBLY, STEPS = A.STEPS, RAD = Math.PI / 180;
const FILES = window.MODEL_B64 ? 'https://srisanjai01.github.io/Bare_board_Tester_V2/3D_Print_STL/' : '../3D_Print_STL/';
const MOVE = 0xff8a1f, INTO = 0x3f83f8, GOOD = 0x43b85a, FIT = 0xc6ccd5;
const FILM = STEPS.flatMap((s, i) => s.phases.map((f, k) => ({ i, k })));                // the whole build, one movement after the other
let step = 0, phase = 0, t = 0, playing = false, ghost = false, cut = false, wide = false, touched = false, later = 0, picked = null, kind2 = false;
let done = {}; try { done = JSON.parse(localStorage.getItem('v2build')) || {}; } catch (e) {}
const save = () => { try { localStorage.setItem('v2build', JSON.stringify(done)); } catch (e) {} };
const uniq = a => [...new Set(a)], cur = () => STEPS[step], act = () => STEPS[step].phases[phase], lastPhase = () => phase === cur().phases.length - 1;

// ---------- which part goes in when
const DECKS = A.names('deck with slot'), seat = {};                                       // name -> [step, phase] in which it is fitted to the machine
STEPS.forEach((s, i) => { if (!s.table) s.phases.forEach((f, k) => { for (const m of f.moves) for (const n of m.p.flatMap(p => A.names(p))) if (!(n in seat)) seat[n] = [i, k]; }); });
const PARTS = DECKS.concat(Object.keys(seat)), isIn = (n, i, k) => DECKS.includes(n) || seat[n][0] < i || (seat[n][0] === i && seat[n][1] < k);
const twin = p => uniq([p, A.other(p)]), own = p => A.names(kind2 && cur().kinds ? A.other(p) : p, cur().table);   // own: the parts of this step, of the kind that is shown
// every part a step uses. A step on the table shows one unit but you make all of them
const uses = STEPS.map(s => uniq((s.base || []).concat(s.phases.flatMap(f => f.moves.flatMap(m => m.p))).flatMap(p => (s.make === 4 ? twin(p) : [p]).flatMap(q => A.names(q)))));
const first = {}; uses.forEach((u, i) => { for (const n of u) if (!(n in first)) first[n] = i; });
function needs(i) {                                                                       // new parts of a step, counted, and the units made in an earlier one
  const rows = new Map(), units = new Set();
  for (const n of uses[i]) {
    if (first[n] === i) { const k = A.kind(n), key = k.label + '|' + (k.file || ''); if (n === 'Name plate letters' || n === 'Board half of the right probe') continue; rows.set(key, { ...k, n: ((rows.get(key) || {}).n || 0) + 1 }); continue; }
    if (STEPS[i].table || (seat[n] && seat[n][0] === i)) for (let j = i - 1; j >= 0; j--) if (STEPS[j].table && uses[j].includes(n)) { units.add(j); break; }
  }
  return { rows: [...rows.values()].concat((STEPS[i].extra || []).map(([k, label]) => ({ n: k, label }))), units: [...units] };
}
// the parts on the table: the unit so far
const table = (i, k) => STEPS[i].table ? (STEPS[i].base || []).concat(STEPS[i].phases.slice(0, k).flatMap(f => f.moves.flatMap(m => m.p))).flatMap(own) : null;

// ---------- the 3D view. Drawn only when something changes
const V = (x, y, z) => new THREE.Vector3(x, y, z);
let gl = null; try { gl = start3D(); } catch (e) { console.warn('no 3D view', e); no3D(); }
function no3D() { const d = document.createElement('p'); d.className = 'nope'; d.textContent = 'The 3D model could not be loaded. The steps on this page still work without it.'; $('view').append(d); for (const q of ['key', 'cutbar']) $(q).hidden = true; document.querySelector('.tools').hidden = true; }
function start3D() {
  const view = $('view'), renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true }), scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(30, 1, 4, 6000); camera.up.set(0, 0, 1);
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2)); renderer.localClippingEnabled = true; renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFShadowMap; view.prepend(renderer.domElement);
  const controls = new THREE.OrbitControls(camera, renderer.domElement); controls.minDistance = 60; controls.maxDistance = 2600;
  scene.add(new THREE.HemisphereLight(0xf6f8fc, 0x767d88, 2.0)); const under = new THREE.DirectionalLight(0xe6ecff, .9); under.position.set(250, -300, -500); scene.add(under);
  const sun = new THREE.DirectionalLight(0xffffff, 2.0); sun.position.set(-300, -420, 800); sun.castShadow = true; sun.shadow.mapSize.set(2048, 2048); sun.shadow.bias = -.0004; sun.shadow.normalBias = .8;
  Object.assign(sun.shadow.camera, { left: -360, right: 360, top: 360, bottom: -360, near: 100, far: 1900 }); scene.add(sun);
  const floor = new THREE.Mesh(new THREE.PlaneGeometry(3000, 3000), new THREE.ShadowMaterial({ opacity: .2, depthWrite: false })); floor.receiveShadow = true; scene.add(floor);
  const g = { view, renderer, scene, camera, controls, floor, rig: new THREE.Group(), parts: {}, tips: [], arrows: new THREE.Group(), plane: new THREE.Plane(), dirty: true, fly: null, run: null, hold: null, radius: 200 };
  scene.add(g.rig, g.arrows);
  controls.addEventListener('change', () => { g.dirty = true; }); controls.addEventListener('start', () => { g.fly = null; touched = true; });
  const data = window.MODEL_B64 ? Promise.resolve(Uint8Array.from(atob(window.MODEL_B64), c => c.charCodeAt(0)).buffer) : fetch('../3D_Model/model.glb?v=7').then(r => { if (!r.ok) throw new Error('model ' + r.status); return r.arrayBuffer(); });
  data.then(buf => new THREE.GLTFLoader().parse(buf, '', m => {
    const root = m.scene.children[0];
    for (const node of [...root.children]) {
      const name = node.name.replace(/_/g, ' '), wrap = new THREE.Group(), p = { name, wrap, meshes: [], lines: [] }; wrap.matrixAutoUpdate = false; root.add(wrap); wrap.add(node);
      node.traverse(o => {
        o.userData.part = name;
        if (o.isMesh) {
          o.geometry.computeVertexNormals(); p.real = o.material.color.clone(); o.material = new THREE.MeshStandardMaterial({ color: p.real, roughness: .62, metalness: .04, flatShading: true, side: THREE.DoubleSide, polygonOffset: true, polygonOffsetFactor: 1, polygonOffsetUnits: 1 });
          o.castShadow = true; p.meshes.push(o);
        } else if (o.isLine || o.isLineSegments) { o.material = new THREE.LineBasicMaterial({ color: 0x1b2027, transparent: true, opacity: .34 }); p.lines.push(o); }
      });
      p.box = new THREE.Box3().setFromObject(node); g.parts[name] = p;
    }
    g.rig.add(m.scene); const missing = PARTS.filter(n => !g.parts[n]); if (missing.length) console.error('not in the 3D model: ' + missing.join(', '));
    g.pivot = Object.fromEntries(['Left', 'Right'].map(s => [s, g.parts[s + ' ' + A.ASIDE.pivot].box.getCenter(V())])); g.ready = true; show(1);
  }, fail)).catch(fail);
  function fail(e) { console.error(e); no3D(); }

  // where a part stands at time q of a movement (0: waiting, 1: in its seat)
  const turnAt = (c, deg) => new THREE.Matrix4().makeTranslation(c.x, c.y, c.z).multiply(new THREE.Matrix4().makeRotationZ(deg * RAD)).multiply(new THREE.Matrix4().makeTranslation(-c.x, -c.y, -c.z));
  const mirrored = n => /(^| )front clamp /.test(n) ? -1 : 1;
  g.length = way => way.slice(1).reduce((a, p, i) => a + Math.hypot(p[0] - way[i][0], p[1] - way[i][1], p[2] - way[i][2]), 0);
  const along = (way, d) => { for (let i = way.length - 1; i > 0; i--) { const p = way[i - 1], q = way[i], L = Math.hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2]); if (d <= L) return q.map((v, j) => v + (L ? (p[j] - v) * d / L : 0)); d -= L; } return way[0]; };
  g.moveOf = n => { for (const m of act().moves) for (const p of m.p) if (own(p).includes(n)) return m; return null; };
  g.matrix = (n, q) => {
    const f = act(), m = g.moveOf(n), side = n.startsWith('Right ') ? 'Right' : 'Left', hold = A.aside(n, step, phase) ? turnAt(g.pivot[side], A.ASIDE.deg * (f.swing ? 1 - q : 1)) : new THREE.Matrix4();
    if (m) { if (f.swing) return hold; if (m.spin) return turnAt(g.parts[n].box.getCenter(V()), m.spin * mirrored(n) * (1 - q)); const way = A.way(m.from, n); return hold.multiply(new THREE.Matrix4().makeTranslation(...along(way, g.length(way) * (1 - q)))); }
    if (f.open) for (const w of cur().phases[phase + 1].moves) for (const p of w.p) if (A.names(p).includes(n)) return w.spin ? turnAt(g.parts[n].box.getCenter(V()), w.spin * mirrored(n)) : new THREE.Matrix4().makeTranslation(...A.way(w.from, n)[0]);
    return hold;
  };
  g.flip = a => { g.rig.rotation.x = a; g.rig.position.set(0, 38 * Math.sin(a), 38 + 117 * Math.sin(a) - 38 * Math.cos(a)); g.rig.updateMatrixWorld(true); };   // a = 180 degrees: the base lies upside down on the table
  g.boxAt = (n, q) => g.parts[n].box.clone().applyMatrix4(g.matrix(n, q)).applyMatrix4(g.rig.matrixWorld);
  g.union = (names, q) => names.reduce((b, n) => b.union(g.boxAt(n, q)), new THREE.Box3());

  const size = () => { const w = view.clientWidth, h = view.clientHeight; if (!w || !h) return; renderer.setSize(w, h); camera.aspect = w / h; camera.updateProjectionMatrix(); if (g.aim && !touched) { const d = g.aim; g.look(d.c, d.r, d.v, 1); } g.dirty = true; };
  new ResizeObserver(size).observe(view); camera.position.set(-420, -680, 520); size();
  const calm = matchMedia('(prefers-reduced-motion:reduce)').matches;
  g.look = (c, r, dir, now) => {
    const half = Math.min(15 * RAD, Math.atan(Math.tan(15 * RAD) * camera.aspect)), v = dir.clone().normalize(), dist = Math.max(80, r / Math.sin(half)), p = c.clone().addScaledVector(v, dist); g.aim = { c, r, v: dir }; g.radius = r;
    if (now || calm) { controls.target.copy(c); camera.position.copy(p); controls.update(); g.fly = null; g.dirty = true; return; }
    const o = camera.position.clone().sub(controls.target); g.fly = { t0: performance.now(), a: controls.target.clone(), b: c, r0: o.length(), r1: dist, d0: o.normalize(), d1: v };
  };
  function frame(now) {
    requestAnimationFrame(frame);
    const f = g.fly; if (f) { const x = Math.min(1, (now - f.t0) / 650), k = x * x * (3 - 2 * x), d = f.d0.clone().lerp(f.d1, k); if (d.lengthSq() < .02) d.copy(f.d1); controls.target.lerpVectors(f.a, f.b, k); camera.position.copy(controls.target).addScaledVector(d.normalize(), f.r0 + (f.r1 - f.r0) * k); controls.update(); if (x >= 1) g.fly = null; g.dirty = true; }
    const r = g.run; if (r) { const x = Math.min(1, Math.max(0, (now - r.t0) / r.ms)), k = x * x * (3 - 2 * x); setT(r.from + (1 - r.from) * k); if (x >= 1) { g.run = null; seated(); } }
    if (!g.dirty || document.hidden) return; g.dirty = false; renderer.render(scene, camera); const w = view.clientWidth, h = view.clientHeight;
    const put = []; for (const q of g.tips) {
      const p = q.at().project(camera), W = q.el.offsetWidth, x = Math.min(Math.max(6, (p.x + 1) / 2 * w + 10), w - W - 6); let y = Math.min(Math.max(46, (1 - p.y) / 2 * h + q.dy), h - 30);
      for (const o of [...put, ...put]) if (x < o.x + o.W + 4 && o.x < x + W + 4 && Math.abs(y - o.y) < 25) y = o.y + (y < o.y && !q.low ? -25 : 25);                      // names that would lie on each other move apart
      put.push({ x, y, W }); q.el.style.transform = `translate(${x}px,${y}px)`; q.el.style.visibility = p.z < 1 ? 'visible' : 'hidden';
    }
  }
  requestAnimationFrame(frame);

  // the hand: grab an orange part and push it along its way, click any other part to see what it is
  const ray = new THREE.Raycaster(), hit = (e, names) => {
    const b = renderer.domElement.getBoundingClientRect(), list = []; ray.setFromCamera(new THREE.Vector2((e.clientX - b.left) / b.width * 2 - 1, 1 - (e.clientY - b.top) / b.height * 2), camera);
    for (const n of names) if (g.parts[n].wrap.visible) list.push(...g.parts[n].meshes); return ray.intersectObjects(list, false).find(h => !cut || g.plane.distanceToPoint(h.point) >= 0);
  };
  const seen = () => PARTS.filter(n => g.parts[n] && g.parts[n].wrap.visible), px = v => { const p = v.clone().project(camera); return [(p.x + 1) / 2 * view.clientWidth, (1 - p.y) / 2 * view.clientHeight]; };
  let down = null;
  view.addEventListener('pointerdown', e => {
    if (e.target !== renderer.domElement || !g.ready) return; down = [e.clientX, e.clientY]; if (e.button) return;
    const h = hit(e, seen()), n = h && h.object.userData.part, m = n && g.moveOf(n); if (!m || act().turn) return;
    halt(); controls.enabled = false; view.classList.add('hold'); renderer.domElement.setPointerCapture(e.pointerId); if (t >= 1) paint();
    const q = h.point.clone().applyMatrix4(g.rig.matrixWorld.clone().multiply(g.matrix(n, t)).invert()), at = x => px(q.clone().applyMatrix4(g.matrix(n, x)).applyMatrix4(g.rig.matrixWorld)), a = at(0), z = at(1), b = renderer.domElement.getBoundingClientRect();
    g.hold = { at, short: Math.hypot(a[0] - z[0], a[1] - z[1]) < 45, y: e.clientY, t, left: b.left, top: b.top, x0: e.clientX, y0: e.clientY };
  }, true);
  view.addEventListener('pointermove', e => {
    const h = g.hold;
    if (!h) { if (!e.buttons && e.pointerType === 'mouse' && g.ready && e.target === renderer.domElement) { const o = hit(e, PARTS.filter(n => g.moveOf(n))); view.classList.toggle('grab', !!o); } return; }
    if (h.short) return setT(Math.min(1, Math.max(0, h.t + (e.clientY - h.y) / 160)));                    // the way points at the eye: move the hand up or down
    const x = e.clientX - h.left, y = e.clientY - h.top, far = q => { const p = h.at(q); return Math.hypot(p[0] - x, p[1] - y); }; let best = t, d = far(t);
    for (let w = .3; w > .002; w /= 3) for (const o = best, s = [-3, -2, -1, 1, 2, 3]; s.length;) { const q = Math.min(1, Math.max(0, o + s.shift() / 3 * w)), v = far(q); if (v < d - .01) { d = v; best = q; } }
    setT(best);
  });
  const up = e => {
    const h = g.hold; if (h) { g.hold = null; controls.enabled = true; view.classList.remove('hold'); if (Math.hypot(e.clientX - h.x0, e.clientY - h.y0) < 5 && e.type === 'pointerup') { down = null; if (t < 1) push(); return; } down = null; if (t > .86) push(); else bar(); return; }
    if (!down || Math.hypot(e.clientX - down[0], e.clientY - down[1]) > 5 || e.type !== 'pointerup' || e.target !== renderer.domElement) { down = null; return; } down = null; const o = hit(e, seen()); info(o ? o.object.userData.part : null);
  };
  view.addEventListener('pointerup', up); view.addEventListener('pointercancel', up);
  return g;
}

// colours: orange moves, blue takes it, green has just gone in, grey is fitted already
function paint(flash) {
  const g = gl; if (!g || !g.ready) return; const s = cur(), f = act(), into = new Set((f.into || []).flatMap(own)), real = s.id === 'board' || !!f.turn;
  for (const n of PARTS) {
    const p = g.parts[n]; if (!p || !p.wrap.visible) continue; const m = g.moveOf(n), role = m && !(m.spin || (real && f.moves.length > 1)) ? 'move' : into.has(n) ? 'into' : 'fit', clear = ghost && role === 'fit' ? .13 : ghost && role === 'into' ? .55 : 1;
    const c = real ? p.real.clone() : new THREE.Color(role === 'move' ? (flash ? GOOD : MOVE) : role === 'into' ? INTO : FIT); if (n === picked) c.lerp(new THREE.Color(0xffd84a), .75);
    for (const o of p.meshes) {
      const q = o.material; q.color.copy(c); q.side = cut ? THREE.FrontSide : THREE.DoubleSide; q.transparent = clear < 1; q.opacity = clear; q.depthWrite = clear === 1; q.clippingPlanes = cut ? [g.plane] : null; q.clipShadows = cut; q.needsUpdate = true; o.castShadow = clear === 1;
      if (cut && !o.userData.cap) { const b = new THREE.Mesh(o.geometry, new THREE.MeshBasicMaterial({ side: THREE.BackSide })); b.raycast = () => {}; o.add(b); o.userData.cap = b; }   // the inside, in one flat colour: the cut looks solid
      const b = o.userData.cap; if (b) { b.visible = cut; b.material.color.copy(c).multiplyScalar(.62); b.material.clippingPlanes = q.clippingPlanes; b.material.transparent = clear < 1; b.material.opacity = clear; b.material.needsUpdate = true; }
    }
    for (const o of p.lines) { o.material.opacity = clear < 1 ? (role === 'into' ? .2 : .05) : .34; o.material.clippingPlanes = cut ? [g.plane] : null; o.material.needsUpdate = true; }
  }
  g.dirty = true;
}
function setT(x) {                                                                        // move the parts of this movement
  t = x; const g = gl; $('push').value = Math.round(x * 1000); const f = FILM.findIndex(q => q.i === step && q.k === phase); if (document.activeElement !== $('film')) $('film').value = f + x;
  if (!g || !g.ready) return; const s = cur(), f2 = act(); if (f2.turn) g.flip(Math.PI * (1 - x));
  for (const m of f2.moves) for (const n of m.p.flatMap(own)) { const w = g.parts[n].wrap; w.matrix.copy(g.matrix(n, x)); w.matrixWorldNeedsUpdate = true; }
  g.arrows.visible = x < .999; g.dirty = true;
}
// show the current movement: which parts are there, their colours, the arrows, the names and the camera
function show(newStep) {
  card(); bar(); const g = gl; if (!g || !g.ready) return; const s = cur(), f = act(), on = table(step, phase), moving = f.moves.flatMap(m => m.p.flatMap(own));
  g.flip(s.flip || f.turn ? Math.PI : 0); if (picked && newStep) info(null);
  for (const n of PARTS) { const p = g.parts[n]; if (!p) continue; p.wrap.visible = moving.includes(n) || (on ? on.includes(n) : isIn(n, step, phase)); if (p.wrap.visible) { p.wrap.matrix.copy(g.matrix(n, t)); p.wrap.matrixWorldNeedsUpdate = true; } }
  g.rig.updateMatrixWorld(true); setT(t); const vis = PARTS.filter(n => g.parts[n] && g.parts[n].wrap.visible);
  g.floor.position.z = s.table ? Math.min(...vis.map(n => Math.min(g.boxAt(n, 0).min.z, g.boxAt(n, 1).min.z))) - 1 : 0;
  // one arrow for everything that moves in as one piece
  for (const o of [...g.arrows.children]) { o.geometry.dispose(); g.arrows.remove(o); } const heaps = [];
  if (!f.turn && !(s.id === 'board' && phase)) for (const n of moving) { const b = g.boxAt(n, 1).expandByScalar(2), side = n.split(' ')[0], near = heaps.filter(h => h.side === side && h.box.intersectsBox(b)), h = { box: b, names: [n], side }; for (const o of near) { h.box.union(o.box); h.names.push(...o.names); heaps.splice(heaps.indexOf(o), 1); } heaps.push(h); }
  const focus = moving.filter(n => !n.startsWith('Right ')), all = wide || s.whole || !focus.length;
  const fb = all ? g.union(vis, 1).union(g.union(vis, 0)) : g.union(focus, 0).union(g.union(focus, 1)), c = fb.getCenter(V()), r = all ? Math.max(120, fb.getSize(V()).length() / 2 * (s.table ? 1.05 : .86)) : Math.max(s.table ? 40 : 62, fb.getSize(V()).length() / 2 + (s.table ? 8 : 16));
  const thick = r * .006, dot = new THREE.MeshBasicMaterial({ color: 0xe0660a, depthTest: false, transparent: true, opacity: .9 });
  for (const h of heaps) {
    const pts = []; for (let i = 0; i <= 24; i++) { const p = h.names.reduce((b, n) => b.union(g.boxAt(n, i / 24)), new THREE.Box3()).getCenter(V()); if (!pts.length || pts[pts.length - 1].distanceTo(p) > .01) pts.push(p); } if (pts.length < 2) continue;
    const L = pts.reduce((a, p, i) => a + (i ? p.distanceTo(pts[i - 1]) : 0), 0), e = pts[pts.length - 1], tip = Math.min(thick * 9, L * .4), dir = e.clone().sub(pts[pts.length - 2]).normalize(); if (L < 2) continue;
    const line = new THREE.Mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts, false, 'catmullrom', 0), 48, thick, 8, false), dot), cone = new THREE.Mesh(new THREE.ConeGeometry(thick * 3.6, tip, 16), dot);
    cone.position.copy(e).addScaledVector(dir, -tip / 2); cone.quaternion.setFromUnitVectors(V(0, 1, 0), dir); for (const o of [line, cone]) { o.renderOrder = 5; o.userData.end = e; g.arrows.add(o); }
  }
  // names: what moves and what it goes into
  g.tips.length = 0; $('labels').textContent = '';
  const tag = (names, color, live) => { const seenKinds = new Set(); for (const n of names) { const k = A.kind(n).label; if (seenKinds.has(k) || seenKinds.size > 1 || !g.parts[n] || !g.parts[n].wrap.visible) continue; seenKinds.add(k); const el = document.createElement('div'); el.className = 'lab'; el.style.setProperty('--c', color); el.textContent = k; $('labels').append(el); g.tips.push({ el, dy: live ? -26 : 8, low: !live, at: () => { const b = g.boxAt(n, live ? t : 1), p = b.getCenter(V()); p.z = live ? b.max.z : p.z; return p; } }); } };
  if (!f.turn && s.id !== 'board') { tag((f.into || []).flatMap(own).filter(n => !n.startsWith('Right ')), 'var(--into)', false); tag(heaps.length ? heaps.filter(h => h.side !== 'Right').flatMap(h => moving.find(n => h.names.includes(n))) : focus.slice(0, 1), 'var(--move)', true); }
  $('key').hidden = !!f.turn || s.id === 'board'; $('wide').hidden = !!s.table || !!s.whole;
  const look = V(...(f.look || s.look)), gone = () => { const p = c.clone().project(g.camera); return Math.abs(p.x) > .75 || Math.abs(p.y) > .75; };
  if (newStep || f.look) touched = false; if (!touched) g.look(c, r, look, newStep === 2); else if (gone()) g.look(c, r, g.camera.position.clone().sub(g.controls.target));
  if (cut) slice(newStep); paint();
}
// the cut: through the middle of the part that moves, along its way, always open towards the eye
function slice(turnCamera) {
  const g = gl, s = cur(), f = act(), n = (f.moves[0] ? own(f.moves[0].p[0]) : DECKS)[0], c = g.boxAt(n, 1).getCenter(V()), way = f.moves[0] && f.moves[0].from, eye = turnCamera ? V(...(f.look || s.look)) : g.camera.position.clone().sub(g.controls.target);
  const d = way ? V(...way[way.length - 1]).negate() : V(0, 0, 1), flat = Math.abs(d.z) < .7 * d.length(); let k;
  if (flat) { k = V(d.y, -d.x, 0).normalize(); if (k.dot(eye) < 0) k.negate(); } else k = Math.abs(eye.x) > Math.abs(eye.y) ? V(Math.sign(eye.x), 0, 0) : V(0, Math.sign(eye.y) || -1, 0);
  if (/head|cap|slider|probe|lift|wrist/i.test(n) && !flat) { const a = 43.384 * RAD, u = V(Math.sin(a), -Math.cos(a), 0); k = u.dot(eye) < 0 ? u.negate() : u; }   // along the arm of the probe head
  g.cut = { k, c }; $('depth').value = 0; $('cutbar').hidden = false; depth(); touched = false; g.look(g.aim.c, g.aim.r, k.clone().multiplyScalar(1).add(V(0, 0, Math.sign(eye.z) * .35)));
}
const depth = () => { const { k, c } = gl.cut; gl.plane.set(k.clone().negate(), k.dot(c) + +$('depth').value); for (const o of gl.arrows.children) o.visible = gl.plane.distanceToPoint(o.userData.end) > -3; gl.dirty = true; };

// ---------- moving on
function halt() { clearTimeout(later); if (gl) gl.run = null; if (playing) { playing = false; } bar(); }
function goto(i, k = 0, x = 0, how = 1) { clearTimeout(later); if (gl) gl.run = null; const fresh = i !== step || how === 2; if (i !== step) kind2 = false; step = i; phase = k; t = x; show(fresh ? how : 0); if (fresh) { try { history.replaceState(null, '', '#' + cur().id); } catch (e) {} } }
function push() {                                                                         // the part goes in by itself
  clearTimeout(later); if (t >= 1) return seated(); if (!gl || !gl.ready) { t = 1; setT(1); return seated(); } const f = act(), way = f.moves[0] && f.moves[0].from, L = way ? gl.length([...way, [0, 0, 0]]) : 90; gl.run = { from: t, t0: performance.now(), ms: Math.max(220, (f.turn ? 1700 : 520 + L * 9) * (1 - t)) }; bar();
}
function seated() {
  setT(1); paint(1); bar(); card(); const more = !lastPhase(), end = step === STEPS.length - 1 && !more;
  if (more) later = setTimeout(() => { goto(step, phase + 1); if (playing) later = setTimeout(push, 450); }, playing ? 420 : 620);
  else if (playing && !end) later = setTimeout(() => { goto(step + 1); later = setTimeout(push, 900); }, 900); else if (end) { playing = false; bar(); }
}
function next() {
  if (gl && gl.run) { gl.run = null; return seated(); } if (t < 1) return push(); if (!lastPhase()) return goto(step, phase + 1);
  goto(step === STEPS.length - 1 ? 0 : step + 1);
}
function back() { const w = playing; halt(); if (w) return; if (t > 0 || phase) return t > 0 ? goto(step, phase, 0) : goto(step, phase - 1); if (step) goto(step - 1); }

// ---------- the bar below the view and the panel on the right
const esc = x => String(x).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]);
function bar() {
  const s = cur(), f = act(), n = s.phases.length, running = gl && gl.run, end = step === STEPS.length - 1 && lastPhase(), over = t >= 1 && lastPhase();
  $('say').innerHTML = `${over && !running ? (end ? 'The machine is complete' : 'Step ' + (step + 1) + ' done') : esc(f.say)}<small>${over && !running ? (end ? 'All parts are in place.' : 'Next: ' + esc(STEPS[step + 1].title)) : f.turn ? 'Press the button to turn it' : `${n > 1 ? `${phase + 1} of ${n} · ` : ''}grab the orange part and push it, or press the button`}</small>`;
  $('go').textContent = running ? 'Skip' : t < 1 ? (f.turn ? 'Turn it over' : 'Push it in') : !lastPhase() ? 'Next part' : end ? 'Start again' : 'Next step'; $('play').textContent = playing ? 'Pause' : 'Play all'; $('play').setAttribute('aria-pressed', playing); $('back').disabled = !step && !phase && !(t > 0);
}
function card() {
  const s = cur(), { rows, units } = needs(step), n = STEPS.filter(q => done[q.id]).length;
  $('card').innerHTML = `<div class="now"><div class="n">Step ${step + 1} of ${STEPS.length} · ${s.ch}</div><h2>${s.title}</h2>${s.table ? `<span class="tag">On the table · make ${s.make} of these</span>${s.kinds ? `<div class="row two" role="group" aria-label="Which kind to show">${s.kinds.map((q, k) => `<button data-kind="${k}" aria-pressed="${!!k === kind2}">${q} <small>2 ×</small></button>`).join('')}</div>` : ''}` : s.flip ? '<span class="tag">Upside down</span>' : ''}<p>${s.text}</p>
${s.phases.length > 1 ? `<ol class="ph">${s.phases.map((f, k) => `<li class="${k < phase || (k === phase && t >= 1) ? 'in' : ''} ${k === phase && t < 1 ? 'cur' : ''}"><button data-phase="${k}" data-n="${k + 1}">${esc(f.say)}</button></li>`).join('')}</ol>` : ''}${s.note ? `<div class="box">${s.note}</div>` : ''}
${rows.length + units.length ? `<h3 style="margin-top:12px">You need</h3><table>${units.map(j => `<tr><td>${STEPS[j].make} ×</td><td colspan="2" style="text-align:left"><a href="#${STEPS[j].id}">what you made in step ${j + 1}</a></td></tr>`).join('')}${rows.map(r => `<tr><td>${r.n} ×</td><td>${esc(r.label)}</td><td>${r.file ? `<a href="${FILES}${r.file}.stl" download>${r.file}</a>` : r.label === 'Your bare board' ? '' : 'bought'}</td></tr>`).join('')}</table>` : ''}
<label class="tick"><input type="checkbox" id="tick" ${done[s.id] ? 'checked' : ''}> Done on my machine</label></div>`;
  let ch = '', h = `<div class="prog" role="progressbar" aria-valuemin="0" aria-valuemax="${STEPS.length}" aria-valuenow="${n}" aria-label="Steps done"><i style="width:${100 * n / STEPS.length}%"></i></div><p class="soft" style="margin:4px 0">${n} of ${STEPS.length} steps ticked. Your ticks stay in this browser.</p>`;
  STEPS.forEach((q, i) => { if (q.ch !== ch) { h += `${ch ? '</ol>' : ''}<h3>${q.ch}</h3><ol class="st">`; ch = q.ch; } h += `<li class="${i === step ? 'cur' : ''} ${done[q.id] ? 'ok' : ''}"><input type="checkbox" data-tick="${q.id}" ${done[q.id] ? 'checked' : ''} aria-label="Done: ${esc(q.title)}"><button data-step="${i}">${i + 1}. ${q.title}${q.table ? ' <small>· table</small>' : ''}</button></li>`; }); $('list').innerHTML = h + '</ol>';
}
function info(name, small) {                                                              // a part was clicked or chosen in the list
  picked = name; $('part').hidden = !name; if (name) {
    const big = A.kind(name), k = small ? { label: big.label.replace('Large', 'Small'), file: big.file.replace('large', 'small').replace('100-160', '60-100') } : big, i = first[name] === undefined ? 0 : first[name];
    $('part').innerHTML = `<b>${esc(k.label)}</b><p>${k.file ? `Print file <a href="${FILES}${k.file}.stl" download>${k.file}.stl</a>` : k.label === 'Your bare board' ? 'Any board from 40 to 160 mm' : 'Bought part'}. First used in step ${i + 1}: ${STEPS[i].title}.${small ? ' It goes in like the large pad.' : ''}</p><div class="row">${i !== step ? `<button data-step="${i}">Show that step</button>` : ''}<button data-close>Close</button></div>`;
  } paint(t >= 1);
}
// find a part: every print file and every bought part, with the step in which it is first used
{ const seenKinds = new Map(); for (const n of PARTS) { const k = A.kind(n), key = k.file || k.label; if (!seenKinds.has(key) || first[n] < seenKinds.get(key).i) seenKinds.set(key, { k, n, i: first[n] }); }
  const o = (v, x) => `<option value="${v}">${esc(x)}</option>`, sm = '|small', list = [...seenKinds.values()].filter(x => x.k.label !== 'Your bare board'), pad = STEPS.findIndex(s => s.id === 'pads');
  const files = list.filter(x => x.k.file).map(x => [x.k.file, x.k.label, x.i, x.n]).concat([['pad_small_60-100mm_x2', 'Small pad', pad, 'Left side large pad' + sm], ['pad_small_mirror_60-100mm_x2', 'Small pad, mirrored', pad, 'Left front large pad' + sm]]).sort((a, b) => (a[0] < b[0] ? -1 : 1));
  $('find').innerHTML = '<option value="">Choose the part: where does it go?</option><optgroup label="Printed">' + files.map(f => o(f[2] + '|' + f[3], `${f[1]} (${f[0]})`)).join('') + '</optgroup><optgroup label="Bought">' + list.filter(x => !x.k.file).sort((a, b) => (a.k.label < b.k.label ? -1 : 1)).map(x => o(x.i + '|' + x.n, x.k.label)).join('') + '</optgroup>';
  $('find').onchange = e => { const [i, n, small] = e.target.value.split('|'); if (!n) return; const same = n.replace(/^(Left|Right) /, ''), s = STEPS[+i], k = s.phases.findIndex(f => f.moves.some(m => m.p.some(p => (s.make === 4 ? twin(p) : [p]).includes(same)))); halt(); goto(+i, Math.max(0, k), 0, 2); kind2 = !!s.kinds && !(s.base || []).concat(s.phases.flatMap(f => f.moves.flatMap(m => m.p))).includes(same); show(1); info(A.names(same, 1)[0], small); }; }

$('intro').textContent = `${STEPS.length} steps, ${PARTS.length} parts. Grab the orange part and push it in, turn the view as you like, or press Play all.`;
$('film').max = FILM.length;
$('go').onclick = () => { if (playing) { playing = false; bar(); } next(); }; $('back').onclick = back;
$('play').onclick = () => { if (playing) return halt(); playing = true; if (step === STEPS.length - 1 && lastPhase() && t >= 1) goto(0); bar(); if (t >= 1) seated(); else push(); };
$('push').oninput = e => { halt(); const x = e.target.value / 1000; setT(x); if (x < 1) paint(); bar(); }; $('push').onchange = () => { if (t >= 1) seated(); };
$('film').oninput = e => { halt(); const v = Math.min(FILM.length - 1e-6, +e.target.value), q = FILM[Math.floor(v)], x = v % 1 > .985 ? 1 : v % 1; const was = wide; wide = true; if (q.i !== step || q.k !== phase) goto(q.i, q.k, x); else { setT(x); paint(); bar(); } wide = was; };
$('film').onchange = () => { touched = false; show(1); };
$('ghost').onclick = () => { ghost = !ghost; $('ghost').setAttribute('aria-pressed', ghost); paint(t >= 1); };
$('cut').onclick = () => { if (!gl || !gl.ready) return; cut = !cut; $('cut').setAttribute('aria-pressed', cut); $('cutbar').hidden = !cut; if (cut) slice(); else { touched = false; show(1); } paint(t >= 1); };
$('wide').onclick = () => { wide = !wide; $('wide').setAttribute('aria-pressed', wide); $('wide').textContent = wide ? 'Close-up' : 'Whole machine'; touched = false; show(1); };
$('depth').oninput = depth;
document.addEventListener('click', e => {
  const b = e.target.closest('[data-step],[data-phase],[data-close],[data-kind]'); if (!b) return; if ('close' in b.dataset) return info(null);
  if (b.dataset.kind) { halt(); kind2 = b.dataset.kind === '1'; return show(0); }
  halt(); if (b.dataset.phase) goto(step, +b.dataset.phase, 0); else { goto(+b.dataset.step, 0, 0, 2); if (innerWidth <= 900) $('view').scrollIntoView({ block: 'start' }); }
});
document.addEventListener('change', e => { const id = e.target.id === 'tick' ? cur().id : e.target.dataset.tick; if (!id) return; if (e.target.checked) done[id] = 1; else delete done[id]; save(); card(); });
addEventListener('keydown', e => { if (e.ctrlKey || e.metaKey || e.altKey || /^(INPUT|SELECT|TEXTAREA)$/.test(e.target.tagName)) return; if (e.key === 'ArrowRight') next(); else if (e.key === 'ArrowLeft') back(); else if (e.key === ' ' && !/^(BUTTON|A|SUMMARY)$/.test(e.target.tagName)) { e.preventDefault(); next(); } else return; });
function fromHash() { const i = STEPS.findIndex(s => '#' + s.id === location.hash); if (i >= 0) { halt(); goto(i, 0, 0, 2); } }
addEventListener('hashchange', fromHash); show(1); fromHash();
window.asm = { get state() { return { step, phase, t, playing, cut, ghost, wide, kind2 }; }, set kind(v) { kind2 = v; show(1); }, goto, push, next, back, setT, seated, PARTS, seat, first, needs, FILM };
