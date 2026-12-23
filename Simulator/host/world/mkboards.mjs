// node world/mkboards.mjs   the boards of the scenarios, read by the dashboard's own reader (board.js) from KiCad files, with the real copper and hole of every pad
import fs from 'fs'; import vm from 'vm';
const src = fs.readFileSync(process.env.BOARD_JS || new URL('../../../dashboard/board.js', import.meta.url), 'utf8'), ctx = vm.createContext({ console }); vm.runInContext(src + ';this.A={readBoard,holdProblems,eyePads}', ctx); const { readBoard, holdProblems, eyePads } = ctx.A;
const out = new URL('./site/boards/', import.meta.url);
export function boardJson(text, useNames) {
  const b = readBoard(text, false), count = {}; for (const p of b.cop.pads) count[p.ref + '.' + p.num] = (count[p.ref + '.' + p.num] || 0) + 1;
  const p0 = b.pads.find(p => count[p.name] === 1 && (c => !c.hole || c.hole.r <= 0.5)(b.cop.pads.find(c => c.ref + '.' + c.num === p.name))), c0 = b.cop.pads.find(c => c.ref + '.' + c.num === p0.name), dx = p0.x - c0.mid.x, dy = p0.y + c0.mid.y, r3 = v => +v.toFixed(3);
  const q = b.pads.map(p => [p, b.cop.pads.filter(c => c.ref + '.' + c.num === p.name).sort((c, e) => Math.hypot(c.mid.x + dx - p.x, dy - c.mid.y - p.y) - Math.hypot(e.mid.x + dx - p.x, dy - e.mid.y - p.y))[0]]);
  const cap = s => [s.a.x + dx, dy - s.a.y, s.b.x + dx, dy - s.b.y, s.r].map(r3);
  const copper = c => { if (c.s.kind === 'cap') return cap(c.s); const P = c.s.pts, n = P.length / 4, m = [0, 1, 2, 3].map(k => { const a = P[(k * n + (n > 1 ? 1 : 0)) % P.length], e = P[(k * n + (n > 1 ? 2 : 1)) % P.length]; return { x: (a.x + e.x) / 2, y: (a.y + e.y) / 2 }; });   // the middles of the four sides
    const L = [[m[0], m[2]], [m[1], m[3]]].sort((a, e) => Math.hypot(e[0].x - e[1].x, e[0].y - e[1].y) - Math.hypot(a[0].x - a[1].x, a[0].y - a[1].y)), g = c.s.grow || 0, long = Math.hypot(L[0][0].x - L[0][1].x, L[0][0].y - L[0][1].y), r = Math.hypot(L[1][0].x - L[1][1].x, L[1][0].y - L[1][1].y) / 2 + g, u = (r - g) / long;   // g: round corners, the points are the inner rectangle
    const at = t => ({ x: L[0][0].x + (L[0][1].x - L[0][0].x) * t, y: L[0][0].y + (L[0][1].y - L[0][0].y) * t }); return cap({ a: at(u), b: at(1 - u), r }); };
  const eye = holdProblems(b, 0).eye;   // no straight sides: lined up by eye, on the two pads the page picks
  return { w: b.w, h: b.h, ...(eye ? { eye, eyePads: eyePads(b.pads, b.w, b.h, 0), outline: b.outline } : {}), pads: q.map(([p, c]) => ({ name: p.name, net: useNames ? p.design : p.net, x: p.x, y: p.y, copper: copper(c), ...(c.hole ? { hole: cap(c.hole) } : {}) })) };
}
export function holesFile(seed) {   // a KiCad file full of drilled pads: every net has one pad on each side of the 45 degree line
  let s = seed; const r = () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 2 ** 32; };
  const K = [['circle', 1.6, 1.6, '0.8'], ['circle', 1.7, 1.7, '1'], ['circle', 2.4, 2.4, '1.2'], ['rect', 2.5, 2.5, '1.3'], ['circle', 3.1, 3.1, '1.5'], ['oval', 2, 3, '1'], ['circle', 6.4, 6.4, '3.2'], ['circle', 4, 4, '2'], ['oval', 2.5, 4.5, 'oval 1 2.5'], ['oval', 3, 5, 'oval 1.6 3'], ['roundrect', 2, 3.2, '1 (offset 0 0.8)'], ['circle', 5, 5, '3.2'], ['rect', 1.8, 3.4, '1.1 (offset 0.2 0)']];
  const at = [], far = (x, y) => at.every(p => Math.hypot(p[0] - x, p[1] - y) > 9), spot = side => { for (;;) { const x = 6 + r() * 88, y = 6 + r() * 88, l = (100 - x - (100 - y)) / Math.SQRT2; if (side * (x + (100 - y) - 100) > 8 && far(x, y)) { at.push([x, y]); return [x, y]; } } };
  let t = '(kicad_pcb (version 20240108) (generator "test")\n(layers (0 "F.Cu" signal) (31 "B.Cu" signal) (44 "Edge.Cuts" user))\n(gr_rect (start 50 30) (end 150 130) (stroke (width 0.1) (type solid)) (fill none) (layer "Edge.Cuts"))\n', n = 0;
  for (let k = 0; k < 13; k++) { const net = `N${k}`; for (const side of [-1, 1]) { const [x, y] = spot(side), q = K[(k + (side > 0 ? 5 : 0)) % K.length], a = Math.floor(r() * 8) * 45; n++;
    t += `(footprint "T:H" (layer "F.Cu") (at ${(50 + x).toFixed(3)} ${(30 + y).toFixed(3)} ${a}) (property "Reference" "H${n}" (at 0 0) (layer "F.SilkS")) (pad "1" thru_hole ${q[0]} (at 0 0 ${a}) (size ${q[1]} ${q[2]}) (drill ${q[3]}) (layers "*.Cu" "*.Mask") (net ${k + 1} "${net}")))\n`; } }
  return t + ')\n';
}
// A board without straight sides, nets with one pad on each side of the 45 degree line. shape: 'round' or 'notched' (cut out exactly where the tester would feel for the edges)
export function shapeFile(seed, shape, W, H, nets) {
  let s = seed; const r = () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 2 ** 32; };
  const X = 100, Y = 80, R = W / 2, st = '(stroke (width 0.1) (type solid)) (fill none) (layer "Edge.Cuts")', at = [];
  const inside = (x, y) => shape === 'round' ? Math.hypot(x, y) < R - 2.5 : Math.abs(x) < W / 2 - 6 && Math.abs(y) < H / 2 - 6;
  const spot = side => { for (;;) { const x = (r() - 0.5) * W, y = (r() - 0.5) * H; if (inside(x, y) && side * (x + y) > 9 && at.every(p => Math.hypot(p[0] - x, p[1] - y) > 4)) { at.push([x, y]); return [x, y]; } } };
  let t = '(kicad_pcb (version 20240108) (generator "test")\n(layers (0 "F.Cu" signal) (31 "B.Cu" signal) (44 "Edge.Cuts" user))\n', n = 0;
  if (shape === 'round') t += `(gr_circle (center ${X} ${Y}) (end ${X + R} ${Y}) ${st})\n`;
  else { const a = W / 2, b = H / 2, P = [[-a, -b], [-19, -b], [-19, -b + 4], [-11, -b + 4], [-11, -b], [a, -b], [a, b], [19, b], [19, b - 4], [11, b - 4], [11, b], [-a, b], [-a, -11], [-a + 4, -11], [-a + 4, -19], [-a, -19]];   // KiCad: y grows towards the front
    P.forEach((p, i) => { const q = P[(i + 1) % P.length]; t += `(gr_line (start ${X + p[0]} ${Y + p[1]}) (end ${X + q[0]} ${Y + q[1]}) (stroke (width 0.1) (type solid)) (layer "Edge.Cuts"))\n`; }); }
  for (let k = 0; k < nets; k++) for (const side of [-1, 1]) { const [x, y] = spot(side), d = [1.6, 2, 2.4][(k + (side > 0)) % 3]; n++;
    t += `(footprint "T:P" (layer "F.Cu") (at ${(X + x).toFixed(3)} ${(Y - y).toFixed(3)}) (property "Reference" "J${n}" (at 0 0) (layer "F.SilkS")) (pad "1" smd circle (at 0 0) (size ${d} ${d}) (layers "F.Cu" "F.Mask") (net ${k + 1} "N${k}")))\n`; }
  return t + ')\n';
}
if (process.argv[1].endsWith('mkboards.mjs')) {
  for (const [n, a] of [['round_100', [5, 'round', 100, 100, 14]], ['round_60', [6, 'round', 60, 60, 8]], ['notched_120x90', [7, 'notched', 120, 90, 14]]]) { const text = shapeFile(...a), j = boardJson(text, true); fs.writeFileSync(new URL(n + '.kicad_pcb', out), text); fs.writeFileSync(new URL(n + '.json', out), JSON.stringify(j)); console.log(n, j.w, j.h, j.pads.length, 'pads, by eye:', j.eye, j.eyePads && j.eyePads.map(i => j.pads[i].name).join(' ')); }
  const K = 'C:/Program Files/KiCad/10.0/share/kicad/demos/pic_programmer/pic_programmer.kicad_pcb';
  const text = holesFile(77); fs.writeFileSync(new URL('holes_100x100.kicad_pcb', out), text); fs.writeFileSync(new URL('holes_100x100.json', out), JSON.stringify(boardJson(text, true)));
  const pic = boardJson(fs.readFileSync(K, 'utf8'), false), old = JSON.parse(fs.readFileSync(new URL('pic_programmer.json', out))); if (!process.env.KEEP) fs.writeFileSync(new URL('pic_programmer.json', out), JSON.stringify(pic));
  console.log('holes', JSON.parse(fs.readFileSync(new URL('holes_100x100.json', out))).pads.length, 'pads; pic', pic.pads.length, 'pads, before', old.pads.length, 'moved beside their hole:', pic.pads.filter(p => { const o = old.pads.find(q => q.name === p.name && Math.hypot(q.x - p.x, q.y - p.y) < 3); return o && Math.hypot(o.x - p.x, o.y - p.y) > 0.02; }).map(p => p.name).join(' '));
  const h = JSON.parse(fs.readFileSync(new URL('holes_100x100.json', out))); console.log(JSON.stringify(h.pads.slice(0, 3)));
}
