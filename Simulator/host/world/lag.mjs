// node world/lag.mjs <port> <speeds...>   how far a crank lags behind its command when the motors are slower than the model's 0.2 s / 60 deg
import { client } from './site/lab.mjs'; import { kicadBoard } from './site/lab.mjs'; import fs from 'fs';
const c = client('http://127.0.0.1:' + process.argv[2]); c.speed = 200;
const flash = JSON.parse(fs.readFileSync(new URL('./calibrated.json', import.meta.url))), demo = kicadBoard(JSON.parse(fs.readFileSync(new URL('./site/boards/demo_100x100.json', import.meta.url))));
for (const f of process.argv.slice(3).map(Number)) {
  await c.post('reset', { seed: 4, flash, faults: { speed: f }, board: { w: 100, h: 100, pads: demo.pads } }); await c.post('speed', { speed: c.speed }); await new Promise(r => setTimeout(r, 80));
  let s = await c.do({ do: 'armson' }), n = 0; await c.cmd({ do: 'load', w: 100, h: 100, pads: demo.pads });
  for (let i = 0; i < 30 && !s.error; i++) { const r = await c.cmd({ do: 'over', n: i * 5 }); if (r.ok) { s = await c.idle(); n++; } }
  console.log(`motor speed x${f} (${(0.2 / f).toFixed(2)} s / 60 deg): ${n} moves, largest lag ${s.lag.toFixed(2)} deg ${s.error || 'no error'}`);
}
