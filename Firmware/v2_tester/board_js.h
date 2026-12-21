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
  if (text[i] !== "(") throw new Error("This does not look like a KiCad file");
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

function arcPoints(start, mid, end) {
  // sample an arc through three points (for outline drawing and bounds)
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
  const steps = 16;
  for (let k = 0; k <= steps; k++) {
    const a = a0 + (sweep * k) / steps;
    pts.push({ x: ux + r * Math.cos(a), y: uy + r * Math.sin(a) });
  }
  return pts;
}

function edgeSegmentsFrom(node, transform) {
  // gr_line / gr_rect / gr_arc / gr_circle / gr_poly (and fp_* inside footprints) on Edge.Cuts
  const segs = [];
  const t = transform || ((p) => p);
  for (const g of node) {
    if (!isList(g)) continue;
    const kind = head(g);
    if (!/^(gr|fp)_(line|rect|arc|circle|poly)$/.test(kind)) continue;
    const layer = child(g, "layer");
    if (!layer || layer[1] !== "Edge.Cuts") continue;
    const pt = (name) => { const c = child(g, name); return c ? t({ x: num(c[1]), y: num(c[2]) }) : null; };
    const shape = kind.slice(3);
    if (shape === "line") segs.push({ a: pt("start"), b: pt("end") });
    else if (shape === "rect") {
      const s = pt("start"), e = pt("end");
      const c2 = { x: e.x, y: s.y }, c4 = { x: s.x, y: e.y };
      segs.push({ a: s, b: c2 }, { a: c2, b: e }, { a: e, b: c4 }, { a: c4, b: s });
    } else if (shape === "arc") {
      const s = pt("start"), m = pt("mid"), e = pt("end");
      if (m) {
        const pts = arcPoints(s, m, e);
        for (let k = 0; k < pts.length - 1; k++) segs.push({ a: pts[k], b: pts[k + 1] });
      } else if (s && e) segs.push({ a: s, b: e });
    } else if (shape === "circle") {
      const c = pt("center"), e = pt("end");
      const r = Math.hypot(e.x - c.x, e.y - c.y);
      for (let k = 0; k < 24; k++) {
        const a0 = (k / 24) * 2 * Math.PI, a1 = ((k + 1) / 24) * 2 * Math.PI;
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
    return m - s.r;
  }
  if (inside(s.pts[0], t.pts) || inside(t.pts[0], s.pts)) return -1;
  let m = Infinity;
  for (let i = 0; i < s.pts.length; i++)
    for (let j = 0; j < t.pts.length; j++) m = Math.min(m, segSeg(s.pts[i], s.pts[(i + 1) % s.pts.length], t.pts[j], t.pts[(j + 1) % t.pts.length]));
  return m;
}
function box(s) {
  if (s.kind === "cap") return [Math.min(s.a.x, s.b.x) - s.r, Math.min(s.a.y, s.b.y) - s.r, Math.max(s.a.x, s.b.x) + s.r, Math.max(s.a.y, s.b.y) + s.r];
  let b = [Infinity, Infinity, -Infinity, -Infinity];
  for (const p of s.pts) b = [Math.min(b[0], p.x), Math.min(b[1], p.y), Math.max(b[2], p.x), Math.max(b[3], p.y)];
  return b;
}
function padShape(kind, c, w, h, deg, rr) {   // board position c, size w x h, turned deg
  const rot = (x, y) => { const q = rotate(x, y, deg); return { x: c.x + q.x, y: c.y + q.y }; };
  if (kind === "circle") return { kind: "cap", a: c, b: c, r: w / 2 };
  if (kind === "oval") {
    const l = Math.abs(w - h) / 2;
    return w >= h ? { kind: "cap", a: rot(-l, 0), b: rot(l, 0), r: h / 2 } : { kind: "cap", a: rot(0, -l), b: rot(0, l), r: w / 2 };
  }
  const x = w / 2, y = h / 2, k = kind === "roundrect" ? Math.min(x, y) * 2 * (rr || 0.25) * (2 - Math.SQRT2) : 0;
  const pts = k > 0.001 ? [[-x + k, -y], [x - k, -y], [x, -y + k], [x, y - k], [x - k, y], [-x + k, y], [-x, y - k], [-x, -y + k]] : [[-x, -y], [x, -y], [x, y], [-x, y]];
  return { kind: "poly", pts: pts.map(([u, v]) => rot(u, v)) };
}

function copperGroups(root) {
  // layers of copper in stack order, front first
  const order = (n) => (n === "F.Cu" ? 0 : n === "B.Cu" ? 999 : parseInt(n.slice(2)) || 500);
  const layersNode = child(root, "layers") || [];
  const cu = layersNode.filter((l) => isList(l) && /\.Cu$/.test(l[1])).map((l) => l[1]).sort((a, b) => order(a) - order(b));
  const expand = (names) => {
    const out = new Set();
    for (const n of names) {
      if (n === "*.Cu" || n === "F&B.Cu") cu.forEach((l) => out.add(l));
      else if (cu.includes(n)) out.add(n);
    }
    return [...out];
  };
  const span = (a, b) => cu.filter((l) => order(l) >= Math.min(order(a), order(b)) && order(l) <= Math.max(order(a), order(b)));
  const items = [];   // { layer, s, owner }
  const owners = [];  // what each owner is: { kind, net, name?, pad? }
  const add = (owner, layer, s) => items.push({ layer, s, owner, b: box(s) });
  const strokeW = (g) => { const st = child(g, "stroke"), w = st ? child(st, "width") : child(g, "width"); return w ? num(w[1]) : 0; };
  const filled = (g) => { const f = child(g, "fill"); return !!f && (f[1] === "solid" || f[1] === "yes"); };
  function drawing(g, t, ownerOf) {
    // gr_* / fp_* on a copper layer: copper that is drawn instead of routed (net ties, antennas, logos)
    const kind = head(g);
    if (!/^(gr|fp)_(line|rect|arc|circle|poly)$/.test(kind)) return;
    const layer = child(g, "layer");
    if (!layer || !cu.includes(layer[1])) return;
    const L = layer[1], r = strokeW(g) / 2, pt = (name) => { const c = child(g, name); return c ? t({ x: num(c[1]), y: num(c[2]) }) : null; };
    const o = ownerOf();
    const chain = (pts, close) => { for (let k = 0; k < pts.length - (close ? 0 : 1); k++) add(o, L, { kind: "cap", a: pts[k], b: pts[(k + 1) % pts.length], r }); };
    const shape = kind.slice(3);
    let pts = null, close = true;
    if (shape === "line") { pts = [pt("start"), pt("end")]; close = false; }
    else if (shape === "rect") { const s = pt("start"), e = pt("end"); pts = [s, { x: e.x, y: s.y }, e, { x: s.x, y: e.y }]; }
    else if (shape === "arc") { const s = pt("start"), m = pt("mid"), e = pt("end"); if (s && m && e) { pts = arcPoints(s, m, e); close = false; } }
    else if (shape === "circle") { const c = pt("center"), e = pt("end"), R = Math.hypot(e.x - c.x, e.y - c.y); pts = []; for (let k = 0; k < 32; k++) pts.push({ x: c.x + R * Math.cos((k * Math.PI) / 16), y: c.y + R * Math.sin((k * Math.PI) / 16) }); }
    else { const p = child(g, "pts"); pts = p ? children(p, "xy").map((q) => t({ x: num(q[1]), y: num(q[2]) })) : []; }
    if (!pts || pts.length < 2 || pts.some((p) => !p)) return;
    if (close && filled(g) && pts.length > 2) add(o, L, { kind: "poly", pts });
    chain(pts, close);
  }
  const netOf = (node, names) => { const n = child(node, "net"); return n ? (n.length > 2 ? n[2] : names[n[1]] || n[1]) : ""; };
  const names = {};
  for (const n of children(root, "net")) names[n[1]] = n[2] !== undefined ? n[2] : n[1];
  const pads = [], parts = [];
  for (const fp of children(root, "footprint").concat(children(root, "module"))) {
    const at = child(fp, "at") || ["at", 0, 0], turn = num(at[3] || 0) || 0;
    const toBoard = (p) => { const r = rotate(p.x, p.y, turn); return { x: num(at[1]) + r.x, y: num(at[2]) + r.y }; };
    const prop = children(fp, "property").find((p) => p[1] === "Reference"), old = children(fp, "fp_text").find((p) => p[1] === "reference");
    const ref = prop ? prop[2] : old ? old[2] : "?";
    const side = (child(fp, "layer") || [])[1] === "B.Cu" ? "bottom" : "top";
    parts.push({ ref, x: num(at[1]), y: num(at[2]), rot: turn, side });
    for (const g of fp) if (isList(g)) drawing(g, toBoard, () => { owners.push({ kind: "drawing", net: "" }); return owners.length - 1; });
    for (const pad of children(fp, "pad")) {
      const pos = child(pad, "at");
      if (!pos || pad[2] === "np_thru_hole") continue;
      const size = child(pad, "size") || [0, 0, 0], w = num(size[1]), h = num(size[2] || size[1]);
      const c = toBoard({ x: num(pos[1]), y: num(pos[2]) }), deg = num(pos[3] || 0) || 0;
      const L = expand(child(pad, "layers") || []);
      const drill = child(pad, "drill"), hole = drill ? num(isList(drill[1]) ? 0 : drill[1] === "oval" ? drill[2] : drill[1]) || 0 : 0;
      const ruled = child(pad, "remove_unused_layers"), removed = ruled && ruled[1] !== "no";
      const rr = child(pad, "roundrect_rratio");
      const net = netOf(pad, names);
      owners.push({ kind: "pad", net });
      const o = owners.length - 1;
      const s = padShape(pad[3], c, w, h, deg, rr ? num(rr[1]) : 0.25), area = w * h;
      for (const l of L) add(o, l, removed && l !== "F.Cu" && l !== "B.Cu" && hole ? { kind: "cap", a: c, b: c, r: hole / 2 + 0.05 } : s);
      pads.push({ owner: o, ref, num: pad[1], net, c, area, layers: L, side, fpAt: { x: num(at[1]), y: num(at[2]), rot: turn } });
    }
  }
  for (const g of root) if (isList(g)) drawing(g, (p) => p, () => { owners.push({ kind: "drawing", net: "" }); return owners.length - 1; });
  let tracks = 0, vias = 0, zones = 0, unfilled = [];
  for (const g of root) {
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
      const ruled = child(g, "remove_unused_layers"), removed = ruled && ruled[1] !== "no";
      owners.push({ kind: "via", net: netOf(g, names) });
      const o = owners.length - 1;
      for (const l of L) add(o, l, { kind: "cap", a: c, b: c, r: removed && l !== ends[0] && l !== ends[1] ? num(dr ? dr[1] : 0.3) / 2 + 0.05 : num(sz[1]) / 2 });
      vias++;
    } else if (k === "zone") {
      const fills = children(g, "filled_polygon");
      const zl = child(g, "layer") || child(g, "layers") || [];
      const keep = child(g, "keepout");
      if (keep || !zl.slice(1).some((n) => cu.includes(n))) continue;
      const net = netOf(g, names);
      if (!fills.length) { if (net) unfilled.push(net); continue; }
      for (const f of fills) {
        const l = child(f, "layer"), ptsNode = child(f, "pts");
        if (!l || !ptsNode) continue;
        const pts = [];
        for (const q of ptsNode) {
          if (head(q) === "xy") pts.push({ x: num(q[1]), y: num(q[2]) });
          else if (head(q) === "arc") { const p = (n) => { const c = child(q, n); return { x: num(c[1]), y: num(c[2]) }; }; pts.push(...arcPoints(p("start"), p("mid"), p("end"))); }
        }
        if (pts.length < 3) continue;
        owners.push({ kind: "zone", net });
        add(owners.length - 1, l[1], { kind: "poly", pts });
      }
      zones++;
    }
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
        const e = { owner: it.owner, layer: it.layer, s: { kind: "cap", a: P[i], b: P[(i + 1) % P.length], r: 0 }, edgeOf: n };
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

// ---- The coordinate file: IPC-D-356 test netlist (.ipc, .d356) or a KiCad position file (.pos, .csv) ----
function readCoordinates(text, fileName) {
  const lines = text.split(/\r?\n/);
  if (lines.some((l) => /^(317|327|367)/.test(l))) {
    let scale = 0.00254;   // CUST 0 and 2: 0.0001 inch
    const u = lines.find((l) => /^P\s+UNITS/.test(l));
    if (u && (/CUST\s+1/.test(u) || /\bSI\b/.test(u))) scale = 0.001;
    const pads = [];
    for (const l of lines) {
      if (!/^(317|327)/.test(l)) continue;
      const ref = l.slice(20, 26).trim(), pin = l.slice(27, 31).trim(), net = l.slice(3, 17).trim();
      const m = /A(\d\d)X([+-]?\d+)Y([+-]?\d+)/.exec(l.slice(30));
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
  if (!parts.length) throw new Error((fileName || "This file") + " is not an IPC-D-356 or KiCad position file");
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
    for (const p of cop.parts) if (p.ref && p.ref !== "?") put(L, p.ref, { x: p.x, y: -p.y, rot: p.rot });
    for (const q of co.parts) put(Fi, q.ref, { x: q.x, y: q.y, rot: q.rot });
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
      pairs.push({ name: p.name || k, group: p.group, net: q.net, fx: q.x, fy: q.y, lx: p.x, ly: p.y, turned: co.kind === "parts" && dr > 0.5 && Math.abs(dr - 180) > 0.5 ? dr : 0 });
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
    if (e > 0.05 || p.turned) moved.push(p.name + (e > 0.05 ? ` is ${e.toFixed(2)} mm away` : ` is turned ${p.turned.toFixed(0)}°`));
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

// -> { w, h, pads: [{ name, net, design, x, y }], other, routing, cop } : mm from the front left corner of the board as it lies in the clamp.
// net: the pads the routed copper really joins (tracks, vias, filled zones), design: the net name in KiCad.
// bottom = true: the board lies with its bottom side up (turned over like a page, left and right change places).
function readBoard(text, bottom) {
  const root = parseSexpr(text);
  if (head(root) !== "kicad_pcb") throw new Error("This is not a .kicad_pcb file");
  const segments = edgeSegmentsFrom(root);
  for (const fp of children(root, "footprint").concat(children(root, "module"))) {
    const at = child(fp, "at") || ["at", 0, 0], turn = num(at[3] || 0) || 0;
    segments.push(...edgeSegmentsFrom(fp, (p) => { const r = rotate(p.x, p.y, turn); return { x: num(at[1]) + r.x, y: num(at[2]) + r.y }; }));
  }
  const o = outlineFromSegments(segments);
  if (!o) throw new Error("No board outline (Edge.Cuts) in this file");
  const w = Math.round(o.width * 10) / 10, h = Math.round(o.height * 10) / 10;   // the outline's box: the four pads touch its outermost points
  if (w < 60 || w > 160 || h < 60 || h > 160) throw new Error(`This board is ${w} x ${h} mm. The tester holds 60 to 160 mm each way`);
  const cop = copperGroups(root), want = bottom ? "B.Cu" : "F.Cu", found = new Map();
  let other = 0, count = 0;
  for (const p of cop.pads) {
    if (!p.layers.includes(want)) { if (p.layers.includes(bottom ? "F.Cu" : "B.Cu")) other++; continue; }
    count++;
    const name = p.ref + "." + p.num, key = p.num !== "" ? name + "|" + p.group : "#" + count, before = found.get(key);   // a pad drawn in several pieces counts once
    if (!before || p.area > before.area) found.set(key, p);
  }
  const pads = [...found.values()].map((p) => ({ name: p.ref + "." + p.num, net: p.group, design: p.net || "no net", x: bottom ? o.maxX - p.c.x : p.c.x - o.minX, y: o.maxY - p.c.y }));
  if (pads.length < 2) throw new Error("Fewer than two pads on this side");
  if (pads.length > 400) throw new Error(`${pads.length} pads: at most 400`);
  const routing = { tracks: cop.tracks, vias: cop.vias, zones: cop.zones, layers: cop.layers, split: cop.split, merged: cop.merged, unfilled: cop.unfilled };
  return { w, h, pads, other, routing, cop, outline: o.segments.map((s) => [s.a, s.b].map((q) => [+(bottom ? o.maxX - q.x : q.x - o.minX).toFixed(2), +(o.maxY - q.y).toFixed(2)])) };
}
)BOARD";
