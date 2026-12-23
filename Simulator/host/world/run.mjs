// node world/run.mjs <port> [scenario ids...]   runs the scenarios against a running emulator. env SPEED, FRESH=1 (does the set-up anew), SEED (other random numbers: noise, play, fitting errors)
import { client, setup } from './site/lab.mjs';
import { runScenario } from './site/lab.mjs';
import { scenarios } from './site/scenarios.mjs';
import fs from 'fs';
const port = process.argv[2] || 8300, only = process.argv.slice(3), c = client('http://127.0.0.1:' + port); c.speed = +(process.env.SPEED || 30);
const say = m => console.log('   ', m);
const load = f => JSON.parse(fs.readFileSync(new URL('./site/' + f, import.meta.url)));
const all = (await scenarios(load)).filter(s => !only.length || only.includes(s.id)); for (const s of all) s.seed += 1000 * +(process.env.SEED || 0);
let flash;
const fl = new URL('./calibrated.json', import.meta.url);
if (fs.existsSync(fl) && !process.env.FRESH) flash = JSON.parse(fs.readFileSync(fl));
else {
  await c.post('reset', { seed: 1, flash: 'clear' }); await c.post('speed', { speed: c.speed });
  await new Promise(r => setTimeout(r, 200));
  const t = Date.now(); await setup(c, say); flash = await c.flash(); fs.writeFileSync(fl, JSON.stringify(flash)); say(`set-up took ${((Date.now() - t) / 1000).toFixed(0)} s`);
}
const out = [];
for (const sc of all) {
  const t = Date.now();
  let r; try { r = await runScenario(c, sc, flash, say); } catch (e) { r = { name: sc.name, pass: false, problems: ['ERROR ' + e.message] }; }
  r.id = sc.id; r.wallSeconds = +((Date.now() - t) / 1000).toFixed(0); out.push(r);
  console.log(r.pass ? 'PASS' : 'FAIL', sc.id, '-', sc.name, `(${r.wallSeconds} s)`);
  for (const p of r.problems || []) console.log('     ', p);
  console.log('      tests', r.results, 'skipped', r.skipped, 'false open', r.falseOpen, 'false short', r.falseShort, 'found', r.realFaultsFound + '/' + r.realFaults, 'closest arms', r.closestArmsMm, 'mm, worst needle', r.worstNeedleMm, 'mm, stop:', r.stoppedWith || r.refused || '-');
}
fs.writeFileSync(new URL('./last_run_' + (only.join('_') || 'all') + '.json', import.meta.url), JSON.stringify(out, null, 1));
