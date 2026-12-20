// Reads a KiCad .kicad_pcb file in the browser: pads, nets and board outline. Served by the ESP32 as /board.js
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
  function list() {
    i++; // (
    const out = [];
    for (;;) {
      skip();
      if (i >= n) throw new Error("Unexpected end of file while reading the PCB");
      if (text[i] === ")") { i++; return out; }
      out.push(text[i] === "(" ? list() : atom());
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


// -> { side, pads: [{ name, net, x, y }], other } : mm from the front left corner of the board as it lies in the clamp.
// bottom = true: the board lies with its bottom side up (turned over like a page, left and right change places).
function readBoard(text, bottom) {
  const root = parseSexpr(text);
  if (head(root) !== "kicad_pcb") throw new Error("This is not a .kicad_pcb file");
  const names = {}, segments = edgeSegmentsFrom(root), found = new Map();
  for (const n of children(root, "net")) names[n[1]] = n[2] !== undefined ? n[2] : n[1];
  let other = 0, count = 0;
  for (const fp of children(root, "footprint").concat(children(root, "module"))) {
    const at = child(fp, "at") || ["at", 0, 0], turn = num(at[3] || 0) || 0;
    const toBoard = (p) => { const r = rotate(p.x, p.y, turn); return { x: num(at[1]) + r.x, y: num(at[2]) + r.y }; };
    const prop = children(fp, "property").find((p) => p[1] === "Reference"), old = children(fp, "fp_text").find((p) => p[1] === "reference");
    const ref = prop ? prop[2] : old ? old[2] : "?";
    segments.push(...edgeSegmentsFrom(fp, toBoard));
    for (const pad of children(fp, "pad")) {
      const pos = child(pad, "at"), layers = child(pad, "layers") || [], size = child(pad, "size") || [0, 0, 0];
      if (!pos || pad[2] === "np_thru_hole") continue;
      const both = layers.includes("*.Cu") || layers.includes("F&B.Cu"), want = bottom ? "B.Cu" : "F.Cu";
      if (!both && !layers.includes(want)) { if (layers.includes(bottom ? "F.Cu" : "B.Cu")) other++; continue; }
      const n = child(pad, "net"), net = n ? (n.length > 2 ? n[2] : names[n[1]] || n[1]) : "";
      const p = toBoard({ x: num(pos[1]), y: num(pos[2]) }), name = ref + "." + pad[1], area = num(size[1]) * num(size[2]);
      count++;
      const key = net && pad[1] ? name + "|" + net : "#" + count, before = found.get(key);   // a pad drawn in several pieces counts once
      if (!before || area > before.area) found.set(key, { name, net: net || "no net " + count, x: p.x, y: p.y, area });
    }
  }
  const o = outlineFromSegments(segments);
  if (!o) throw new Error("No board outline (Edge.Cuts) in this file");
  if (Math.abs(o.width - o.height) > 1) throw new Error(`This board is ${o.width.toFixed(1)} x ${o.height.toFixed(1)} mm. The clamp only holds square boards`);
  const side = Math.round((o.width + o.height) * 5) / 10;
  if (side < 60 || side > 160) throw new Error(`This board is ${side} mm. The tester holds 60 to 160 mm`);
  const pads = [...found.values()].map((p) => ({ name: p.name, net: p.net, x: bottom ? o.maxX - p.x : p.x - o.minX, y: o.maxY - p.y }));
  if (pads.length < 2) throw new Error("Fewer than two pads on this side");
  if (pads.length > 400) throw new Error(`${pads.length} pads: at most 400`);
  return { side, pads, other };
}
)BOARD";
