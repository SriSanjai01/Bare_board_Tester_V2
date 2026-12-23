// The distance rule between the two arms, worked out here once more for the checks. Only the numbers come from the firmware.
// TIP_GAP=23 (or LINE_GAP, LINE_BEND, DEEP) in front of a command tries another rule.
import fs from 'fs';
const file = ['../../v2_tester/arm_math.h', '../../../Firmware/v2_tester/arm_math.h'].map(f => new URL(f, import.meta.url)).find(f => fs.existsSync(f));
const src = fs.readFileSync(file, 'utf8');
const num = n => +(process.env[n] || new RegExp('\\b' + n + ' = (-?[\\d.]+)').exec(src)[1]);
export const REACH = num('REACH'), TIP = num('TIP_GAP'), LINE = num('LINE_GAP'), BEND = num('LINE_BEND'), DEEP = num('DEEP');
export const S2 = Math.SQRT2, flip = p => [-p[0], -p[1]], inside = p => Math.abs(p[0]) <= REACH + 0.01 && Math.abs(p[1]) <= REACH + 0.01;
export const at = (along, deep) => [(along - deep) / S2, (-along - deep) / S2];   // a place of the left tip: along the middle line, and how far away from it
export const deepL = l => -(l[0] + l[1]) / S2, alongL = l => (l[0] - l[1]) / S2;
// how far apart the tips have to be
export const need = (out, deep) => deep >= DEEP ? TIP : TIP + (LINE + out * out / BEND - TIP) * (1 - deep / DEEP);
export const spare = (l, q) => Math.hypot(l[0] - q[0], l[1] - q[1]) - need(Math.max(Math.abs(alongL(l)), Math.abs(alongL(q))), deepL(l) - deepL(q));
// the right tip for a left tip at (along, a): b deep in its own half, on the side s (1 or -1), spare mm further away than it has to be
export function partner(along, a, b, s, more = 0) {
  let lo = 0, hi = 90;
  for (let k = 0; k < 30; k++) { const m = (lo + hi) / 2; if (spare(at(along, a), flip(at(-(along + s * m), b))) < more) lo = m; else hi = m; }
  return flip(at(-(along + s * hi), b));
}
