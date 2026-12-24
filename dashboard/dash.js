// The tester's own dashboard, running from the web site: it reaches the tester over USB instead of Wi-Fi, or runs the demo.
OFFLINE = 'Not connected. Plug the tester in by USB and press Connect, or try the demo.';
Link.strict = true;   // an ESP32 with an older firmware is not used: it cannot say which board it holds
get = async function (p) {
  if (p === '/status') return Link.status();
  const m = /^\/results\?from=(\d+)/.exec(p);
  if (m) return Link.results(+m[1]);
  throw new Error('unknown ' + p);
};
WHY['read a board first'] = 'Load a board first: press “Load the example board”, or use Board files on the left.';
function toast(t) {   // the reason, in view wherever the page is scrolled
  let b = document.getElementById('why');
  if (!b) { b = document.createElement('div'); b.id = 'why'; b.setAttribute('role', 'alert');
    b.style.cssText = 'position:fixed;left:50%;bottom:18px;transform:translateX(-50%);max-width:min(680px,92vw);background:var(--s1,#1b1c20);color:var(--errT,#f08a8a);border:1px solid currentColor;border-radius:10px;padding:10px 14px;z-index:99;box-shadow:0 6px 24px #0008;font-size:14px;line-height:1.4';
    document.body.append(b); }
  b.textContent = t; b.hidden = false; clearTimeout(toast.t); toast.t = setTimeout(() => b.hidden = true, 9000);
}
tell = t => { note = t; say(t, 1); toast(t); };
cmd = async function (o) {
  try { const d = await Link.cmd(o); note = plain(d.error); if (note) { say(note, 1); toast(note); } return d; }
  catch (e) { note = ''; say(OFFLINE, 1); return { error: 'lost' }; }
};
(function bar() {
  const b = document.createElement('div');
  b.id = 'linkbar';
  b.innerHTML = `<style>#linkbar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;background:var(--s1);border:1px solid var(--line);border-radius:12px;padding:10px 12px;margin-bottom:14px}
#linkbar [hidden]{display:none}#linkbar b{margin-right:auto}#linkbar .demo{color:var(--warnT);font-weight:650}</style>
<b id="lbText">Not connected</b><button class="btn pri" id="lbUsb">Connect by USB</button><button class="btn" id="lbDemo">Try the demo</button><button class="btn" id="lbSample" hidden>Load the example board</button><button class="btn" id="lbOff" hidden>Disconnect</button>`;
  document.querySelector('main').prepend(b);
  const t = document.getElementById('lbText');
  function show(mode) {
    t.className = mode === 'demo' ? 'demo' : '';
    t.textContent = mode === 'usb' ? 'Connected to the tester by USB' : mode === 'demo' ? 'DEMO: a pretend tester. Its faults are invented, nothing is measured.' : (Link.why ? 'This ESP32 needs the new firmware (Flash & test)' : Link.supported ? 'Not connected' : 'USB needs Chrome or Edge on a computer. The demo works everywhere.');
    document.getElementById('lbUsb').hidden = mode !== 'none' || !Link.supported;
    document.getElementById('lbDemo').hidden = mode !== 'none';
    document.getElementById('lbOff').hidden = mode === 'none';
    document.getElementById('lbSample').hidden = mode === 'none';
    if (mode === 'none') {   // nothing is known about the tester any more, also when the cable was pulled out during a test
      if (S) S = { ...S, busy: false, done: 0, total: 0, current: -1, board: '', run: 0 };
      lock(false);
      [['#pClamp', 'Clamp'], ['#pArms', 'Arms'], ['#pProbe', 'Probes'], ['#pCal', 'Calibration']].forEach(([q, t]) => pill(q, '', t));
      marks(); kpis(); curPair();
    }
  }
  Link.on(show); show(Link.mode);
  const OFF = OFFLINE;
  Link.on(m => { OFFLINE = m === 'none' && Link.why ? 'Not connected: ' + Link.why : OFF; });
  // the page asks for the status twice a second and would write over the reason: keep the reason as its offline message
  document.getElementById('lbUsb').onclick = async () => { try { await Link.connect(); OFFLINE = OFF; } catch (e) { if (e.name === 'NotFoundError' || e.name === 'AbortError') return; OFFLINE = 'Not connected: ' + e.message; say(OFFLINE, 1); } };
  document.getElementById('lbDemo').onclick = () => Link.demo(true);
  document.getElementById('lbOff').onclick = () => Link.mode === 'demo' ? Link.demo(false) : Link.close();
  document.getElementById('lbSample').onclick = async () => {
    try {
      if (!await example()) return;
      await read();
      if (Link.mode === 'demo') { await Link.cmd({ do: 'open' }); await Link.cmd({ do: 'close' }); } else location.hash = '#files';
    } catch (e) { say('The example board could not be loaded.', 1); }
  };
  const el = id => document.getElementById(id);
  let sample = '';   // the example's layout text, once it was used
  async function example() {
    const m = Link.mode, had = layText;
    const [a, c] = await Promise.all(['samples/demo_100x100.kicad_pcb', 'samples/demo_100x100.d356'].map(f => fetch(f).then(r => { if (!r.ok) throw new Error(f); return r.text(); })));
    if (Link.mode !== m) return false;   // the demo was left meanwhile
    if (layText !== had) return true;   // the user loaded a board while the example was still on its way: that one stays
    sample = layText = a; layName = 'demo_100x100.kicad_pcb'; coText = c; coName = 'demo_100x100.d356';
    el('side').value = el('turn').value = '0';
    el('dLayT').textContent = layName; el('dLay').classList.add('done');
    el('dCoT').textContent = coName; el('dCo').classList.add('done');
    return true;
  }
  // The demo starts with a board in a closed clamp, so Start works at once: the page's board, the one kept from last time, or else the example.
  // Afterwards the page is as before, and results of the demo and of the tester never mix.
  const FIELDS = ['side', 'turn', 'all', 'basis', 'bw', 'bh'];
  const snap = () => { let saved = null; try { saved = localStorage.getItem('board'); } catch (e) {}
    return { layText, layName, coText, coName, saved, ID, BASE, R, OLD, LEFT, run, N, v: FIELDS.map(k => el(k).value), t: ['dLay', 'dCo'].map(k => [el(k + 'T').textContent, el(k).classList.contains('done')]), sub: el('dashSub').textContent }; };
  const clear = () => { R = []; OLD = []; running = false; run = t0 = 0; renderRes(); drawMap(); kpis(); };
  async function putBack(o) {
    clear();
    // the example goes, and a board that was there before lies as before. A board that was loaded during the demo stays, and goes into the tester when one is connected
    if (layText === sample || (layText === o.layText && ID !== o.ID)) await swapBack(o);
    if (W && ID === o.ID && Link.mode !== 'demo') { R = o.R; OLD = o.OLD; LEFT = o.LEFT; run = o.run; N = o.N; save(); renderRes(); marks(); kpis(); }   // what was measured before the demo
  }
  async function swapBack(o) {
    try { if (o.saved === null) localStorage.removeItem('board'); else localStorage.board = o.saved; } catch (e) {}
    layText = o.layText; layName = o.layName; coText = o.coText; coName = o.coName;
    FIELDS.forEach((k, i) => { el(k).value = o.v[i]; });
    ['dLay', 'dCo'].forEach((k, i) => { el(k + 'T').textContent = o.t[i][0]; el(k).classList.toggle('done', o.t[i][1]); });
    P = []; W = H = N = LEFT = 0; ID = BASE = ''; el('rNotes').innerHTML = el('cNotes').innerHTML = ''; [...el('rStats').children].forEach(c => { c.firstChild.textContent = '–'; });
    plan(); clear(); el('dashSub').textContent = o.sub;
    if (layText) await read(1);
  }
  let was = 'none', before = null;   // before: the page as it was when the demo began
  // The demo leaves alone what the browser keeps: the board from before, with what the tester really measured on it. Only another board the user loads is kept, without invented results.
  const keep = save;
  save = () => {
    if (Link.mode !== 'demo' || !before) return keep();
    if (layText === sample || BASE === before.BASE) return;
    const shown = OLD; OLD = []; keep(); OLD = shown;
  };
  Link.on(async m => {
    if (m === was) return;
    const from = was; was = m;
    try {
      if (from === 'demo' && before) { const o = before; before = null; await putBack(o); }
      if (m === 'demo') {
        const first = !layText; if (first) await restore();   // the board kept from last time, with the results of its first position
        if (Link.mode !== 'demo') return;
        before = snap(); if (first) before.N = before.LEFT = 0;   // no tester has made a plan for it yet
        clear();
        if (!layText && !await example()) return;
        await read(); if (Link.mode === 'demo') { await Link.cmd({ do: 'open' }); await Link.cmd({ do: 'close' }); }
      } else if (m === 'usb') {   // the tester forgets its board when it restarts: give it the one on the page
        if (!layText) await restore();
        if (W && !S.busy && S.board !== ID) await read();
      }
    } catch (e) { if (m === 'demo') say('The example board could not be loaded.', 1); }
  });
  // Esc pressed in the page around this one: every motor off
  addEventListener('message', e => { if (e.origin === location.origin && e.data && e.data.v2usb === 'off') cmd({ do: 'off' }); });
  Link.reconnect();   // a tester picked before is taken again without asking
})();
