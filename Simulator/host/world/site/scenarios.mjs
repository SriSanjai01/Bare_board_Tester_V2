// The scenarios. Each one is a thing that happens in real life.
import { kicadBoard, nearLineBoard, edgeBoard } from './lab.mjs';

export async function scenarios(load) {
  const demo = kicadBoard(await load('boards/demo_100x100.json'));
  const pic = kicadBoard(await load('boards/pic_programmer.json'));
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
    { id: 'line', name: 'Pads in pairs right beside the middle line (arm heads close together), 2 mm pads', seed: 13, board: nearLineBoard(5), r: 1.0 },
    { id: 'edge', name: 'Pads at the board edge, in front of the clamp pads', seed: 14, board: edgeBoard() },
    { id: 'turned', name: 'Board put in a quarter turn wrong', seed: 15, board: demo, realTurn: 1, expect: mostlyOpen },
    { id: 'slip', name: 'An arm horn slipped one spline tooth while the machine was off: the person presses Relearn', seed: 16, board: demo, faults: { slip: [14.4, 0, 0, 0] }, relearn: fixHorn(0, 14.4) },
    { id: 'sliprun', name: 'An arm horn slips one tooth in the middle of a test', seed: 24, board: demo, during: later(20000, { slip: [0, -14.4, 0, 0] }), allow: { collision: 0 }, expect: out => said(['slipped', 'blocks'], out) },
    { id: 'block', name: 'A screwdriver left on the machine, in the way of the left arm', seed: 25, board: demo, during: later(8000, { block: [-112, -15, 5] }), allow: { blocked: 30 }, expect: out => said(['blocks'], out).concat(out.pushedMs > 200 ? [`the arm pushed against it for ${out.pushedMs} ms`] : []) },
    { id: 'smallboard', name: 'A smaller board put in than the one loaded (70 mm instead of 100 mm)', seed: 26, board: demo, world: { realW: 70, realH: 70 }, allow: { beside: 2 }, expect: out => said(['no board found', 'found nothing', 'missing the pads'], out) },
    { id: 'touchstuck', name: 'A probe sticks in its slider (touch sensor always says touching)', seed: 27, board: demo, faults: { touchStuck: [true, false] }, expect: out => said(['says touching'], out) },
    { id: 'touchdead', name: 'A touch sensor cable is unplugged', seed: 28, board: demo, faults: { touchDead: [false, true] }, expect: out => said(['says touching'], out) },
    { id: 'touchshort', name: 'A touch sensor wire is shorted to ground', seed: 30, board: demo, faults: { touchShort: [false, true] }, expect: out => said(['found nothing', 'touch sensor does not work'], out) },
    { id: 'sensordead', name: 'An angle sensor cable is unplugged', seed: 29, board: demo, faults: { sensorDead: [false, false, true, false] }, refuseOk: true, expect: out => said(['angle sensor'], out) },
    { id: 'clamptooth', name: 'One clamp gear fitted one tooth off', seed: 17, board: demo, faults: { clampTooth: [1, 0, 0, 0] }, expect: mostlyOpen },
    { id: 'dirty', name: 'Dirty probe tip: one reading in four drops out', seed: 18, board: demo, faults: { dirty: 0.25 } },
    { id: 'noise', name: 'Electrical noise on the sense wire', seed: 19, board: demo, faults: { noise: 0.04 } },
    { id: 'wires', name: 'The two probe wires touch each other', seed: 20, board: demo, faults: { senseStuck: true }, expect: out => !out.stoppedWith && !out.refused ? ['every pair reads as connected and the test does not notice'] : [] },
    { id: 'weak', name: 'Weak power supply: servos at 35 % speed', seed: 21, board: demo, faults: { speed: 0.35 } },
    { id: 'worn', name: 'Worn arm servos: 2 degrees of play (the angle sensors correct it)', seed: 22, board: demo, faults: { extraPlay: 2 } },
    { id: 'bigger', name: 'Board 2 mm wider than its KiCad outline', seed: 23, board: demo, world: { realW: 102 } },
  ];
}
