// Bare Board Tester V2 in 3D: the SOMA model (model.glb) and its "One board test" motion (test.glb)
const $ = id => document.getElementById(id);
const scene = new THREE.Scene(), view = $('view');
const camera = new THREE.PerspectiveCamera(32, 1, 10, 6000);
camera.up.set(0, 0, 1);
const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFShadowMap;

view.append(renderer.domElement);
const controls = new THREE.OrbitControls(camera, renderer.domElement);
controls.minDistance = 200; controls.maxDistance = 2400;
let dirty = true;
controls.addEventListener('change', () => { dirty = true; });
scene.add(new THREE.HemisphereLight(0xf4f6fa, 0x6b7280, 2.0));
const fill = new THREE.DirectionalLight(0xdfe7ff, 0.7); fill.position.set(500, 400, 300); scene.add(fill);
const sun = new THREE.DirectionalLight(0xffffff, 2.2);
sun.position.set(-300, -420, 800); sun.castShadow = true;
sun.shadow.mapSize.set(2048, 2048); sun.shadow.bias = -0.0004; sun.shadow.normalBias = 0.8; sun.shadow.radius = 3;
Object.assign(sun.shadow.camera, { left: -330, right: 330, top: 330, bottom: -330, near: 100, far: 1800 });
scene.add(sun);
const floor = new THREE.Mesh(new THREE.PlaneGeometry(3000, 3000), new THREE.ShadowMaterial({ opacity: 0.22 }));
floor.receiveShadow = true; scene.add(floor);

const JOBS = [
  [/angle sensor/, 'AS5600 angle sensor in the pocket of the bridge. Reads the magnet under it, so the tester knows where the arm really is.'],
  [/sensor magnet/, 'Small round magnet on top of the crank. The angle sensor above it reads how far it has turned.'],
  [/touch sensor/, 'ITR9608 light gate on the probe slider. Tells the tester that the needle has landed.'],
  [/probe flag/, 'Glued on top of the needle holder. Moves into the light gate when the needle touches the board.'],
  [/probe collar/, 'Glued on the needle holder. A small spring pushes on it and holds the needle down.'],
  [/pad pin/, 'Pin that locks the clamp pad to its rack.'],
  [/clamp plate pin/, 'Pin that locks the clamp servo plate under the deck.'],
  [/bridge pin/, 'Pin that locks the shoulder bridge to its bracket.'],
  [/head pin/, 'Pin that locks the wrist cap to the probe head.'],
  [/clip pin/, 'Pin that locks the ESP32 clip to its tray.'],
  [/clamp horn/, 'Horn of the clamp servo, trimmed to 18 mm. Turns the clamp gear.'],
  [/lift horn/, 'Horn of the lift servo, trimmed to 10 mm. Turns the lift gear.'],
  [/horn/, 'Horn of the MG995 servo. Sits in the crank and turns it.'],
  [/wrist cap/, 'Closes the wrist joint of the probe head.'],
  [/deck with slot/, 'Base deck with the clamp slots. Printed in two halves that join with puzzle tabs.'],
  [/deck plain/, 'Base deck. Joins the slot deck with puzzle tabs.'],
  [/wall wedge|bracket wedge/, 'Wedge pushed in behind a wall or bracket to take out the play.'],
  [/wall/, 'Slide-in wall of the 300 mm base. Locks to its neighbours with puzzle joints.'],
  [/large pad/, 'Clamp pad for boards 100 to 160 mm. Four pads push any board to the exact middle.'],
  [/small pad/, 'Clamp pad for boards 60 to 99 mm. Below that: the extra small pads, an extra print.'],
  [/clamp rack/, 'Toothed rack that slides the clamp pad in its slot.'],
  [/clamp pinion/, 'Gear on the clamp servo, 40 teeth, 95° for the whole travel.'],
  [/clamp servo plate/, 'Holds a clamp MG90S under the deck. Slides along its rails.'],
  [/clamp MG90S/, 'MG90S servo: one for each clamp pad, 4 in all.'],
  [/lift MG90S/, 'MG90S servo that lifts the probe.'],
  [/MG995/, 'MG995 servo that turns one crank of the arm.'],
  [/crank/, 'Turned by an MG995 servo.'],
  [/follower/, 'Links the crank to the probe head.'],
  [/bearing/, 'Ball bearing in a joint of the arm.'],
  [/screw|nut/, 'Bolt and nut of an arm joint: the only screws besides the servos\' own.'],
  [/head frame/, 'Probe head at the end of the arm. Carries the lift servo.'],
  [/slider/, 'Moves the spring probe up and down.'],
  [/spring probe/, 'Spring probe that touches the pad.'],
  [/lift pinion/, 'Gear of the lift servo.'],
  [/drive bracket/, 'Holds an MG995. Slides down two grooves of the wall, with a wedge behind it.'],
  [/staple/, 'Clips the servo into its bracket.'],
  [/shoulder bridge/, 'Joins the two drive brackets of an arm.'],
  [/esp32|ESP32/, 'ESP32 DevKit V1 holder on the front wall.'],
  [/name plate|Name plate/, "Name plate with the designer's name. Slides into two grooves."],
  [/[Bb]oard/, 'The bare board under test, 150 × 100 mm here.'],
];
const parts = {};   // name -> { node, wrap, mesh list, group }
const groups = {};  // group -> [names]
let explode = 0, mixer = null, action = null, captions = [], playing = false, duration = 10.3;

const ld = new THREE.GLTFLoader();
const get = f => fetch(f).then(r => { if (!r.ok) throw new Error(f + ': ' + r.status); return r.arrayBuffer(); });
Promise.all([get('model.glb?v=7'), get('test.glb?v=7')]).then(([m, t]) => {
  ld.parse(m, '', gltf => {
    const root = gltf.scene;
    for (const node of [...root.children[0].children]) {
      const name = node.name, group = (node.userData && node.userData.group) || 'Other';
      const wrap = new THREE.Group(); wrap.name = 'wrap ' + name;
      node.parent.add(wrap); wrap.add(node);
      const meshes = [];
      node.traverse(o => {
        if (o.isMesh) {
          o.geometry.computeVertexNormals();
          o.material = o.material.clone(); o.material.side = THREE.DoubleSide; o.material.flatShading = true;
          o.material.roughness = 0.62; o.material.metalness = 0.04;
          o.material.polygonOffset = true; o.material.polygonOffsetFactor = 1; o.material.polygonOffsetUnits = 1;   // edges sit on top, no flicker
          o.castShadow = true; o.receiveShadow = false;   // parts shadow the table only: no stripes on flat faces
          meshes.push(o);
        }
        if (o.isLine || o.isLineSegments) { o.material = new THREE.LineBasicMaterial({ color: 0x1b2027, transparent: true, opacity: 0.32 }); }
        o.userData.part = name;
      });
      const c = new THREE.Box3().setFromObject(node).getCenter(new THREE.Vector3());
      parts[name] = { node, wrap, meshes, group, centre: c };
      (groups[group] = groups[group] || []).push(name);
    }
    scene.add(root);
    ld.parse(t, '', anim => {
      const clip = anim.animations[0];
      clip.tracks = clip.tracks.filter(k => parts[k.name.split('.')[0]]);
      mixer = new THREE.AnimationMixer(root); action = mixer.clipAction(clip); action.play(); action.paused = true;
      const e = anim.parser.json.extras && anim.parser.json.extras.soma_animation;
      if (e) { captions = e.captions || []; duration = e.duration || clip.duration; }
      $('time').max = Math.round(duration * 100);
      seek(0);
    }, err => console.error(err));
    makeGroups(); look('iso'); resize(); info(null);
  }, err => fail(err));
}).catch(fail);
function fail(e) { $('part').innerHTML = '<b>The 3D model could not be loaded.</b><span>Open this page from the web site, not as a file.</span>'; console.error(e); }

// explode: each group moves away from the middle and up
const LIFT = { Base: 0, Board: 2.2, 'Left clamp': .6, 'Right clamp': .6, 'Left arm': 1.5, 'Right arm': 1.5, 'Left head': 2.4, 'Right head': 2.4, Controller: .4, 'Name plate': .4 };
function setExplode(v) {
  explode = v; $('explodeOut').textContent = Math.round(v * 100) + ' %';
  for (const n in parts) {
    const p = parts[n], c = p.centre, l = LIFT[p.group] !== undefined ? LIFT[p.group] : 1;
    p.wrap.position.set(c.x * 0.9 * v, c.y * 0.9 * v, l * 110 * v);
  }
  if (current) look(current); dirty = true;
}
$('explode').oninput = e => setExplode(e.target.value / 100);

function makeGroups() {
  const box = $('groups'), names = Object.keys(groups).sort((a, b) => (a === 'Base' ? -1 : b === 'Base' ? 1 : a.localeCompare(b)));
  box.innerHTML = names.map(g => `<label><input type="checkbox" checked data-g="${g}"> ${g} <span>${groups[g].length}</span></label>`).join('');
  box.onchange = e => { const g = e.target.dataset.g; for (const n of groups[g]) parts[n].wrap.visible = e.target.checked; dirty = true; };
}

// motion
function seek(t) {
  if (!mixer) return;
  action.time = Math.max(0, Math.min(duration - 1e-3, t)); mixer.update(0);
  $('time').value = Math.round(action.time * 100);
  const c = captions.find(k => action.time >= k.start && action.time < k.end);
  $('caption').textContent = c ? c.text : '';
  $('clock').textContent = action.time.toFixed(1) + ' s';
  dirty = true;
}
let last = 0;
function play(on) {
  playing = on; $('play').textContent = on ? 'Pause' : 'Play the test'; $('play').setAttribute('aria-pressed', on);
  if (on && action.time >= duration - 0.05) seek(0);
  last = performance.now();
}
$('play').onclick = () => mixer && play(!playing);
$('time').oninput = e => { play(false); seek(e.target.value / 100); };

// camera
const VIEWS = { iso: [-0.62, -1, 0.72], top: [0, -0.001, 1], front: [0, -1, 0.2], side: [-1, 0, 0.2] };
let current = 'iso';
function look(v) {
  current = v;
  const d = new THREE.Vector3(...VIEWS[v]).normalize(), half = THREE.MathUtils.degToRad(camera.fov / 2), grow = 1 + explode * 0.9;
  const r = 340 * grow;   // the machine is about 590 x 365 x 165 mm: a sphere of this radius holds it
  const dist = r / Math.sin(Math.min(half, Math.atan(Math.tan(half) * camera.aspect)));
  controls.target.set(0, 0, 60 + explode * 90);
  camera.position.copy(controls.target).addScaledVector(d, dist);
  controls.update(); dirty = true;
  for (const b of document.querySelectorAll('[data-v]')) b.setAttribute('aria-pressed', b.dataset.v === v);
}
controls.addEventListener('start', () => { current = null; for (const b of document.querySelectorAll('[data-v]')) b.setAttribute('aria-pressed', false); });
for (const b of document.querySelectorAll('[data-v]')) b.onclick = () => look(b.dataset.v);
function resize() {
  const w = view.clientWidth, h = view.clientHeight;
  if (!w || !h) return;
  renderer.setSize(w, h); camera.aspect = w / h; camera.updateProjectionMatrix();
  if (current) look(current); dirty = true;
}
new ResizeObserver(resize).observe(view);

// clicking a part
let picked;
function info(name) {
  if (picked) for (const m of parts[picked].meshes) m.material.emissive.set(0);
  picked = name;
  const box = $('part'); box.textContent = '';
  const b = document.createElement('b'), s = document.createElement('span');
  const label = name && name.replace(/_/g, ' ');   // three.js puts _ for the spaces in names
  b.textContent = label || `${Object.keys(parts).length} parts, 10 servo motors`;
  s.textContent = name ? `${parts[name].group === label ? "" : parts[name].group + ". "}${(JOBS.find(([r]) => r.test(label)) || [0, ''])[1]}` : 'Click any part to see what it is.';
  box.append(b, s);
  if (name) for (const m of parts[name].meshes) m.material.emissive.set(0x5a2c00);
  dirty = true;
}
const ray = new THREE.Raycaster(); let downAt;
renderer.domElement.addEventListener('pointerdown', e => { downAt = [e.clientX, e.clientY]; });
renderer.domElement.addEventListener('pointerup', e => {
  if (!downAt || Math.hypot(e.clientX - downAt[0], e.clientY - downAt[1]) > 5) return;
  const r = renderer.domElement.getBoundingClientRect();
  ray.setFromCamera(new THREE.Vector2((e.clientX - r.left) / r.width * 2 - 1, 1 - (e.clientY - r.top) / r.height * 2), camera);
  const all = []; for (const n in parts) if (parts[n].wrap.visible) all.push(...parts[n].meshes);
  const hit = ray.intersectObjects(all, false)[0];
  info(hit ? hit.object.userData.part : null);
});
$('theme').onclick = () => { const d = document.documentElement; d.dataset.theme = d.dataset.theme === 'dark' ? 'light' : 'dark'; };

(function draw(now) {
  requestAnimationFrame(draw);
  if (playing && mixer) { const t = action.time + (now - last) / 1000; last = now; if (t >= duration) { seek(duration); play(false); } else seek(t); }
  if (dirty) { dirty = false; renderer.render(scene, camera); }
})(performance.now());
setExplode(0);
window.tester = { parts, groups, seek, play, look, setExplode, render: () => renderer.render(scene, camera) };
