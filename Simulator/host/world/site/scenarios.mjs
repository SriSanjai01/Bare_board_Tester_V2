// The scenarios. Each one is a thing that happens in real life.
import { kicadBoard, nearLineBoard, edgeBoard, spreadBoard } from './lab.mjs';

export async function scenarios(load) {
  const demo = kicadBoard(await load('boards/demo_100x100.json'));
  const pic = kicadBoard(await load('boards/pic_programmer.json'));
  const holes = kicadBoard(await load('boards/holes_100x100.json'));
  const [round, small, notched] = await Promise.all(['round_100', 'round_60', 'notched_120x90'].map(async n => kicadBoard(await load(`boards/${n}.json`))));
  const tiny = spreadBoard(8, 40, 40, 14), narrow = spreadBoard(5, 110, 25, 20);
  const badPad = demo.pads.findIndex(p => p[0] + p[1] > 20 && p[0] + p[1] < 90);
  const shortNets = [demo.pads[0][2], demo.pads[1][2]];
  const bigFault = { open: [5, 40, 77], short: [[pic.pads[0][2], pic.pads[3][2]]] };
  const said = (words, out) => { const m = [out.refused, out.stoppedWith, out.armsOnSaid].filter(Boolean).join(' | '); return words.some(w => m.includes(w)) ? [] : [`the firmware did not say what is wrong (it said: ${m || 'nothing'})`]; };
  const fixHorn = (k, deg) => async (c, say) => { say('the person tightens the horn screw; the horn stays one tooth off'); };
  const later = (ms, f) => async (c, say) => { await c.vsleep(ms); await c.post('fault', f); say('during the test: ' + JSON.stringify(f)); };
  const mostlyOpen = out => (out.falseOpen > 3 || out.needleMissedPad > 6) && !out.stoppedWith ? [`${out.falseOpen} good connections reported as open, and the test did not stop to say something is wrong`] : [];
  return [
    { id: 'normal', name: 'Normal test: KiCad demo board, one broken track and one short', seed: 11, board: demo, open: [badPad], short: [shortNets] },
    { id: 'big', name: 'Large board: 160 × 99 mm, 238 pads, three opens and a short', seed: 12, board: pic, ...bigFault },
    { id: 'holes', name: 'Drilled pads: 0.8 to 3.2 mm holes, slots, pads beside their hole', seed: 31, board: holes, open: [7], short: [[holes.pads[0][2], holes.pads[2][2]]] },
    { id: 'line', name: 'Pads in pairs right beside the middle line (arm heads close together), 2 mm pads', seed: 13, board: nearLineBoard(5), r: 1.0 },
    { id: 'edge', name: 'Pads at the board edge, in front of the clamp pads', seed: 14, board: edgeBoard() },
    { id: 'turned', name: 'Board put in a quarter turn wrong', seed: 15, board: demo, realTurn: 1, expect: mostlyOpen },
    { id: 'slip', name: 'An arm horn slipped one spline tooth while the machine was off: the person presses Relearn', seed: 16, board: demo, faults: { slip: [14.4, 0, 0, 0] }, relearn: fixHorn(0, 14.4) },
    { id: 'sliprun', name: 'An arm horn slips one tooth in the middle of a test', seed: 24, board: demo, during: later(20000, { slip: [0, -14.4, 0, 0] }), allow: { collision: 0 }, expect: out => said(['slipped', 'blocks'], out) },
    { id: 'block', name: 'A screwdriver left on the machine, in the way of the left arm', seed: 25, board: demo, during: later(8000, { block: [-112, -15, 5] }), allow: { blocked: 30 }, expect: out => said(['blocks'], out).concat(out.pushedMs > 200 ? [`the arm pushed against it for ${out.pushedMs} ms`] : []) },
    { id: 'smallboard', name: 'A smaller board put in than the one loaded (70 mm instead of 100 mm)', seed: 26, board: demo, world: { realW: 70, realH: 70 }, allow: { beside: 2 }, expect: out => said(['no board found', 'found nothing', 'missing the pads'], out) },
    { id: 'touchstuck', name: 'A probe sticks in its slider (touch sensor always says touching)', seed: 27, board: demo, faults: { touchStuck: [true, false] }, refuseOk: true, expect: out => said(['says touching'], out) },
    { id: 'touchdead', name: 'A touch sensor cable is unplugged', seed: 28, board: demo, faults: { touchDead: [false, true] }, refuseOk: true, expect: out => said(['says touching'], out) },
    { id: 'touchshort', name: 'A touch sensor wire is shorted to ground', seed: 30, board: demo, faults: { touchShort: [false, true] }, expect: out => said(['found nothing', 'touch sensor does not work'], out) },
    { id: 'sensordead', name: 'An angle sensor cable is unplugged', seed: 29, board: demo, faults: { sensorDead: [false, false, true, false] }, refuseOk: true, expect: out => said(['angle sensor'], out) },
    { id: 'clamptooth', name: 'One clamp gear fitted one tooth off', seed: 17, board: demo, faults: { clampTooth: [1, 0, 0, 0] }, expect: mostlyOpen },
    { id: 'dirty', name: 'Dirty probe tip: one reading in four drops out', seed: 18, board: demo, faults: { dirty: 0.25 } },
    { id: 'noise', name: 'Electrical noise on the sense wire', seed: 19, board: demo, faults: { noise: 0.04 } },
    { id: 'wires', name: 'The two probe wires touch each other', seed: 20, board: demo, faults: { senseStuck: true }, expect: out => !out.stoppedWith && !out.refused ? ['every pair reads as connected and the test does not notice'] : [] },
    { id: 'weak', name: 'Weak power supply: servos at 35 % speed', seed: 21, board: demo, faults: { speed: 0.35 } },
    { id: 'worn', name: 'Worn arm servos: 2 degrees of play (the angle sensors correct it)', seed: 22, board: demo, faults: { extraPlay: 2 } },
    { id: 'bigger', name: 'Board 2 mm wider than its KiCad outline', seed: 23, board: demo, world: { realW: 102 } },
    { id: 'round', name: 'Round board, 100 mm across, lying 3° turned: lined up by eye', seed: 32, board: round, open: [4], short: [[round.pads[0][2], round.pads[2][2]]], world: { rot: 3, dx: 0.4, dy: -0.3 } },
    { id: 'round60', name: 'Round board, 60 mm across, lying 4° turned the other way', seed: 33, board: small, open: [3], world: { rot: -4, dx: -0.3, dy: 0.2 } },
    { id: 'roundfar', name: 'Round board put in 11° turned: the firmware says so, the person turns it back', seed: 34, board: round, open: [9], world: { rot: 11 } },
    { id: 'notched', name: 'Board with cut-outs exactly where the edges would be felt: lined up by eye', seed: 35, board: notched, open: [6], world: { dx: 0.3, dy: 0.4 } },
    { id: 'tiny', name: 'The smallest board, 40 × 40 mm, in the extra small clamp pads', seed: 36, board: tiny, open: [9], short: [[tiny.pads[0][2], tiny.pads[13][2]]] },
    { id: 'narrow', name: 'A long narrow board, 110 × 25 mm', seed: 37, board: narrow, open: [2], short: [[narrow.pads[0][2], narrow.pads[19][2]]] },
  ];
}
