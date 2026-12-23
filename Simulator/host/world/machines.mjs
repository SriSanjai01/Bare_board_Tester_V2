// node world/machines.mjs <port> <first machine> <how many> [print]   every machine has its own printing and fitting errors: the person sets it
// up from the start, then a board with pads in all corners is tested. print: 1 = an old printer (0.5 mm shafts, 0.3 mm lengths), 0 = exact, 2 = twice as bad
import { client, setup, runScenario, spreadBoard } from './site/lab.mjs';
const [port, first, count, print] = [process.argv[2] || 8320, +(process.argv[3] || 1), +(process.argv[4] || 1), +(process.argv[5] ?? 1)];
const c = client('http://127.0.0.1:' + port); c.speed = +(process.env.SPEED || 30); let bad = 0; const quiet = () => {};
for (let m = first; m < first + count; m++) {
  c.machine = m; c.print = print; let line = `machine ${m} print ${print}: `, ok = false;
  try {
    await c.post('reset', { seed: m, machine: m, print, flash: 'clear' }); await c.post('speed', { speed: c.speed }); await new Promise(r => setTimeout(r, 100));
    let no = ''; await setup(c, quiet).catch(e => { no = e.message; }); const s = await c.status(), flash = await c.flash(); line += `crosses ${s.miss.map(v => v.toFixed(2)).join(' / ')} mm`;
    // arms printed far worse than an old printer does it may be refused, but only for that reason: the crosses do not fit together within 0.3 mm
    if (no) { ok = print > 1 && no === 'not ready after the set-up' && s.miss.some(v => v > 0.3) && !s.ready; console.log(ok ? 'ok  ' : 'FAIL', line + (ok ? ', rightly refused (allowed: 0.3 mm)' : ' ERROR ' + no)); bad += !ok; continue; }
    const B = spreadBoard(m), nets = B.pads.at(-1)[2], sc = { name: 'spread', seed: m, board: B, open: [m * 7 % B.pads.length], short: [[m % nets, (m + 3) % nets]].filter(([a, b]) => a !== b) };
    const r = await runScenario(c, sc, flash, quiet); ok = r.pass; line += `, needle ${r.worstNeedleMm} mm, tests ${r.results}, false open ${r.falseOpen}, false short ${r.falseShort}, faults ${r.realFaultsFound}/${r.realFaults}, arms ${r.closestArmsMm} mm`;
    if (!ok) line += ' ' + (r.problems || []).join('; ').slice(0, 300);
  } catch (e) { line += ' ERROR ' + e.message; }
  console.log(ok ? 'ok  ' : 'FAIL', line); bad += !ok;
}
console.log(`${count} machines, ${bad} wrong`);
