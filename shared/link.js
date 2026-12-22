// Talks to the V2 tester over the USB cable (Web Serial, Chrome or Edge on a computer), or to a pretend tester (demo).
// The firmware answers the same requests as over its own Wi-Fi: one line "<id> <path> [data]" in, one line "@<id> <code> <json>" out.
const Link = (() => {
  let port = null, writer = null, reader = null, mode = 'none', next = 1, buf = '', log = [], hello = null, opening = null, gen = 0;
  const waiting = new Map(), listeners = new Set();
  const tell = () => listeners.forEach(f => f(mode));
  // The site's tabs are separate pages, and only one can hold the USB port. The page that wants it asks the others to let go.
  // One that is running a test or a move keeps it: opening the port can restart the ESP32.
  let busy = false;
  const bc = typeof BroadcastChannel !== 'undefined' ? new BroadcastChannel('v2-usb') : null;
  if (bc) bc.onmessage = async e => {
    if (e.data !== 'take' || mode !== 'usb') return;
    if (busy) { bc.postMessage('busy'); return; }
    await close(); bc.postMessage('freed');
  };
  function freeOthers() {
    if (!bc) return Promise.resolve('free');
    return new Promise(done => {
      let t = setTimeout(() => end('free'), 300);
      const h = e => { if (e.data === 'busy') end('busy'); else if (e.data === 'freed') { clearTimeout(t); t = setTimeout(() => end('free'), 150); } };
      function end(v) { clearTimeout(t); bc.removeEventListener('message', h); done(v); }
      bc.addEventListener('message', h); bc.postMessage('take');
    });
  }
  // the main page says when this page's tab is shown: take the port if it is free
  if (typeof addEventListener === 'function') addEventListener('message', e => { if (e.origin === location.origin && e.data && e.data.v2usb === 'shown' && mode === 'none' && 'serial' in navigator) Link.reconnect(); });
  async function readLoop(reader) {
    const dec = new TextDecoder();
    try {
      for (;;) {
        const { value, done } = await reader.read();
        if (done) break;
        buf += dec.decode(value, { stream: true });
        let i;
        while ((i = buf.indexOf('\n')) >= 0) {
          const line = buf.slice(0, i).replace(/\r$/, ''); buf = buf.slice(i + 1);
          const m = /^@(\d+) (\d+) (.*)$/.exec(line);
          if (m && waiting.has(+m[1])) { const w = waiting.get(+m[1]); waiting.delete(+m[1]); try { w.ok({ code: +m[2], d: JSON.parse(m[3]) }); } catch (e) { w.no(e); } }
          else if (line.trim()) { log.push(line); if (log.length > 200) log.shift(); }
        }
      }
    } catch (e) { /* unplugged */ }
    if (mode === 'usb') await close();   // unplugged: let go of the port so it can be opened again
  }
  function ask(path, data, ms = 4000) {
    if (mode !== 'usb') return Promise.reject(new Error('not connected'));
    const id = next++, line = `${id} ${path}${data !== undefined ? ' ' + data : ''}\n`;
    return new Promise((ok, no) => {
      const t = setTimeout(() => { waiting.delete(id); no(new Error('no answer')); }, ms);
      waiting.set(id, { ok: v => { clearTimeout(t); ok(v); }, no: e => { clearTimeout(t); no(e); } });
      writer.write(new TextEncoder().encode(line)).catch(no);
    });
  }
  // One open at a time. A port this page still holds is let go first, so it is never opened twice.
  function open(p) {
    if (mode === 'usb' && port === p && hello) return Promise.resolve(hello);
    if (!opening) opening = doOpen(p).finally(() => { opening = null; });
    return opening;
  }
  async function doOpen(p) {
    if (port) await close();
    const g = ++gen, stopped = () => { if (g !== gen) throw Object.assign(new Error('Stopped.'), { name: 'AbortError' }); };   // close() was called meanwhile, for example to start the demo
    if (await freeOthers() === 'busy') throw new Error('The tester is running a test or a move in another tab of this site. Wait until it has finished, then try again.');
    stopped();
    if (p.readable || p.writable) { try { await p.close(); } catch (e) {} }
    stopped();
    port = p; buf = '';
    try { await port.open({ baudRate: 115200, bufferSize: 65536 }); }
    catch (e) { stopped(); port = null; throw new Error(/already open|Failed to open/i.test(e.message) ? 'The COM port is busy: another program has it open. Close the Arduino IDE Serial Monitor (and any other tab of this site), then press Connect again.' : e.message); }
    if (g !== gen) { try { await p.close(); } catch (e) {} stopped(); }
    const seen = log.length;
    try { await port.setSignals({ dataTerminalReady: false, requestToSend: false }); } catch (e) {}
    stopped();
    writer = port.writable.getWriter(); reader = port.readable.getReader();
    mode = 'usb'; readLoop(reader);
    for (let k = 0; k < 16; k++) {   // the ESP32 may restart when the port opens: wait for it
      try { const r = await ask('/hello', undefined, 600); if (r.d.version === 2) { hello = r.d; tell(); return r.d; } } catch (e) {}
      stopped();
    }
    const said = log.slice(seen).filter(l => /[a-z]{3}/i.test(l)).slice(-2).join(' | ').slice(0, 160);
    await close();
    throw new Error(said
      ? 'The ESP32 is running, but not the V2 firmware (it printed: \u201c' + said + '\u201d). Flash the V2 firmware on the Flash & test page, then press Connect again.'
      : 'The ESP32 did not answer. Flash the V2 firmware on the Flash & test page first. If it is already flashed, press the EN button on the ESP32, wait 3 seconds and press Connect again.');
  }
  // Stops reading and writing first: a port that is still being read cannot be closed.
  async function close() {
    gen++; mode = 'none'; hello = null; busy = false;
    const p = port, r = reader, w = writer; port = null; reader = null; writer = null;
    for (const [, x] of waiting) x.no(new Error('disconnected')); waiting.clear();
    if (r) { try { await r.cancel(); } catch (e) {} try { r.releaseLock(); } catch (e) {} }
    if (w) { try { w.releaseLock(); } catch (e) {} }
    if (p) { try { await p.close(); } catch (e) {} }
    tell();
  }
  return {
    supported: 'serial' in navigator,
    get mode() { return mode; }, log,
    on(f) { listeners.add(f); },
    async connect() { if (!this.supported) throw new Error('Use Chrome or Edge on a computer: only they can open a USB port.'); if (opening) { try { return await opening; } catch (e) {} } if (mode === 'usb' && hello) return hello; return open(await navigator.serial.requestPort()); },
    async reconnect() { if (!this.supported) return null; if (opening) return opening.catch(() => null); const ps = await navigator.serial.getPorts(); for (const p of ps) { try { return await open(p); } catch (e) {} } return null; },
    close,
    demo(on) { if (opening) close(); else if (mode === 'usb') return; mode = on ? 'demo' : 'none'; if (on) Demo.reset(); tell(); },
    async status() { if (mode === 'demo') return Demo.status(); const d = (await ask('/status')).d; busy = !!d.busy; return d; },
    freeOthers,
    async results(from) { if (mode === 'demo') return Demo.results(from); return (await ask('/results', from)).d; },
    async cmd(o) { if (mode === 'demo') return Demo.cmd(o); return (await ask('/cmd', JSON.stringify(o), 8000)).d; },
  };
})();

// A pretend tester for trying the pages without the machine. Its faults are invented, nothing is measured.
const Demo = (() => {
  let S, tests = [], pads = [], job = null, faults = null;
  const fresh = () => ({ busy: false, armsOn: true, heights: true, ready: true, clamp: 'open', probes: 'up', armDir: 0, clampDir: 0, trim: [0, 0, 0, 0],
    up: [true, true], down: [true, true], liftOn: [true, true], tip: [[0, 0], [0, 0]], fit: [0.6, 0.7], calibrated: [true, true], touchRef: [true, true], touch: [false, false], sensors: true, raw: [212.4, 97.1, 33.8, 281.5], sensorFit: [0.1, 0.1],
    cross: [[true, true, true, true, true], [true, true, true, true, true]], us: [1500, 1500, 1500, 1500, 1200, 1200, 1500, 1500, 1500, 1500], done: 0, total: 0, current: -1 });
  function reset() { if (job) clearInterval(job); S = fresh(); tests = []; pads = []; job = null; }
  function plan(all) {
    const by = new Map(); pads.forEach((p, i) => { if (!by.has(p[2])) by.set(p[2], []); by.get(p[2]).push(i); });
    const T = [], g = [...by.values()];
    for (const l of g) for (let k = 1; k < l.length; k++) T.push({ a: l[k - 1], b: l[k], want: 1 });
    for (let i = 0; i < g.length; i++) for (let j = i + 1; j < g.length; j++) {
      const a = g[i][0], b = g[j][0];
      if (!all && Math.hypot(pads[a][0] - pads[b][0], pads[a][1] - pads[b][1]) > 30) continue;
      T.push({ a, b, want: 0 });
    }
    return T;
  }
  function cmd(o) {
    const ok = { ok: true };
    if (S.busy && !['stop', 'off', 'keep', 'release'].includes(o.do)) return { error: 'busy' };
    switch (o.do) {
      case 'load': {
        if (!(o.w >= 60 && o.w <= 160 && o.h >= 60 && o.h <= 160)) return { error: 'the tester holds 60 to 160 mm each way' };
        pads = o.pads || []; tests = o.tests ? o.tests.map(t => ({ a: t[0], b: t[1], want: t[2] })) : plan(o.all);
        if (tests.length > 1500) return { error: 'more than 1500 tests: choose nearby nets only' };
        S.done = 0; S.total = tests.length; S.current = -1;
        const opens = tests.filter(t => t.want).length;
        const pick = (l) => l.length ? l[Math.floor(Math.random() * l.length)] : null;   // one invented open and one invented short
        faults = { open: pick(tests.filter(t => t.want)), short: pick(tests.filter(t => !t.want)) };
        return { ok: true, opens, shorts: tests.length - opens, opensLeft: 0, shortsLeft: 0 };
      }
      case 'test':
        if (!tests.length) return { error: 'load a board first' };
        if (S.clamp !== 'closed') return { error: 'close the clamp first' };
        S.busy = true; S.done = 0; S.current = 0; tests.forEach(t => t.res = 0);
        job = setInterval(step, 260); return ok;
      case 'stop': case 'off': if (job) clearInterval(job); job = null; S.busy = false; S.current = -1; S.probes = 'up'; if (o.do === 'off') { S.us = S.us.map(() => 0); S.armsOn = false; } return ok;
      case 'open': S.clamp = 'open'; return ok;
      case 'close': S.clamp = 'closed'; return ok;
      case 'probes': S.probes = o.n ? 'down' : 'up'; return ok;
      case 'armson': S.armsOn = true; S.us = S.us.map(u => u || 1500); return ok;
      case 'touch': return { ok: true, connected: false };
      default: return ok;
    }
  }
  function step() {
    const t = tests[S.current];
    if (!t) { clearInterval(job); job = null; S.busy = false; S.current = -1; S.pair = null; return; }
    S.pair = [t.a, t.b];
    const bad = t === faults.open || t === faults.short;
    t.is = bad ? 1 - t.want : t.want; t.res = bad ? 2 : 1;
    S.done = S.current + 1; S.current++;
    S.us = S.us.map((u, i) => i < 4 ? 1500 + Math.round(300 * Math.sin(S.current * 0.7 + i)) : u);
  }
  return {
    reset,
    status: () => JSON.parse(JSON.stringify(S)),
    results: (from) => ({ results: tests.slice(from, Math.min(S.done, from + 60)).map(t => [t.a, t.b, t.want, t.is, t.res]) }),
    cmd,
  };
})();
