// Reads a KiCad .kicad_pcb file in the browser: pads, board outline, and which pads the routed copper joins; also the coordinate file (IPC-D-356 or position file). Served by the ESP32 as /board.js
#pragma once
const char BOARD_JS[] PROGMEM = R"BOARD("use strict";
function parseSexpr(text) {
  let i = 0;
  const n = text.length;
  function skip() {
    while (i < n) {
      const c = text[i];
      if (c === " " || c === "\n" || c === "\r" || c === "\t") i++;
      else break;
    }
  }
  function atom() {
    if (text[i] === '"') {
      i++;
      let s = "";
      while (i < n && text[i] !== '"') {
        if (text[i] === "\\" && i + 1 < n) { s += text[i + 1]; i += 2; }
        else s += text[i++];
      }
      i++;
      return s;
    }
    const start = i;
    while (i < n && !" \n\r\t()".includes(text[i])) i++;
    return text.slice(start, i);
  }
  function list(open) {
    const out = [];
    if (open) out.push(atom()); else i++; // (

    for (;;) {
      skip();
      if (i >= n) throw new Error("Unexpected end of file while reading the PCB");
      if (text[i] === ")") { i++; return out; }
      // a word straight after ")" has lost its "(": some saved files have this, KiCad reads them anyway
      out.push(text[i] === "(" ? list() : text[i - 1] === ")" && text[i] !== '"' ? list(true) : atom());
    }
  }
  skip();
  if (text[i] !== "(") throw new Error("This is not a board file. Choose the layout: .PcbDoc from Altium or .kicad_pcb from KiCad");
  return list();
}

const isList = (v) => Array.isArray(v);
const head = (v) => (isList(v) ? v[0] : null);
const child = (node, name) => node.find((c) => head(c) === name);
const children = (node, name) => node.filter((c) => head(c) === name);
const num = (v) => parseFloat(v);

function rotate(x, y, deg) {
  // KiCad rotation is counter-clockwise on screen with y pointing down
  const r = (-deg * Math.PI) / 180;
  return { x: x * Math.cos(r) - y * Math.sin(r), y: x * Math.sin(r) + y * Math.cos(r) };
}

function outlineFromSegments(segments) {
  if (!segments.length) return null;
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const s of segments) {
    for (const p of [s.a, s.b, ...(s.extra || [])]) {
      minX = Math.min(minX, p.x); maxX = Math.max(maxX, p.x);
      minY = Math.min(minY, p.y); maxY = Math.max(maxY, p.y);
    }
  }
  return { minX, minY, maxX, maxY, width: maxX - minX, height: maxY - minY, segments };
}

const arcSteps = (r, sweep) => Math.max(4, Math.min(400, Math.ceil(Math.abs(sweep) / (2 * Math.acos(1 - 0.01 / Math.max(r, 0.02))))));   // straight pieces, never more than 0.01 mm beside the arc
function arcPoints(start, mid, end) {   // an arc through three points
  const ax = start.x, ay = start.y, bx = mid.x, by = mid.y, cx = end.x, cy = end.y;
  const d = 2 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
  if (Math.abs(d) < 1e-9) return [start, end];
  const ux = ((ax * ax + ay * ay) * (by - cy) + (bx * bx + by * by) * (cy - ay) + (cx * cx + cy * cy) * (ay - by)) / d;
  const uy = ((ax * ax + ay * ay) * (cx - bx) + (bx * bx + by * by) * (ax - cx) + (cx * cx + cy * cy) * (bx - ax)) / d;
  const r = Math.hypot(ax - ux, ay - uy);
  let a0 = Math.atan2(ay - uy, ax - ux), a1 = Math.atan2(by - uy, bx - ux), a2 = Math.atan2(cy - uy, cx - ux);
  const norm = (a) => ((a % (2 * Math.PI)) + 2 * Math.PI) % (2 * Math.PI);
  let ccw = norm(a1 - a0) < norm(a2 - a0);
  let sweep = ccw ? norm(a2 - a0) : -norm(a0 - a2);
  const pts = [];
  const steps = arcSteps(r, sweep);
  for (let k = 0; k <= steps; k++) {
    const a = a0 + (sweep * k) / steps;
    pts.push({ x: ux + r * Math.cos(a), y: uy + r * Math.sin(a) });
  }
  return pts;
}

function rectPoints(g, t) {   // the four corners of a gr_rect, also in a turned footprint
  const s = child(g, "start"), e = child(g, "end"), x0 = num(s[1]), y0 = num(s[2]), x1 = num(e[1]), y1 = num(e[2]);
  return [[x0, y0], [x1, y0], [x1, y1], [x0, y1]].map(([x, y]) => t({ x, y }));
}
function curvePoints(g, t) {   // a Bezier curve: start, two handles, end
  const p = children(child(g, "pts") || [], "xy").map((q) => ({ x: num(q[1]), y: num(q[2]) })), out = [];
  if (p.length !== 4) return p.map(t);
  for (let k = 0; k <= 64; k++) {
    const u = k / 64, v = 1 - u, m = [v * v * v, 3 * v * v * u, 3 * v * u * u, u * u * u];
    out.push(t({ x: m.reduce((n, f, i) => n + f * p[i].x, 0), y: m.reduce((n, f, i) => n + f * p[i].y, 0) }));
  }
  return out;
}
function oldArc(g, t) {   // KiCad 5 and older: "start" is the middle of the circle, "end" the first point, then the angle
  const c = child(g, "start"), e = child(g, "end"), w = child(g, "angle"), cx = num(c[1]), cy = num(c[2]), ex = num(e[1]), ey = num(e[2]);
  if (!w) return [t({ x: cx, y: cy }), t({ x: ex, y: ey })];
  const R = Math.hypot(ex - cx, ey - cy), a = Math.atan2(ey - cy, ex - cx), s = (num(w[1]) * Math.PI) / 180, n = arcSteps(R, s), out = [];
  for (let k = 0; k <= n; k++) out.push(t({ x: cx + R * Math.cos(a + (s * k) / n), y: cy + R * Math.sin(a + (s * k) / n) }));
  return out;
}

function edgeSegmentsFrom(node, transform) {
  // gr_line / gr_rect / gr_arc / gr_circle / gr_poly (and fp_* inside footprints) on Edge.Cuts
  const segs = [];
  const t = transform || ((p) => p);
  for (const g of node) {
    if (!isList(g)) continue;
    const kind = head(g);
    if (!/^(gr|fp)_(line|rect|arc|circle|poly|curve)$/.test(kind)) continue;
    const layer = child(g, "layer");
    if (!layer || layer[1] !== "Edge.Cuts") continue;
    const pt = (name) => { const c = child(g, name); return c ? t({ x: num(c[1]), y: num(c[2]) }) : null; };
    const shape = kind.slice(3);
    if (shape === "line") segs.push({ a: pt("start"), b: pt("end") });
    else if (shape === "rect") {
      const q = rectPoints(g, t);
      for (let k = 0; k < 4; k++) segs.push({ a: q[k], b: q[(k + 1) % 4] });
    } else if (shape === "arc") {
      const s = pt("start"), m = pt("mid"), e = pt("end");
      if (m) {
        const pts = arcPoints(s, m, e);
        for (let k = 0; k < pts.length - 1; k++) segs.push({ a: pts[k], b: pts[k + 1] });
      } else if (s && e) {
        const pts = oldArc(g, t);
        for (let k = 0; k < pts.length - 1; k++) segs.push({ a: pts[k], b: pts[k + 1] });
      }
    } else if (shape === "curve") {
      const pts = curvePoints(g, t);
      for (let k = 0; k < pts.length - 1; k++) segs.push({ a: pts[k], b: pts[k + 1] });
    } else if (shape === "circle") {
      const c = pt("center"), e = pt("end");
      const r = Math.hypot(e.x - c.x, e.y - c.y), n = 4 * arcSteps(r, Math.PI / 2);
      for (let k = 0; k < n; k++) {
        const a0 = (k / n) * 2 * Math.PI, a1 = ((k + 1) / n) * 2 * Math.PI;
        segs.push({ a: { x: c.x + r * Math.cos(a0), y: c.y + r * Math.sin(a0) }, b: { x: c.x + r * Math.cos(a1), y: c.y + r * Math.sin(a1) } });
      }
    } else if (shape === "poly") {
      const ptsNode = child(g, "pts");
      const pts = ptsNode ? children(ptsNode, "xy").map((p) => t({ x: num(p[1]), y: num(p[2]) })) : [];
      for (let k = 0; k < pts.length; k++) segs.push({ a: pts[k], b: pts[(k + 1) % pts.length] });
    }
  }
  return segs;
}


// ---- Copper: which pads the routed copper really joins (tracks, arcs, vias, filled zones, copper drawings) ----
// Every piece of copper is a "capsule" (a line with a round end, radius r) or a polygon, on one or more layers.
// Two pieces on the same layer that overlap or touch are joined. Net names are not used for this: only the geometry.
const TOUCH = 0.0005;   // mm
function segSeg(a, b, c, d) {   // shortest distance between the lines a-b and c-d
  const cross = (p, q, r) => (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x);
  const d1 = cross(c, d, a), d2 = cross(c, d, b), d3 = cross(a, b, c), d4 = cross(a, b, d);
  if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) return 0;
  return Math.min(ptSeg(a, c, d), ptSeg(b, c, d), ptSeg(c, a, b), ptSeg(d, a, b));
}
function ptSeg(p, a, b) {
  const dx = b.x - a.x, dy = b.y - a.y, l = dx * dx + dy * dy;
  const t = l ? Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.y - a.y) * dy) / l)) : 0;
  return Math.hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}
function inside(p, pts) {   // even-odd rule
  let c = false;
  for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) {
    const a = pts[i], b = pts[j];
    if ((a.y > p.y) !== (b.y > p.y) && p.x < ((b.x - a.x) * (p.y - a.y)) / (b.y - a.y) + a.x) c = !c;
  }
  return c;
}
function shapeDist(s, t) {   // <= 0: the two shapes overlap
  if (s.kind === "cap" && t.kind === "cap") return segSeg(s.a, s.b, t.a, t.b) - s.r - t.r;
  if (s.kind === "poly" && t.kind === "cap") return shapeDist(t, s);
  if (s.kind === "cap") {
    if (inside(s.a, t.pts)) return -1;
    let m = Infinity;
    for (let i = 0; i < t.pts.length; i++) m = Math.min(m, segSeg(s.a, s.b, t.pts[i], t.pts[(i + 1) % t.pts.length]));
    return m - s.r - (t.grow || 0);
  }
  if (inside(s.pts[0], t.pts) || inside(t.pts[0], s.pts)) return -1;
  let m = Infinity;
  for (let i = 0; i < s.pts.length; i++)
    for (let j = 0; j < t.pts.length; j++) m = Math.min(m, segSeg(s.pts[i], s.pts[(i + 1) % s.pts.length], t.pts[j], t.pts[(j + 1) % t.pts.length]));
  return m - (s.grow || 0) - (t.grow || 0);
}
function box(s) {
  if (s.kind === "cap") return [Math.min(s.a.x, s.b.x) - s.r, Math.min(s.a.y, s.b.y) - s.r, Math.max(s.a.x, s.b.x) + s.r, Math.max(s.a.y, s.b.y) + s.r];
  let b = [Infinity, Infinity, -Infinity, -Infinity];
  for (const p of s.pts) b = [Math.min(b[0], p.x), Math.min(b[1], p.y), Math.max(b[2], p.x), Math.max(b[3], p.y)];
  const g = s.grow || 0;   // a polygon whose outline has a width
  return [b[0] - g, b[1] - g, b[2] + g, b[3] + g];
}
// board position c, size w x h, turned deg. round: the corners' radius, cut: { size, names } of cut corners, lean: [dx, dy] of a trapezoid
function padShape(kind, c, w, h, deg, round, cut, lean) {
  const rot = (x, y) => { const q = rotate(x, y, deg); return { x: c.x + q.x, y: c.y + q.y }; };
  if (kind === "circle") return { kind: "cap", a: c, b: c, r: w / 2 };
  if (kind === "oval") {
    const l = Math.abs(w - h) / 2;
    return w >= h ? { kind: "cap", a: rot(-l, 0), b: rot(l, 0), r: h / 2 } : { kind: "cap", a: rot(0, -l), b: rot(0, l), r: w / 2 };
  }
  const x = w / 2, y = h / 2, r = kind === "roundrect" ? Math.min(x, y, round) : 0, [lx, ly] = kind === "trapezoid" && lean ? [lean[0] / 2, lean[1] / 2] : [0, 0];
  const poly = (pts, grow) => ({ kind: "poly", pts: pts.map(([u, v]) => rot(u, v)), grow });
  if (!cut) return poly([[-x + r + ly, -y + r - lx], [x - r - ly, -y + r + lx], [x - r + ly, y - r - lx], [-x + r - ly, y - r + lx]], r);
  const pts = [], n = arcSteps(r, Math.PI / 2);
  ["top_left", "top_right", "bottom_right", "bottom_left"].forEach((name, i) => {
    const sx = i === 0 || i === 3 ? -1 : 1, sy = i < 2 ? -1 : 1, a = [sx * x, sy * (y - cut.size)], b = [sx * (x - cut.size), sy * y];
    if (cut.names.includes(name)) pts.push(...(i % 2 ? [b, a] : [a, b]));
    else for (let k = 0; k <= (r ? n : 0); k++) { const t = Math.PI + ((i + (r ? k / n : 0)) * Math.PI) / 2; pts.push([sx * (x - r) + r * Math.cos(t), sy * (y - r) + r * Math.sin(t)]); }
  });
  return poly(pts, 0);
}

function copperGroups(root) {
  // layers of copper in stack order, front first
  const order = (n) => (n === "F.Cu" ? 0 : n === "B.Cu" ? 999 : parseInt(n.slice(2)) || 500);
  const layersNode = child(root, "layers") || [], version = num((child(root, "version") || [])[1]) || 0;
  // In KiCad 5 and older the copper layers could be renamed, and the file used the new names everywhere. Their numbers stay: 0 is the front, 31 the back.
  const given = new Map();
  if (version < 20200000) for (const l of layersNode) if (isList(l) && +l[0] < 32 && !/\.Cu$/.test(l[1])) { const c = +l[0] === 0 ? "F.Cu" : +l[0] === 31 ? "B.Cu" : `In${l[0]}.Cu`; given.set(l[1], c); l[1] = c; }
  if (given.size) (function rename(n) {
    for (const c of n) if (isList(c)) { if (c[0] === "layer" || c[0] === "layers") for (let i = 1; i < c.length; i++) if (given.has(c[i])) c[i] = given.get(c[i]); rename(c); }
  })(root);
  const cu = layersNode.filter((l) => isList(l) && /\.Cu$/.test(l[1])).map((l) => l[1]).sort((a, b) => order(a) - order(b));
  const expand = (names) => {
    const out = new Set();
    for (const n of names) {
      if (n === "*.Cu") cu.forEach((l) => out.add(l));
      else if (n === "F&B.Cu") { out.add("F.Cu"); out.add("B.Cu"); }
      else if (cu.includes(n)) out.add(n);
    }
    return [...out];
  };
  const span = (a, b) => cu.filter((l) => order(l) >= Math.min(order(a), order(b)) && order(l) <= Math.max(order(a), order(b)));
  let items = [];   // { layer, s, owner }
  const owners = [];  // what each owner is: { kind, net, name?, pad? }
  const add = (owner, layer, s) => items.push({ layer, s, owner, b: box(s) });
  const strokeW = (g) => { const st = child(g, "stroke"), w = st ? child(st, "width") : child(g, "width"); return w ? num(w[1]) : 0; };
  // KiCad 5 and older did not write it down: a polygon was always filled, a circle when its line had no width
  const filled = (g) => { const f = child(g, "fill"); return f ? !/^(none|no)$/.test(f[1]) : /_poly$/.test(g[0]) || (/_(circle|rect)$/.test(g[0]) && !strokeW(g)); };
  function drawing(g, t, ownerOf, on) {
    // gr_* / fp_* on a copper layer: copper that is drawn instead of routed (net ties, antennas, logos), or a piece of a custom pad (on: its layers)
    const kind = head(g);
    if (!/^(gr|fp)_(line|rect|arc|circle|poly|curve)$/.test(kind)) return;
    const layer = child(g, "layer");
    if (on) { for (const l of on) drawing([...g.filter((c) => head(c) !== "layer"), ["layer", l]], t, ownerOf); return; }
    if (!layer || !cu.includes(layer[1])) return;
    const L = layer[1], r = strokeW(g) / 2, pt = (name) => { const c = child(g, name); return c ? t({ x: num(c[1]), y: num(c[2]) }) : null; };
    const o = ownerOf();
    const chain = (pts, close) => { for (let k = 0; k < pts.length - (close ? 0 : 1); k++) add(o, L, { kind: "cap", a: pts[k], b: pts[(k + 1) % pts.length], r }); };
    const shape = kind.slice(3);
    let pts = null, close = true;
    if (shape === "line") { pts = [pt("start"), pt("end")]; close = false; }
    else if (shape === "rect") pts = rectPoints(g, t);
    else if (shape === "arc") { const s = pt("start"), m = pt("mid"), e = pt("end"); if (s && e) { pts = m ? arcPoints(s, m, e) : oldArc(g, t); close = false; } }
    else if (shape === "curve") { pts = curvePoints(g, t); close = false; }
    else if (shape === "circle") { const c = pt("center"), e = pt("end"), R = Math.hypot(e.x - c.x, e.y - c.y), n = 4 * arcSteps(R, Math.PI / 2); pts = []; for (let k = 0; k < n; k++) pts.push({ x: c.x + R * Math.cos((2 * k * Math.PI) / n), y: c.y + R * Math.sin((2 * k * Math.PI) / n) }); }
    else { const p = child(g, "pts"); pts = p ? children(p, "xy").map((q) => t({ x: num(q[1]), y: num(q[2]) })) : []; }
    if (!pts || pts.length < 2 || pts.some((p) => !p)) return;
    if (close && filled(g) && pts.length > 2) add(o, L, { kind: "poly", pts });
    chain(pts, close);
  }
  // KiCad writes some characters of a name as a word: SDA{slash}SCL
  const WORDS = { slash: "/", backslash: "\\", dblquote: '"', quote: "'", lt: "<", gt: ">", bar: "|", comma: ",", colon: ":", space: " ", dollar: "$", tab: " ", return: " ", brace: "{" };
  const plainName = (t) => t.replace(/\{(slash|backslash|dblquote|quote|lt|gt|bar|comma|colon|space|dollar|tab|return|brace)\}/g, (_, k) => WORDS[k]);
  const netOf = (node, names) => { const n = child(node, "net"); return n ? plainName(n.length > 2 ? n[2] : names[n[1]] || n[1]) : ""; };
  const names = Object.create(null);
  for (const n of children(root, "net")) names[n[1]] = n[2] !== undefined ? n[2] : n[1];
  // KiCad 9 and later: a pad or a via can look different on the back and inside. -> how it looks on a layer, undefined = as on the front
  const padstack = (g) => { const l = children(child(g, "padstack") || [], "layer"); return (n) => l.find((x) => x[1] === n) || (n === "F.Cu" || n === "B.Cu" ? undefined : l.find((x) => x[1] === "Inner")); };
  // KiCad can leave out the ring around a hole on the layers where nothing reaches it ("connected layers only"): there only the wall of the hole is left.
  const loose = [];
  function mayMiss(g, from, o, L, ends, wall) {   // the items from this number on are the rings of the pad or via g
    const on = (n) => { const c = child(g, n); return !!c && c[1] !== "no"; };
    const only = on("start_end_only"), keep = only || on("keep_end_layers"), list = child(g, "zone_layer_connections");   // the layers where a zone reaches it
    if (!only && !on("remove_unused_layers")) return;
    const rings = L.filter((l) => !(keep && ends.includes(l))).map((l) => ({ o, l, wall, there: !only && !!list && list.includes(l), never: only }));
    for (let i = from; i < items.length; i++) { const r = rings.find((r) => r.l === items[i].layer); if (r) items[i].ring = r; }
    for (const r of rings) { loose.push(r); add(o, r.l, wall); }
  }
  const pads = [], parts = [];
  for (const fp of children(root, "footprint").concat(children(root, "module"))) {
    const at = child(fp, "at") || ["at", 0, 0], turn = num(at[3] || 0) || 0;
    const toBoard = (p) => { const r = rotate(p.x, p.y, turn); return { x: num(at[1]) + r.x, y: num(at[2]) + r.y }; };
    const prop = children(fp, "property").find((p) => p[1] === "Reference"), old = children(fp, "fp_text").find((p) => p[1] === "reference");
    const ref = prop ? prop[2] : old ? old[2] : "?";
    const side = (child(fp, "layer") || [])[1] === "B.Cu" ? "bottom" : "top";
    const pins = children(fp, "pad").filter((p) => child(p, "at")).map((p) => { const a = child(p, "at"); return { n: p[1], ...toBoard({ x: num(a[1]), y: num(a[2]) }) }; });
    const middle = (k) => { const l = pins.map((p) => p[k]); return (Math.min(...l) + Math.max(...l)) / 2; };   // between its outermost pads
    parts.push({ ref, x: num(at[1]), y: num(at[2]), rot: turn, side, mid: pins.length ? { x: middle("x"), y: middle("y") } : null, first: pins.find((p) => p.n === "1") });
    for (const g of fp) if (isList(g)) drawing(g, toBoard, () => { owners.push({ kind: "drawing", net: "" }); return owners.length - 1; });
    for (const pad of children(fp, "pad")) {
      const pos = child(pad, "at");
      if (!pos || pad[2] === "np_thru_hole") continue;
      const c = toBoard({ x: num(pos[1]), y: num(pos[2]) }), deg = num(pos[3] || 0) || 0;
      const L = expand(child(pad, "layers") || []);
      const drill = child(pad, "drill"), slot = !!drill && drill[1] === "oval", hole = drill ? num(isList(drill[1]) ? 0 : slot ? drill[2] : drill[1]) || 0 : 0;
      const hole2 = slot && !isList(drill[3]) && num(drill[3]) || hole, reach = rotate(Math.max(0, hole - hole2) / 2, Math.max(0, hole2 - hole) / 2, deg);
      const names2 = (child(pad, "layers") || []).slice(1), open = ["F", "B"].filter((f) => names2.some((n) => n === "*.Mask" || n === "F&B.Mask" || n === f + ".Mask"));   // sides without solder mask over the pad
      const net = netOf(pad, names);
      owners.push({ kind: "pad", net });
      const o = owners.length - 1, from = items.length;
      const look = (own, on) => {   // the pad's copper on these layers. own: how it looks there, if it is not the same everywhere
        const as = own || pad, size = child(as, "size") || child(pad, "size") || [0, 0, 0], w = num(size[1]), h = num(size[2] || size[1]), shape = own ? (child(own, "shape") || pad.slice(2))[1] : pad[3];
        const shift = own ? child(own, "offset") : drill && child(drill, "offset"), q0 = shift ? rotate(num(shift[1]), num(shift[2]), deg) : { x: 0, y: 0 }, mid = { x: c.x + q0.x, y: c.y + q0.y };   // the copper may sit beside its hole
        const custom = shape === "custom", kind = custom ? (child(child(as, "options") || [], "anchor") || [])[1] || "rect" : shape;
        const rr = child(as, "roundrect_rratio"), cr = child(as, "chamfer_ratio"), at = child(as, "chamfer"), lean = child(as, "rect_delta"), m = Math.min(w, h);
        const s = padShape(kind, mid, w, h, deg, m * (rr ? num(rr[1]) : 0.25), kind === "roundrect" && cr && at ? { size: m * num(cr[1]), names: at } : null, lean && [num(lean[1]), num(lean[2])]);
        if (custom && on.length) for (const g of child(as, "primitives") || []) if (isList(g)) drawing(g, (p) => { const q = rotate(p.x, p.y, deg); return { x: c.x + q.x, y: c.y + q.y }; }, () => o, on);
        for (const l of on) add(o, l, s);
        return { s, mid, area: w * h };
      };
      const other = padstack(pad), front = look(null, L.filter((l) => !other(l))), back = other("B.Cu");
      for (const l of L) if (other(l)) look(other(l), [l]);
      const drilled = hole ? { a: { x: c.x - reach.x, y: c.y - reach.y }, b: { x: c.x + reach.x, y: c.y + reach.y }, r: Math.min(hole, hole2) / 2 } : null;
      if (drilled) mayMiss(pad, from, o, L, ["F.Cu", "B.Cu"], { kind: "cap", a: drilled.a, b: drilled.b, r: drilled.r });
      pads.push({ owner: o, ref, num: pad[1], net, c, ...front, back: back && L.includes("B.Cu") ? look(back, []) : front, layers: L, open, hole: drilled, side, fpAt: { x: num(at[1]), y: num(at[2]), rot: turn } });
    }
  }
  for (const g of root) if (isList(g)) drawing(g, (p) => p, () => { owners.push({ kind: "drawing", net: "" }); return owners.length - 1; });
  let tracks = 0, vias = 0, zones = 0, unfilled = [];
  for (const g of root.concat(...children(root, "footprint").map((f) => children(f, "zone")))) {   // a part can bring its own zones, written in the board's coordinates
    if (!isList(g)) continue;
    const k = head(g);
    if (k === "segment" || k === "arc") {
      const l = child(g, "layer"), w = child(g, "width");
      if (!l || !cu.includes(l[1])) continue;
      const p = (n) => { const c = child(g, n); return { x: num(c[1]), y: num(c[2]) }; };
      owners.push({ kind: "track", net: netOf(g, names) });
      const o = owners.length - 1, r = num(w ? w[1] : 0.2) / 2;
      const pts = k === "arc" && child(g, "mid") ? arcPoints(p("start"), p("mid"), p("end")) : [p("start"), p("end")];
      for (let i = 0; i + 1 < pts.length; i++) add(o, l[1], { kind: "cap", a: pts[i], b: pts[i + 1], r });
      tracks++;
    } else if (k === "via") {
      const a = child(g, "at"), sz = child(g, "size"), ly = child(g, "layers") || [], dr = child(g, "drill");
      const c = { x: num(a[1]), y: num(a[2]) }, ends = ly.slice(1).filter((n) => cu.includes(n));
      const L = ends.length === 2 ? span(ends[0], ends[1]) : cu;
      owners.push({ kind: "via", net: netOf(g, names) });
      const o = owners.length - 1, from = items.length;
      const other = padstack(g), wide = (l) => num((child(other(l) || [], "size") || sz)[1]) / 2;
      for (const l of L) add(o, l, { kind: "cap", a: c, b: c, r: wide(l) });
      mayMiss(g, from, o, L, ends, { kind: "cap", a: c, b: c, r: num(dr ? dr[1] : 0.3) / 2 });
      vias++;
    } else if (k === "zone") {
      const fills = children(g, "filled_polygon");
      const zl = child(g, "layer") || child(g, "layers") || [];
      const keep = child(g, "keepout"), on = expand(zl.slice(1));   // one zone can lie on several layers: "F&B.Cu", "*.Cu"
      if (keep || !on.length) continue;
      // KiCad 5 and older drew the outline of a fill with a pen as wide as the zone's least thickness: the copper reaches half of it further
      const pen = child(g, "min_thickness"), flat = child(g, "filled_areas_thickness"), grow = pen && version < 20250000 && !(flat && flat[1] === "no") ? num(pen[1]) / 2 : 0;
      const net = netOf(g, names);
      if (!fills.length) { if (net) unfilled.push(net); continue; }
      for (const f of fills) {
        const l = child(f, "layer"), ptsNode = child(f, "pts");
        if (!ptsNode) continue;
        const pts = [];
        for (const q of ptsNode) {
          if (head(q) === "xy") pts.push({ x: num(q[1]), y: num(q[2]) });
          else if (head(q) === "arc") { const p = (n) => { const c = child(q, n); return { x: num(c[1]), y: num(c[2]) }; }; pts.push(...arcPoints(p("start"), p("mid"), p("end"))); }
        }
        if (pts.length < 3) continue;
        owners.push({ kind: "zone", net });
        add(owners.length - 1, l ? l[1] : on[0], { kind: "poly", pts, grow });   // KiCad 5: one layer for each zone, not repeated at the fill
      }
      zones++;
    }
  }

  // which of the loose rings are there: a zone reaches it (KiCad lists those layers), or a track, a via or a pad of its net reaches the hole on that layer
  if (loose.length) {
    const same = new Map(), key = (l, o) => l + "|" + owners[o].net;
    for (const it of items) if (!it.ring && /track|via|pad/.test(owners[it.owner].kind)) { const k = key(it.layer, it.owner); if (!same.has(k)) same.set(k, []); same.get(k).push(it); }
    for (const r of loose) if (!r.there && !r.never) {
      const b = box(r.wall);
      r.there = (same.get(key(r.l, r.o)) || []).some((it) => it.owner !== r.o && it.b[0] <= b[2] && it.b[2] >= b[0] && it.b[1] <= b[3] && it.b[3] >= b[1] && shapeDist(it.s, r.wall) <= TOUCH);
    }
    items = items.filter((it) => !it.ring || it.ring.there);
    const gone = new Set(loose.filter((r) => !r.there).map((r) => r.o + r.l));
    for (const p of pads) { p.bare = p.layers.filter((l) => gone.has(p.owner + l)); p.layers = p.layers.filter((l) => !p.bare.includes(l)); }   // no ring: nothing for a needle
  }

  // join: a grid of 2 mm cells per layer, then exact checks
  const up = owners.map((_, i) => i);
  const find = (i) => { while (up[i] !== i) i = up[i] = up[up[i]]; return i; };
  const join = (i, j) => { i = find(i); j = find(j); if (i !== j) up[Math.max(i, j)] = Math.min(i, j); };
  const CELL = 2, grid = new Map();
  const zoneEdges = [];   // big polygons go in as their edges, small ones whole
  items.forEach((it, n) => {
    if (it.s.kind === "poly" && it.s.pts.length > 16) {
      const P = it.s.pts;
      it.bands = bandIndex(P);
      for (let i = 0; i < P.length; i++) {
        const e = { owner: it.owner, layer: it.layer, s: { kind: "cap", a: P[i], b: P[(i + 1) % P.length], r: it.s.grow || 0 }, edgeOf: n };
        e.b = box(e.s);
        zoneEdges.push(e);
      }
    } else put(it);
  });
  function put(it) {
    for (let gx = Math.floor(it.b[0] / CELL); gx <= Math.floor(it.b[2] / CELL); gx++)
      for (let gy = Math.floor(it.b[1] / CELL); gy <= Math.floor(it.b[3] / CELL); gy++) {
        const key = it.layer + "|" + gx + "|" + gy;
        let cell = grid.get(key);
        if (!cell) grid.set(key, (cell = []));
        cell.push(it);
      }
  }
  zoneEdges.forEach(put);
  const near = (a, b) => a.b[0] <= b.b[2] + TOUCH && b.b[0] <= a.b[2] + TOUCH && a.b[1] <= b.b[3] + TOUCH && b.b[1] <= a.b[3] + TOUCH;
  for (const cell of grid.values()) {
    for (let i = 0; i < cell.length; i++)
      for (let j = i + 1; j < cell.length; j++) {
        const a = cell[i], b = cell[j];
        if (a.owner === b.owner || find(a.owner) === find(b.owner) || !near(a, b)) continue;
        if (a.edgeOf !== undefined && b.edgeOf !== undefined && shapeDist(a.s, b.s) > TOUCH) continue;   // two zone outlines that do not cross
        if (shapeDist(a.s, b.s) <= TOUCH) join(a.owner, b.owner);
      }
  }
  // pieces lying wholly inside a filled zone touch no edge of it: test one point of each
  const big = items.filter((it) => it.bands);
  for (const z of big)
    for (const it of items) {
      if (it.layer !== z.layer || it === z || it.owner === z.owner || find(it.owner) === find(z.owner)) continue;
      if (it.b[0] < z.b[0] || it.b[2] > z.b[2] || it.b[1] < z.b[1] || it.b[3] > z.b[3]) continue;
      const p = it.s.kind === "cap" ? it.s.a : it.s.pts[0];
      if (bandInside(p, z.s.pts, z.bands)) join(it.owner, z.owner);
    }

  // name each group after the net most of its pads belong to
  const groups = new Map();
  for (const p of pads) {
    const g = find(p.owner);
    if (!groups.has(g)) groups.set(g, { pads: [], nets: new Map() });
    const G = groups.get(g);
    G.pads.push(p);
    if (p.net) G.nets.set(p.net, (G.nets.get(p.net) || 0) + 1);
  }
  const partsOfNet = new Map(), merged = [];
  for (const G of groups.values()) {
    const nets = [...G.nets.keys()];
    if (nets.length > 1) merged.push(nets);
    for (const n of nets) partsOfNet.set(n, (partsOfNet.get(n) || 0) + 1);
  }
  const split = [...partsOfNet].filter(([, k]) => k > 1).map(([net, parts]) => ({ net, parts }));
  const seen = new Map();
  let lone = 0;
  for (const G of groups.values()) {
    const nets = [...G.nets.keys()].sort((a, b) => G.nets.get(b) - G.nets.get(a));
    let label = nets.length ? nets.join(" + ") : "no net " + ++lone;
    if (nets.length === 1 && partsOfNet.get(nets[0]) > 1) { const k = (seen.get(nets[0]) || 0) + 1; seen.set(nets[0], k); label = nets[0] + " (copper part " + k + ")"; }
    for (const p of G.pads) p.group = label;
  }
  return { pads, parts, split, merged, tracks, vias, zones, unfilled, layers: cu.length };
}
function bandIndex(P) {
  let lo = Infinity, hi = -Infinity;
  for (const p of P) { lo = Math.min(lo, p.y); hi = Math.max(hi, p.y); }
  const H = 0.5, n = Math.max(1, Math.ceil((hi - lo) / H) + 1), bands = Array.from({ length: n }, () => []);
  for (let i = 0; i < P.length; i++) {
    const a = P[i], b = P[(i + 1) % P.length];
    for (let k = Math.floor((Math.min(a.y, b.y) - lo) / H); k <= Math.floor((Math.max(a.y, b.y) - lo) / H); k++) bands[k].push(i);
  }
  return { lo, H, bands };
}
function bandInside(p, P, B) {
  const k = Math.floor((p.y - B.lo) / B.H);
  if (k < 0 || k >= B.bands.length) return false;
  let c = false;
  for (const i of B.bands[k]) {
    const a = P[i], b = P[(i + 1) % P.length];
    if ((a.y > p.y) !== (b.y > p.y) && p.x < ((b.x - a.x) * (p.y - a.y)) / (b.y - a.y) + a.x) c = !c;
  }
  return c;
}

// ---- The layout file: a KiCad board (.kicad_pcb) is text already, an Altium board (.PcbDoc) is turned into it ----
function boardText(bytes) {
  const is = (...l) => l.every((x, i) => bytes[i] === x);
  if (is(0xd0, 0xcf, 0x11, 0xe0)) return altiumBoard(bytes);
  if (is(0x50, 0x4b)) throw new Error("This is a zip file. Unpack it first, then choose the board in it: .PcbDoc from Altium or .kicad_pcb from KiCad");
  const text = new TextDecoder().decode(bytes), start = text.slice(0, 3000);
  if (/\|RECORD=Board/i.test(start)) throw new Error("This Altium board was saved as text. In Altium choose File > Save As and the type PCB Binary Files (*.PcbDoc), then load that file");
  if (/^\s*\[Design\]/i.test(start)) throw new Error("This is an Altium project. Choose the board of the project, the file that ends with .PcbDoc");
  return text;
}

// An Altium board is a small file system (Microsoft's compound file) with one table for each kind of thing: Pads6, Tracks6, Vias6, Regions6 ...
// altiumBoard() turns it into the text of a KiCad board, so both kinds are checked, stored and tested the same way from there on.
// Altium counts in 1/10000 mil, its y points upwards, and 65535 means "none".
function compoundFile(b) {   // -> a function that gives the bytes of one of the files inside, or null
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength), u = (p) => v.getUint32(p, true), S = 1 << v.getUint16(30, true), M = 1 << v.getUint16(32, true), END = 0xfffffffa;
  const at = (n) => (n + 1) * S, list = (n) => Array.from({ length: S / 4 }, (_, i) => u(at(n) + 4 * i)), max = b.length / M + 9;
  const chain = (n, table) => { const out = []; for (; n < END; n = table[n]) { if (n === undefined || out.length > max) throw new RangeError(); out.push(n); } return out; };
  const where = Array.from({ length: 109 }, (_, i) => u(76 + 4 * i));   // the sectors that hold the table of sectors
  for (let n = u(68), k = 0; n < END; k++) { if (k > max) throw new RangeError(); const l = list(n); n = l.pop(); where.push(...l); }
  const fat = [];
  for (const n of where) if (n < END) for (const x of list(n)) fat.push(x);
  const join = (parts, size) => { const out = new Uint8Array(size); let p = 0; for (const q of parts) { const s = q.subarray(0, size - p); out.set(s, p); p += s.length; } if (p < size) throw new RangeError(); return out; };
  const big = (n, size) => join(chain(n, fat).map((s) => b.subarray(at(s), at(s) + S)), size);
  const dirs = [];
  for (const s of chain(u(48), fat)) for (let p = at(s); p < at(s) + S; p += 128) {
    let name = "";
    for (let k = 0; k < v.getUint16(p + 64, true) / 2 - 1; k++) name += String.fromCharCode(v.getUint16(p + 2 * k, true));
    dirs.push({ name: name.toLowerCase(), type: b[p + 66], near: [u(p + 68), u(p + 72)], sub: u(p + 76), start: u(p + 116), size: u(p + 120) });
  }
  const files = new Map(), seen = new Set(), walk = [[dirs[0].sub, ""]];
  while (walk.length) {
    const [i, path] = walk.pop(), d = dirs[i];
    if (!d || seen.has(i)) continue;
    seen.add(i);
    for (const n of d.near) walk.push([n, path]);
    if (d.type === 2) files.set(path + d.name, d); else if (d.type === 1) walk.push([d.sub, path + d.name + "/"]);
  }
  let mini = null, small = null;   // files under 4 kB share a file of their own
  return (path) => {
    const d = files.get(path.toLowerCase());
    if (!d) return null;
    if (d.size >= u(56)) return big(d.start, d.size);
    if (!mini) { mini = dirs[0].size ? big(dirs[0].start, dirs[0].size) : new Uint8Array(0); small = chain(u(60), fat).flatMap(list); }
    return join(chain(d.start, small).map((s) => mini.subarray(s * M, s * M + M)), d.size);
  };
}
function altiumBoard(bytes) {
  try { return altiumText(compoundFile(bytes)); }
  catch (e) { if (e instanceof RangeError || e instanceof TypeError) throw new Error("This Altium file is damaged or was not copied completely"); throw e; }
}
function altiumText(read) {
  const NONE = 65535, table = (name) => read(name + "/Data") || new Uint8Array(0), view = (s) => new DataView(s.buffer, s.byteOffset, s.byteLength);
  if (!read("Board6/Data")) throw new Error(read("FileHeader") && read("Storage") ? "This is an Altium schematic. Choose the board, the file that ends with .PcbDoc" : "This Altium file has no board in it. Choose the file that ends with .PcbDoc");
  // a line of text: |NAME=GND|LAYER=TOP|... A name with other letters is there a second time, as %UTF8%NAME
  const line = (s) => {
    let t = "";
    for (let i = 0; i < s.length; i += 8192) t += String.fromCharCode(...s.subarray(i, i + 8192));
    const o = Object.create(null);
    for (const f of t.replace(/\0+$/, "").split("|")) { const k = f.indexOf("="); if (k > 0) o[f.slice(0, k).toUpperCase()] = f.slice(k + 1); }
    for (const k in o) if (k.startsWith("%UTF8%")) o[k.slice(6)] = new TextDecoder().decode(Uint8Array.from(o[k], (c) => c.charCodeAt(0)));
    return o;
  };
  // the tables: things in words have their length in front, things in numbers their kind and then one or more blocks with a length each
  const cut = (name, blocks, kind) => {
    const s = table(name), v = view(s), out = [];
    for (let p = 0; p + 4 <= s.length;) { p += kind; const l = []; for (let i = 0; i < blocks; i++) { const n = v.getUint32(p, true); if (p + 4 + n > s.length) throw new RangeError(); l.push(s.subarray(p + 4, p + 4 + n)); p += 4 + n; } out.push(l); }
    return out;
  };
  const lines = (name) => cut(name, 1, 0).map(([s]) => line(s)), things = (name, blocks = 1) => cut(name, blocks, 1);
  const word = (s) => String.fromCharCode(...s.subarray(1, 1 + s[0]));
  const mil = (t) => parseFloat(t) * 0.0254 || 0, int = (v, p) => v.getInt32(p, true) * 2.54e-6, index = (v, p) => v.getUint16(p, true);
  const F = (x) => String(+x.toFixed(4) || 0), Q = (t) => '"' + String(t).replace(/[\\"]/g, "\\$&").replace(/[\r\n]+/g, " ") + '"', xy = (name, p) => `(${name} ${F(p.x)} ${F(p.y)})`;
  const point = (v, p) => ({ x: int(v, p), y: -int(v, p + 4) });   // y downwards from here on
  const out = [];

  // the copper layers from top to bottom. Altium's numbers: 1 top, 2 to 31 inside, 32 bottom, 39 to 54 planes, 74 all of them
  const B = Object.assign({}, ...lines("Board6")), stack = [];
  for (let l = 1; l && !stack.includes(l); l = +B[`LAYER${l}NEXT`] || 0) stack.push(l);
  if (stack.length < 2 && !("LAYER1NEXT" in B)) stack.push(32);
  const cu = new Map(stack.map((l, i) => [l, l === 1 ? "F.Cu" : l === 32 ? "B.Cu" : `In${i}.Cu`])), planes = stack.filter((l) => l > 32);
  const on = (l) => (l === 74 ? stack : stack.includes(l) ? [l] : []);
  const number = (name) => (/^MID\d+$/.test(name) ? +name.slice(3) + 1 : /^PLANE\d+$/.test(name) ? +name.slice(5) + 38 : { TOP: 1, BOTTOM: 32, MULTILAYER: 74 }[name]);
  const nets = lines("Nets6").map((r) => r.NAME || ""), net = (i) => (i === NONE ? "" : nets[i] || ""), N = (name) => (name ? ` (net ${Q(name)})` : "");
  const planeNet = (l) => B[`PLANE${l - 38}NETNAME`] || "";

  // lines and arcs. An arc runs to the left from its first angle to its second one
  const place = (c, r, a) => ({ x: c.x + r * Math.cos((a * Math.PI) / 180), y: c.y - r * Math.sin((a * Math.PI) / 180) });
  const arc = (kind, c, r, a, b, rest) => {   // at most half a circle in one piece
    while (b <= a) b += 360;
    const n = b - a > 180 ? 2 : 1, d = (b - a) / n;
    for (let i = 0; i < n; i++) out.push(`(${kind} ${xy("start", place(c, r, a + i * d))} ${xy("mid", place(c, r, a + (i + 0.5) * d))} ${xy("end", place(c, r, a + (i + 1) * d))} ${rest})`);
  };
  const corners = (o) => {   // KIND0, VX0, VY0 ...: a line or an arc from each corner to the next
    const p = [];
    for (let i = 0; `VX${i}` in o; i++) p.push({ x: mil(o["VX" + i]), y: -mil(o["VY" + i]), arc: +o["KIND" + i] ? [{ x: mil(o["CX" + i]), y: -mil(o["CY" + i]) }, mil(o["R" + i]), parseFloat(o["SA" + i]) || 0, parseFloat(o["EA" + i]) || 0] : null });
    return p;
  };
  const EDGE = '(stroke (width 0.05) (type solid)) (layer "Edge.Cuts")', shape = corners(B), rim = [];
  shape.forEach((c, i) => {
    const d = shape[(i + 1) % shape.length];
    rim.push(c);
    if (c.arc) {
      let [m, r, a, b] = c.arc;
      arc("gr_arc", m, r, a, b, EDGE);
      while (b <= a) b += 360;
      const pts = Array.from({ length: 31 }, (_, k) => place(m, r, a + ((b - a) * (k + 1)) / 32));
      rim.push(...(Math.hypot(pts[0].x - c.x, pts[0].y - c.y) < Math.hypot(pts[30].x - c.x, pts[30].y - c.y) ? pts : pts.reverse()));
    } else if (Math.hypot(c.x - d.x, c.y - d.y) > 1e-4) out.push(`(gr_line ${xy("start", c)} ${xy("end", d)} ${EDGE})`);
  });

  // an area with holes as one line around it: every hole is reached by a cut from the left
  const around = (outer, holes) => {
    let pts = [...outer];
    const left = (h) => h.reduce((m, p, i) => (p.x < h[m].x ? i : m), 0);
    for (const h of holes.filter((h) => h.length > 2).map((h) => ({ h, i: left(h) })).sort((a, b) => a.h[a.i].x - b.h[b.i].x)) {
      const p = h.h[h.i];
      let best = -1, x = -Infinity;
      for (let k = 0; k < pts.length; k++) {
        const a = pts[k], b = pts[(k + 1) % pts.length];
        if ((a.y > p.y) === (b.y > p.y)) continue;
        const c = a.x + ((b.x - a.x) * (p.y - a.y)) / (b.y - a.y);
        if (c <= p.x && c > x) { x = c; best = k; }
      }
      if (best < 0) continue;   // not inside: no hole
      pts = [...pts.slice(0, best + 1), { x, y: p.y }, ...h.h.slice(h.i), ...h.h.slice(0, h.i), p, { x, y: p.y }, ...pts.slice(best + 1)];
    }
    return pts;
  };
  const list = (pts) => `(pts ${pts.map((p) => xy("xy", p)).join(" ")})`;
  const zone = (name, l, edge, fills) => out.push(`(zone${N(name)} (layer "${cu.get(l)}") (hatch edge 0.5) (connect_pads (clearance 0.2)) (min_thickness 0.2) (filled_areas_thickness no) (fill yes (thermal_gap 0.2) (thermal_bridge_width 0.2)) (polygon ${list(edge)})${fills.map((f) => ` (filled_polygon (layer "${cu.get(l)}") ${list(f)})`).join("")})`);

  // parts and their pads. A pad without a part belongs to the part "Free", as Altium calls it
  const parts = lines("Components6").map((r) => ({ ref: r.SOURCEDESIGNATOR || "?", kind: r.PATTERN || "", x: mil(r.X), y: -mil(r.Y), turn: parseFloat(r.ROTATION) || 0, back: r.LAYER === "BOTTOM", pads: [] }));
  for (const [s, t] of things("Texts6", 2)) if (s[41]) { const c = parts[index(view(s), 7)], name = word(t); if (c && name && name[0] !== ".") c.ref = name; }
  const free = { ref: "Free", kind: "", x: 0, y: 0, turn: 0, pads: [] }, used = new Map();
  for (const [title, , , , g, x] of things("Pads6", 6)) {
    const v = view(g), layers = on(g[0]).filter((l) => l < 33), more = x.length > 595 ? view(x) : null, hole = int(v, 45), plated = g[60] !== 0, mode = g[62], turn = v.getFloat64(52, true) || 0, name = net(index(v, 3)), c = point(v, 13);
    const part = parts[index(v, 7)] || free;
    let num = word(title);
    if (part === free) { const n = (used.get(num) || 0) + 1; used.set(num, n); if (n > 1) num += ` (${n})`; }
    const look = (l) => {   // how the pad's copper looks on a layer
      const k = !mode || l === 1 ? 0 : l === 32 ? 2 : 1, i = !mode || l === 1 ? 0 : l === 32 ? 31 : l - 1, inner = mode === 2 && k === 1 && more && l < 31;
      const w = inner ? int(more, 4 * (l - 2)) : int(v, 21 + 8 * k), h = inner ? int(more, 116 + 4 * (l - 2)) : int(v, 25 + 8 * k), kind = inner ? x[230 + l] : g[49 + k], r = more && x[531] && x[532 + i] === 9 ? x[564 + i] / 200 : -1;
      const dx = more ? int(more, 275 + 4 * i) : 0, dy = more ? -int(more, 403 + 4 * i) : 0;
      return { w, h, shift: dx || dy ? ` (offset ${F(dx)} ${F(dy)})` : "",
        shape: r >= 0 ? ["roundrect", ` (roundrect_rratio ${F(Math.min(0.5, r))})`] : kind === 1 ? [Math.abs(w - h) < 1e-6 ? "circle" : "oval", ""] : kind === 3 ? ["roundrect", " (roundrect_rratio 0) (chamfer_ratio 0.25) (chamfer top_left top_right bottom_left bottom_right)"] : ["rect", ""] };
    };
    const slot = more && x[262] === 2 && int(more, 263) > hole ? int(more, 263) : 0, upright = slot && Math.round((more.getFloat64(267, true) || 0) / 90) % 2;
    const dw = slot && !upright ? slot : hole, dh = upright ? slot : hole;
    const looks = layers.map((l) => ({ l, ...look(l) })), ring = looks.filter((s) => s.w > 0 && s.h > 0 && (plated || !hole || s.w > dw + 1e-3 || s.h > dh + 1e-3));
    const pos = rotate(c.x - part.x, c.y - part.y, -part.turn), at = `(at ${F(pos.x)} ${F(pos.y)} ${F(turn)})`;
    const drill = (shift) => (hole > 0 ? ` (drill${slot ? ` oval ${F(dw)} ${F(dh)}` : ` ${F(hole)}`}${shift})` : shift ? ` (drill${shift})` : "");
    const pad = (kind, all) => {   // all: its layers, with the same net and joined by the hole
      const s = all[0], cover = (bit, s) => g[1] & bit || (g[102] === 2 && -2 * int(v, 90) >= Math.min(s.w, s.h));
      const names = all.map((s) => cu.get(s.l)).concat(planes.filter((l) => hole > 0 && plated && g[0] === 74 && planeNet(l) === name).map((l) => cu.get(l)));
      for (const [l, bit, m] of [[1, 32, "F.Mask"], [32, 64, "B.Mask"]]) { const s = all.find((s) => s.l === l); if (s && !cover(bit, s)) names.push(m); }
      const other = all.filter((o) => o.w !== s.w || o.h !== s.h || o.shape.join() !== s.shape.join() || o.shift !== s.shift).map((o) => ` (layer "${cu.get(o.l)}" (shape ${o.shape[0]}) (size ${F(o.w)} ${F(o.h)})${o.shape[1]}${o.shift})`);
      part.pads.push(` (pad ${Q(num)} ${kind} ${s.shape[0]} ${at} (size ${F(s.w)} ${F(s.h)})${drill(s.shift)} (layers ${names.map(Q).join(" ")})${s.shape[1]}${N(name)}${other.length ? ` (padstack (mode custom)${other.join("")})` : ""})`);
    };
    if (ring.length && (plated || !hole)) pad(hole > 0 ? "thru_hole" : "smd", ring);
    else if (ring.length) for (const s of ring) pad("thru_hole", [s]);   // a hole without copper on its wall does not join the layers
    else if (hole > 0) part.pads.push(` (pad ${Q(num)} ${plated ? "thru_hole" : "np_thru_hole"} ${slot ? "oval" : "circle"} ${at} (size ${F(dw)} ${F(dh)})${drill("")} (layers "*.Cu" "*.Mask")${plated ? N(name) : ""})`);
  }
  for (const p of free.pads.length ? [...parts, free] : parts) out.push(`(footprint ${Q(p.kind)} (layer "${p.back ? "B.Cu" : "F.Cu"}") (at ${F(p.x)} ${F(p.y)} ${F(p.turn)}) (property "Reference" ${Q(p.ref)} (at 0 0) (layer "F.SilkS"))${p.pads.join("")})`);

  // vias, tracks, arcs, filled boxes. What only keeps copper away is no copper
  const polygons = lines("Polygons6").map((r) => ({ net: r.NET === undefined ? "" : net(+r.NET), layer: number(r.LAYER), edge: corners(r), off: r.SHELVED === "TRUE", fills: [], drawn: false })), vias = [];
  for (const [s] of things("Vias6")) {
    const v = view(s), a = stack.indexOf(s[29]), b = stack.indexOf(s[30]), c = point(v, 13), size = int(v, 21), name = net(index(v, 3)), own = s.length > 202 && s[74] !== 0;
    if (a < 0 || b < 0) continue;
    const wide = (l) => (own && l < 33 ? int(v, 75 + 4 * (l - 1)) : size), all = stack.slice(Math.min(a, b), Math.max(a, b) + 1), first = wide(all[0]), other = all.slice(1).filter((l) => F(wide(l)) !== F(first)).map((l) => ` (layer "${cu.get(l)}" (size ${F(wide(l))}))`);
    vias.push({ c, name, all, r: Math.max(...all.map(wide)) / 2 });
    out.push(`(via ${xy("at", c)} (size ${F(first)}) (drill ${F(int(v, 25))}) (layers "${cu.get(all[0])}" "${cu.get(all[all.length - 1])}")${other.length ? ` (padstack (mode custom)${other.join("")})` : ""}${N(name)})`);
  }
  const copper = (s, v, p = polygons[index(v, 5)]) => { if (s[2] === 2) return []; if (p) p.drawn = true; const name = net(index(v, 3)) || (p ? p.net : ""); return on(s[0]).filter((l) => l < 33).map((l) => [`(layer "${cu.get(l)}")`, N(name)]); };
  for (const [s] of things("Tracks6")) { const v = view(s); for (const [l, n] of copper(s, v)) out.push(`(segment ${xy("start", point(v, 13))} ${xy("end", point(v, 21))} (width ${F(int(v, 29))}) ${l}${n})`); }
  for (const [s] of things("Arcs6")) { const v = view(s); for (const [l, n] of copper(s, v)) arc("arc", point(v, 13), int(v, 21), v.getFloat64(25, true), v.getFloat64(33, true), `(width ${F(int(v, 41))}) ${l}${n}`); }
  for (const [s] of things("Fills6")) {
    const v = view(s), a = point(v, 13), b = point(v, 21), c = { x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 }, turn = v.getFloat64(29, true) || 0;
    const pts = [[a.x, a.y], [b.x, a.y], [b.x, b.y], [a.x, b.y]].map(([x, y]) => { const q = rotate(x - c.x, y - c.y, turn); return { x: c.x + q.x, y: c.y + q.y }; });
    for (const [l, n] of copper(s, v, null)) out.push(`(gr_poly ${list(pts)} (stroke (width 0) (type solid)) (fill yes) ${l}${n})`);
  }

  // areas: poured polygons, single areas, cut-outs of the board
  for (const [s] of things("Regions6")) {
    const v = view(s), size = v.getUint32(18, true), o = line(s.subarray(22, 22 + size)), rings = [], p = polygons[index(v, 5)];
    for (let k = index(v, 14), at = 22 + size; k >= 0; k--) { const n = v.getUint32(at, true); at += 4; rings.push(Array.from({ length: n }, (_, i) => ({ x: v.getFloat64(at + 16 * i, true) * 2.54e-6, y: -v.getFloat64(at + 16 * i + 8, true) * 2.54e-6 }))); at += 16 * n; }
    if (+o.KIND || s[2] === 2 && o.ISBOARDCUTOUT !== "TRUE" || rings[0].length < 3) continue;
    if (o.ISBOARDCUTOUT === "TRUE") { out.push(`(gr_poly ${list(rings[0])} (stroke (width 0.05) (type solid)) (fill no) (layer "Edge.Cuts"))`); continue; }
    const area = around(rings[0], rings.slice(1));
    for (const l of on(s[0]).filter((l) => l < 33)) if (p && p.layer === l) p.fills.push(area); else zone(net(index(v, 3)) || (p ? p.net : ""), l, rings[0], [area]);
  }
  for (const p of polygons) if (!p.off && cu.has(p.layer) && p.layer < 33 && p.edge.length > 2 && (p.fills.length || !p.drawn)) zone(p.net, p.layer, p.edge, p.fills);
  // a plane is copper everywhere but around the holes of other nets
  const mixed = [];
  for (const l of planes) {
    const name = planeNet(l);
    if (nets.includes(name)) zone(name, l, rim, [around(rim, vias.filter((h) => h.name !== name && h.all.includes(l)).map((h) => Array.from({ length: 24 }, (_, i) => place(h.c, (h.r + 0.01) / Math.cos(Math.PI / 24), i * 15))))]);
    else if (name && name !== "(No Net)") mixed.push(B[`LAYER${l}NAME`] || cu.get(l));
  }
  const names = stack.map((l, i) => ` (${l === 1 ? 0 : l === 32 ? 2 : 2 * i + 2} "${cu.get(l)}" ${l > 32 ? "power" : "signal"})`).join("");
  return `(kicad_pcb (version 20260206) (generator "altium") (general (thickness 1.6)) (layers${names} (1 "F.Mask" user) (3 "B.Mask" user) (5 "F.SilkS" user) (25 "Edge.Cuts" user))\n${mixed.map((n) => `(property "split plane" ${Q(n)})\n`).join("")}${out.join("\n")}\n)\n`;
}

// ---- The coordinate file: Altium's pick and place file (.csv, .txt), an IPC-D-356 test netlist (.ipc, .d356) or a KiCad position file (.pos, .csv) ----
// Altium's pick and place file (File > Assembly Outputs): a few lines about the design, the names of the columns, then one line for each part.
// A .csv has every text in quotes, a .txt has columns of a fixed width. The place is the middle between the outermost pads (Center, in old
// files Mid), or else the zero point of the footprint (Ref) or pad 1 (Pad). In mil or mm, with a point or a comma
function altiumPlaces(lines, h) {
  const top = lines[h], sep = [",", ";", "\t"].find((d) => top.includes(d)), plain = (t) => t.toLowerCase().replace(/[^a-z]/g, "").replace(/(mm|mils?)$/, "");
  const cells = (l) => {
    if (l[0] === '"' && l.endsWith('"')) { const f = l.slice(1, -1).split('"' + sep + '"'); if (l === top || f.length === heads.length) return f; }
    const f = [""]; let q = false;
    for (const c of l) if (c === '"') q = !q; else if (c === sep && !q) f.push(""); else f[f.length - 1] += c;
    return f;
  };
  const names = sep ? cells(top) : [...top.matchAll(/\S+(?: [XY](?![^\s(]))?(?: ?\((?:mm|mils?)\))?/gi)], heads = names.map((n) => plain(sep ? n : n[0]));
  const col = (...l) => heads.findIndex((t) => l.includes(t)), point = ["center", "mid", "ref", "pad"].find((n) => col(n + "x") >= 0 && col(n + "y") >= 0);
  if (!point) throw new Error("This file has no Center-X and Center-Y columns. In Altium choose File > Assembly Outputs > Generates pick and place files, and leave these two switched on");
  const at = [col("designator"), col(point + "x"), col(point + "y"), col("rotation"), col("layer", "tb")];
  const inMil = /mil/i.test(sep ? names[at[1]] : names[at[1]][0]) || !/mm/i.test(sep ? names[at[1]] : names[at[1]][0]) && /units used.*mil/i.test(lines.slice(0, h).join(" "));
  const field = (l) => {   // the five fields of a line. Without separators: the word that stands under the name of the column
    if (sep) { const f = cells(l); return at.map((i) => (f[i] || "").trim()); }
    const words = [...l.matchAll(/\S+/g)];
    return at.map((i) => { if (i < 0) return ""; const a = names[i].index, b = a + names[i][0].length, under = (w) => Math.min(b, w.index + w[0].length) - Math.max(a, w.index); const w = words.reduce((m, w) => (under(w) > 0 && (!m || under(w) > under(m)) ? w : m), null); return w ? w[0] : ""; });
  };
  const parts = [], value = (t) => parseFloat(t.includes(".") ? t : t.replace(",", ".")), mm = (t) => value(t) * (/mil/i.test(t) || inMil && !/mm/i.test(t) ? 0.0254 : 1);
  for (const l of lines.slice(h + 1)) {
    const [ref, x, y, rot, side] = field(l.trimEnd());
    if (ref && isFinite(mm(x)) && isFinite(mm(y))) parts.push({ ref, x: mm(x), y: mm(y), rot: at[3] < 0 ? NaN : value(rot), side: /^b/i.test(side) ? "bottom" : "top" });
  }
  if (!parts.length) throw new Error("No parts found in this pick and place file");
  return { kind: "parts", label: "Altium pick and place file", point: { center: "mid", mid: "mid", ref: "", pad: "first" }[point], parts };
}
function readCoordinates(text, fileName) {
  if (/^(PK\x03\x04|\(kicad_|\xd0\xcf|\ufffd\ufffd\x11)/.test(text)) throw new Error(text[0] === "P" ? "This is an Excel or zip file. Take the .csv or .txt file as Altium or KiCad wrote it" : "This is a board, not a coordinate file. Choose it as the layout file");
  const lines = text.replace(/^\ufeff/, "").split(/\r?\n/), names = lines.findIndex((l) => /^\W*designator\b|[,;\t"]designator\b/i.test(l));
  if (names >= 0) return altiumPlaces(lines, names);
  if (lines.some((l) => /^(317|327|367)/.test(l))) {
    let scale = 0.00254;   // CUST 0 and 2: 0.0001 inch
    const u = lines.find((l) => /^P\s+UNITS/.test(l));
    if (u && (/CUST\s+1/.test(u) || /\bSI\b/.test(u))) scale = 0.001;
    const pads = [];
    for (const l of lines) {
      if (!/^(317|327)/.test(l)) continue;
      const ref = l.slice(20, 26).trim(), pin = l.slice(27, 31).trim(), net = l.slice(3, 17).trim();
      const m = /A(\d\d)X *([+-]?\d+)Y *([+-]?\d+)/.exec(l.slice(30));   // Altium writes a blank for a plus
      if (!m || !ref || ref === "VIA" || !pin) continue;
      pads.push({ ref, pin, net, x: +m[2] * scale, y: +m[3] * scale, side: m[1] === "02" ? "bottom" : m[1] === "01" ? "top" : "both" });
    }
    if (!pads.length) throw new Error("No pads found in the IPC-D-356 file");
    return { kind: "pads", label: "IPC-D-356 test netlist", pads };
  }
  const parts = [];
  for (const l of lines) {
    if (!l.trim() || l[0] === "#" || /^Ref,/i.test(l)) continue;
    const f = l.includes(",") ? l.match(/("[^"]*"|[^,]+)/g).map((s) => s.replace(/^"|"$/g, "").trim()) : l.trim().split(/\s+/);
    if (f.length < 7) continue;
    const n = f.length, side = f[n - 1].toLowerCase(), x = +f[n - 4], y = +f[n - 3], rot = +f[n - 2];
    if (!isFinite(x) || !isFinite(y)) continue;
    parts.push({ ref: f[0], x, y, rot, side });
  }
  if (!parts.length) throw new Error((fileName || "This file") + " is no coordinate file: it has to be a pick and place file from Altium (.csv, .txt), an IPC-D-356 test netlist or a position file from KiCad");
  return { kind: "parts", label: "KiCad position file", parts };
}
// Both files use y upwards and their own origin: find the shift from the layout, then compare every pad or part.
function crossCheck(cop, co) {
  const median = (a) => { const s = [...a].sort((p, q) => p - q); return s.length ? s[s.length >> 1] : 0; };
  const pairs = [], missingInFile = [], missingInLayout = [];
  // layout items and file items by name; y upwards like the file
  const L = new Map(), Fi = new Map();
  const put = (m, k, v) => { if (!m.has(k)) m.set(k, []); m.get(k).push(v); };
  if (co.kind === "pads") {
    for (const p of cop.pads) if (p.num !== "") put(L, p.ref.slice(0, 6) + "." + String(p.num).slice(0, 4), { x: p.c.x, y: -p.c.y, rot: 0, name: p.ref + "." + p.num, group: p.group });
    for (const q of co.pads) put(Fi, q.ref + "." + q.pin, { x: q.x, y: q.y, rot: 0, net: q.net });
  } else {
    const spot = (p) => (co.point ? p[co.point] : p), none = new Set(cop.parts.filter((p) => !spot(p)).map((p) => p.ref));   // no such pad: cannot be compared
    for (const p of cop.parts) if (spot(p) && p.ref && p.ref !== "?" && p.ref !== "Free") put(L, p.ref, { x: spot(p).x, y: -spot(p).y, rot: p.rot, side: p.side });   // Free: pads without a part
    for (const q of co.parts) if (q.ref && !none.has(q.ref)) put(Fi, q.ref, { x: q.x, y: q.y, rot: q.rot, side: q.side });
  }
  const one = [...Fi].filter(([k, v]) => v.length === 1 && L.has(k) && L.get(k).length === 1);
  const sx = median(one.map(([k, v]) => v[0].x - L.get(k)[0].x)), sy = median(one.map(([k, v]) => v[0].y - L.get(k)[0].y));
  for (const [k, list] of Fi) {
    const cand = L.get(k);
    if (!cand) { missingInLayout.push(k); continue; }
    const free = [...cand];
    for (const q of list) {
      if (!free.length) { missingInLayout.push(k); break; }
      let best = 0;
      free.forEach((p, n) => { if (Math.hypot(q.x - p.x - sx, q.y - p.y - sy) < Math.hypot(q.x - free[best].x - sx, q.y - free[best].y - sy)) best = n; });
      const p = free.splice(best, 1)[0], dr = Math.abs(((((q.rot - p.rot) % 360) + 540) % 360) - 180);
      pairs.push({ name: p.name || k, group: p.group, net: q.net, fx: q.x, fy: q.y, lx: p.x, ly: p.y, turned: co.kind === "parts" && dr > 0.5 && Math.abs(dr - 180) > 0.5 ? dr : 0, other: /^(top|bottom)$/.test(q.side) && !!p.side && q.side !== p.side });
    }
  }
  for (const k of L.keys()) if (!Fi.has(k)) missingInFile.push(k);
  if (!pairs.length) return { ok: false, label: co.label, matched: 0, text: "No part names in common with the layout: this coordinate file belongs to another board." };
  const dx = sx, dy = sy;
  let worst = 0;
  const moved = [];
  for (const p of pairs) {
    const e = Math.hypot(p.fx - p.lx - dx, p.fy - p.ly - dy);
    worst = Math.max(worst, e);
    if (e > 0.05 || p.turned || p.other) moved.push(p.name + (e > 0.05 ? ` is ${e.toFixed(2)} mm away` : p.other ? " is on the other side" : ` is turned ${p.turned.toFixed(0)}°`));
  }
  // the test netlist's nets against the copper
  // the test netlist says which pads share a net: does the copper agree?
  const netWarn = [];
  if (co.kind === "pads") {
    const byNet = new Map();
    for (const p of pairs) if (p.net && p.net !== "N/C" && p.group) { if (!byNet.has(p.net)) byNet.set(p.net, new Set()); byNet.get(p.net).add(p.group); }
    for (const [n, g] of byNet) if (g.size > 1) netWarn.push(n);
  }
  const ok = moved.length === 0 && missingInLayout.length === 0;
  return { ok, label: co.label, matched: pairs.length, worst, moved, missingInFile, missingInLayout, netWarn,
    text: ok ? `${pairs.length} ${co.kind === "pads" ? "pads" : "parts"} agree with the layout (worst ${worst.toFixed(3)} mm).` : `The coordinate file and the layout do not agree: ${moved.length} moved, ${missingInLayout.length} not in the layout. They are probably from different versions of the board.` };
}

// Where a needle has to come down on a pad, and how far off it may land there (mm). On a bare board the holes are open: a needle's
// head (a cone, 1 to 1.3 mm wide) sits well on the rim of a small hole, but drops into a large one. There it goes beside the hole.
const HEAD = 0.5, NEAR_EDGE = 0.6;
function needleSpot(p, middle) {
  const s = p.s, h = p.hole, deep = h ? h.r - HEAD : 0;
  const copper = (q) => {   // how far q is inside the pad's copper
    if (s.kind === "cap") return s.r - ptSeg(q, s.a, s.b);
    let m = Infinity;
    for (let i = 0; i < s.pts.length; i++) m = Math.min(m, ptSeg(q, s.pts[i], s.pts[(i + 1) % s.pts.length]));
    return (inside(q, s.pts) ? m : -m) + (s.grow || 0);
  };
  if (deep <= 0) return { x: p.mid.x, y: p.mid.y, room: copper(p.mid) };
  const b = box(s), spots = [], n = 48;
  let best = 0, ring = 0;
  for (let i = 0; i <= n; i++)
    for (let j = 0; j <= n; j++) {
      const q = { x: b[0] + ((b[2] - b[0]) * i) / n, y: b[1] + ((b[3] - b[1]) * j) / n }, c = copper(q);
      if (c <= 0) continue;
      const d = ptSeg(q, h.a, h.b), room = Math.min(c, d - deep);
      ring = Math.max(ring, Math.min(c, d - h.r));
      if (room > 0) { spots.push([room, q]); best = Math.max(best, room); }
    }
  if (ring < 0.04) return null;   // no copper around the hole
  const good = spots.filter((q) => q[0] > best - 0.03).sort((q, r) => Math.hypot(q[1].x - middle.x, q[1].y - middle.y) - Math.hypot(r[1].x - middle.x, r[1].y - middle.y))[0];
  return { x: good[1].x, y: good[1].y, room: good[0] };
}
// Is a point on the board? Rays to all four sides have to agree, so one gap in a drawn outline does no harm.
function offBoard(p, segs) {
  let n = 0;
  for (const [u, v, up] of [["x", "y", 1], ["x", "y", -1], ["y", "x", 1], ["y", "x", -1]]) {
    let c = false;
    for (const { a, b } of segs) if ((a[v] > p[v]) !== (b[v] > p[v])) { const at = ((b[u] - a[u]) * (p[v] - a[v])) / (b[v] - a[v]) + a[u]; if (up > 0 ? at > p[u] : at < p[u]) c = !c; }
    if (!c) n++;
  }
  return n === 4;
}
// Sizes the clamp holds. One side may be narrower than 40 mm if the other one is long: else the pads of a corner would meet. The firmware has the same rule.
function clampHolds(w, h) { return Math.max(w, h) <= 160 && Math.min(w, h) >= 20 && (Math.min(w, h) >= 40 || w + h > 99.95); }
// The four clamp pads press on the middle of each side, their lips hold the board down beside it, and the tester feels for the edges there.
// b: a board from readBoard, turn = 1: a quarter turn to the left. -> why the clamp cannot hold it, in words.
// The list's .eye is true if it can, but the sides are not straight (a round board): such a board can lie turned and is lined up by eye.
function holdProblems(b, turn) {
  const W = turn ? b.h : b.w, H = turn ? b.w : b.h, loose = [], out = [];
  out.eye = false;
  const at = ([x, y]) => (turn ? { x: b.h / 2 - y, y: x - b.w / 2 } : { x: x - b.w / 2, y: y - b.h / 2 });
  const segs = b.outline.map(([p, q]) => [at(p), at(q)]), along = Math.min(15, Math.min(W, H) / 2 - 3.5);   // where the edges are felt, as in the firmware
  const depth = (v, dir, half, t) => {   // how far the board is cut back at t, seen from one side
    const u = v === "x" ? "y" : "x";
    let d = Infinity;
    for (const [p, q] of segs) if ((p[v] > t) !== (q[v] > t)) d = Math.min(d, half - dir * (((q[u] - p[u]) * (t - p[v])) / (q[v] - p[v]) + p[u]));
    return d;
  };
  for (const [name, v, dir, half, sign] of [["front", "x", -1, H / 2, -1], ["back", "x", 1, H / 2, 1], ["left", "y", -1, W / 2, -1], ["right", "y", 1, W / 2, 1]]) {
    let held = 0, lip = 0, all = 0;
    for (let t = 5; t <= 29 && t < (v === "x" ? W : H) / 2; t += 2) { const d = depth(v, dir, half, sign * t + 0.013); all++; if (d < 0.5) held++; if (d < 1) lip++; }
    const pressed = [1, -1].every((s) => [0, 3, 6, 9, 12].some((t) => depth(v, dir, half, s * t + 0.013) < 0.5));
    if (lip < 2 || !pressed) loose.push(name);
    else if (held < all * 0.4 || (half + 3 <= 75 && [-1, 0, 1].some((k) => depth(v, dir, half, -sign * along + k + 0.013) > 0.4))) out.eye = true;
  }
  const words = (l) => l.join(", ").replace(/, ([^,]*)$/, " and $1");
  if (loose.length) out.push(`the clamp cannot hold it at the ${words(loose)}, where the outline is cut back near the middle of the side`);
  return out;
}
// Two pads for lining a board up by eye: one for each arm, as far apart as possible, away from the middle line and the ends of the arms' reach.
function eyePads(pads, w, h, turn) {
  const side = [[], []];
  let best = null, far = 25;
  pads.forEach((p, i) => {
    const x = turn ? h / 2 - p.y : p.x - w / 2, y = turn ? p.x - w / 2 : p.y - h / 2, s = (x + y) / Math.SQRT2;
    if (Math.abs(x) <= 71 && Math.abs(y) <= 71 && Math.abs(s) >= 8) side[s < 0 ? 0 : 1].push([i, x, y]);
  });
  for (const a of side[0]) for (const b of side[1]) { const d = Math.hypot(a[1] - b[1], a[2] - b[2]); if (d > far) { far = d; best = [a[0], b[0]]; } }
  return best;
}

// -> { w, h, pads: [{ name, net, design, x, y, room }], other, left, routing, cop } : mm from the front left corner of the board as it lies in the clamp.
// net: the pads the routed copper really joins (tracks, vias, filled zones), design: the net name in the layout.
// bottom = true: the board lies with its bottom side up (turned over like a page, left and right change places).
function readBoard(text, bottom) {
  const root = parseSexpr(text);
  if (head(root) !== "kicad_pcb") throw new Error("This is a KiCad file, but not the board. Choose the file that ends with .kicad_pcb");
  const altium = (child(root, "generator") || [])[1] === "altium";
  const segments = edgeSegmentsFrom(root);
  for (const fp of children(root, "footprint").concat(children(root, "module"))) {
    const at = child(fp, "at") || ["at", 0, 0], turn = num(at[3] || 0) || 0;
    segments.push(...edgeSegmentsFrom(fp, (p) => { const r = rotate(p.x, p.y, turn); return { x: num(at[1]) + r.x, y: num(at[2]) + r.y }; }));
  }
  const o = outlineFromSegments(segments);
  if (!o) throw new Error("No board outline (Edge.Cuts) in this file");
  const w = Math.round(o.width * 10) / 10, h = Math.round(o.height * 10) / 10;   // the outline's box: the four pads touch its outermost points
  if (!clampHolds(w, h)) throw new Error(`This board is ${w} x ${h} mm. The clamp holds 40 to 160 mm each way, and long boards from 20 mm wide if width and depth add up to 100 mm or more`);
  const cop = copperGroups(root), want = bottom ? "B.Cu" : "F.Cu", found = new Map(), middle = { x: (o.minX + o.maxX) / 2, y: (o.minY + o.maxY) / 2 };
  const noRing = [];
  let other = 0, count = 0;
  for (const q of cop.pads) {
    const p = bottom ? { ...q, ...q.back } : q;
    if (!p.layers.includes(want)) { if (p.layers.includes(bottom ? "F.Cu" : "B.Cu")) other++; if (p.bare && p.bare.includes(want)) noRing.push(p.ref + "." + p.num); continue; }
    count++;
    const name = p.ref + "." + p.num, key = p.num !== "" ? name + "|" + p.group : "#" + count, before = found.get(key);   // a pad drawn in several pieces counts once
    const spot = p.open.includes(want[0]) ? needleSpot(p, middle) : null;
    const why = !p.open.includes(want[0]) ? "covered" : !spot ? "bare" : spot.x < o.minX || spot.x > o.maxX || spot.y < o.minY || spot.y > o.maxY ? "outside" : "";
    if (!before || (before.why && !why) || (!before.why === !why && p.area > before.p.area)) found.set(key, { p, spot, why });
  }
  let list = [...found.values()];
  const once = new Map();   // a line that was drawn twice counts once
  for (const s of o.segments) { const e = [s.a, s.b].map((q) => q.x.toFixed(2) + "," + q.y.toFixed(2)).sort().join(" "); if (!once.has(e)) once.set(e, s); }
  const off = list.filter((f) => !f.why && offBoard(f.spot, [...once.values()]));   // in a cut-out, or beside a board that is not a rectangle
  if (off.length < list.length * 0.6) for (const f of off) f.why = "outside";       // more than that: the outline cannot be trusted
  for (const f of list) if (!f.why && o.segments.some((s) => ptSeg(f.spot, s.a, s.b) < NEAR_EDGE)) f.why = "edge";
  const here = new Set(list.map((f) => f.p.ref + "." + f.p.num));   // a pad can have extra holes of the same name (under a chip): it is listed only if nothing of it is there
  const left = { covered: [], bare: [...new Set(noRing)].filter((n) => !here.has(n)), outside: [], edge: [] };   // pads a needle cannot touch
  for (const f of list) if (f.why) left[f.why].push(f.p.ref + "." + f.p.num);
  list = list.filter((f) => !f.why);
  const pads = list.map(({ p, spot }) => ({ name: p.ref + "." + p.num, net: p.group, design: p.net || "no net", x: bottom ? o.maxX - spot.x : spot.x - o.minX, y: o.maxY - spot.y, room: Math.round(spot.room * 100) / 100 }));
  if (pads.length < 2) throw new Error(count > 1 ? "Fewer than two pads on this side can be touched" : "Fewer than two pads on this side");
  if (pads.length > 400) throw new Error(`${pads.length} pads: at most 400`);
  const routing = { tracks: cop.tracks, vias: cop.vias, zones: cop.zones, layers: cop.layers, split: cop.split, merged: cop.merged, unfilled: cop.unfilled };
  return { w, h, pads, other, left, routing, cop, altium, planes: children(root, "property").filter((p) => altium && p[1] === "split plane").map((p) => p[2]), outline: o.segments.map((s) => [s.a, s.b].map((q) => [+(bottom ? o.maxX - q.x : q.x - o.minX).toFixed(2), +(o.maxY - q.y).toFixed(2)])) };
}

// What the results mean, in plain words. P: pads {name, net, x, y}; R: results [pad, pad, should connect, connects, 1 good 2 bad 3 skipped, reason]
// Fixed rules, no guessing: an open net is split into the pieces that still hold together, shorted nets are gathered, and the closest place is named.
function diagnose(P, R, finished) {
  const out = [], names = (l) => l.slice(0, 6).map(i => P[i] ? P[i].name : 'pad ' + i).join(', ') + (l.length > 6 ? ' and ' + (l.length - 6) + ' more' : '');
  const joiner = () => { const g = new Map(), root = k => { if (!g.has(k)) g.set(k, k); while (g.get(k) !== k) k = g.get(k); return k; }; return { root, join: (a, b) => g.set(root(a), root(b)), keys: () => [...g.keys()] }; };
  const net = i => P[i] ? P[i].net : '?', far = (a, b) => P[a] && P[b] ? Math.hypot(P[a].x - P[b].x, P[a].y - P[b].y) : 1e9;
  const closest = (A, B) => { let m = [1e9]; for (const a of A) for (const b of B) { const d = far(a, b); if (d < m[0]) m = [d, a, b]; } return m; };
  const groups = j => { const m = new Map(); for (const k of j.keys()) { const r = j.root(k); if (!m.has(r)) m.set(r, []); m.get(r).push(k); } return [...m.values()]; };
  // opens: pads that reach each other are one piece, bad tests are the gaps between pieces. The piece with the most gaps explains them with a single break.
  const o = joiner(), gaps = [];
  for (const [a, b, want, , res] of R) if (want && res !== 3) { o.root(a); o.root(b); if (res === 1) o.join(a, b); else gaps.push([a, b]); }
  const piece = new Map(groups(o).map(g => [o.root(g[0]), g.sort((a, b) => a - b)]));
  let left = gaps.map(([a, b]) => [o.root(a), o.root(b)]).filter(([a, b]) => a !== b);
  while (left.length) {
    const n = new Map(); let c = -1;
    for (const g of left) for (const k of g) n.set(k, (n.get(k) || 0) + 1);
    for (const [k, v] of n) if (c < 0 || v > n.get(c) || (v === n.get(c) && piece.get(k).length < piece.get(c).length)) c = k;
    const others = left.filter(g => g.includes(c)).map(g => piece.get(g[0] === c ? g[1] : g[0])); left = left.filter(g => !g.includes(c));
    const A = piece.get(c), B = others.flat(), [d, a, b] = closest(A, B), many = others.length > 1, apart = d < 1e9 ? `, ${d.toFixed(1)} mm apart` : '';
    out.push({ kind: 'bad', title: `Open in ${net(A[0])}:`, pads: A, text: (A.length > 1
      ? `${names(A)} hold together, but do not reach ${names(B)}. Look for a broken track or via between ${names([a])} and ${names([b])}${apart}.`
      : B.length === 1 ? `${names(A)} and ${names(B)} do not reach each other${apart}. Look at both pads and follow the track between them, with its vias.`
      : `${names(A)} does not reach ${names(B)}. Look at the pad itself and at the track or via that leaves it. The nearest pad it should reach is ${names([b])}${d < 1e9 ? `, ${d.toFixed(1)} mm away` : ''}.`)
      + (many ? ` One break there explains ${others.length} bad tests. The others were not measured against each other, so test again after the repair.` : '') });
  }
  // shorts: nets that are joined
  const s = joiner(), at = new Map();
  for (const [a, b, want, is, res] of R) if (!want && res === 2) { s.join(net(a), net(b)); }
  P.forEach((p, i) => { if (!at.has(p.net)) at.set(p.net, []); at.get(p.net).push(i); });
  for (const g of groups(s)) {
    let m = [1e9];
    for (let i = 0; i < g.length; i++) for (let j = i + 1; j < g.length; j++) { const c = closest(at.get(g[i]) || [], at.get(g[j]) || []); if (c[0] < m[0]) m = c; }
    out.push({ kind: 'bad', title: `Short between ${g.slice(0, 6).join(' and ')}${g.length > 6 ? ' and ' + (g.length - 6) + ' more' : ''}:`, pads: m.slice(1), text: 'copper or dirt joins them where it should not.' +
      (m[0] < 1e9 ? ` They come closest at ${names([m[1]])} and ${names([m[2]])}, ${m[0].toFixed(1)} mm apart: look there first.` : '') + (g.length > 2 ? ' One bridge can join all of them.' : '') });
  }
  const why = new Map(); for (const x of R) if (x[4] === 3) why.set(x[5] || 'no reason given', (why.get(x[5] || 'no reason given') || 0) + 1);
  for (const [t, n] of why) out.push({ kind: 'warn', title: `${n} ${n === 1 ? 'test' : 'tests'} not probed:`, pads: [], text: t + '.' });
  if (!R.some(x => x[4] === 2)) out.unshift(finished ? { kind: R.some(x => x[4] === 1) ? 'good' : 'warn', title: R.some(x => x[4] === 1) ? 'No faults found.' : 'Nothing could be measured.', pads: [], text: why.size ? 'The tests below could not be made: check them with a multimeter.' : 'Every tested connection is as it should be.' }
    : { kind: 'info', title: 'No faults so far.', pads: [], text: 'The test is still running or was stopped early.' });
  else out.push({ kind: 'info', title: 'Before you repair:', pads: [], text: 'check each place with a multimeter. A dirty pad can look like an open. Test the board again after the repair.' });
  return out;
}
)BOARD";
