// The tester's own dashboard, running from the web site: it reaches the tester over USB instead of Wi-Fi, or runs the demo.
OFFLINE = 'Not connected. Plug the tester in by USB and press Connect, or try the demo.';
get = async function (p) {
  if (p === '/status') return Link.status();
  const m = /^\/results\?from=(\d+)/.exec(p);
  if (m) return Link.results(+m[1]);
  throw new Error('unknown ' + p);
};
// The tester's refusals in plain words, with where to go next
const WHY = {
  'finish the set-up first': 'Locked until the set-up is finished, so the arms never move before they are calibrated. Do Set-up (probe heights, touch sensors) and Calibrate (crosses) on the left first. This needs the built machine with its motors and sensors connected.',
  'switch the arms on first': 'Switch the arms on first (Calibrate page).',
  'close the clamp first': 'Close the clamp on the board first.',
  'read a board first': 'Load a board first (Board files on the left).',
  'load a board first': 'Load a board first: press “Load the example board”, or use Board files on the left.',
};
function toast(t) {   // the reason, in view wherever the page is scrolled
  let b = document.getElementById('why');
  if (!b) { b = document.createElement('div'); b.id = 'why'; b.setAttribute('role', 'alert');
    b.style.cssText = 'position:fixed;left:50%;bottom:18px;transform:translateX(-50%);max-width:min(680px,92vw);background:var(--s1,#1b1c20);color:var(--errT,#f08a8a);border:1px solid currentColor;border-radius:10px;padding:10px 14px;z-index:99;box-shadow:0 6px 24px #0008;font-size:14px;line-height:1.4';
    document.body.append(b); }
  b.textContent = t; b.hidden = false; clearTimeout(toast.t); toast.t = setTimeout(() => b.hidden = true, 9000);
}
// which board the real tester was given last, with its settings
let inTester = '';
const boardKey = () => ['side', 'turn', 'all', 'basis'].map(k => document.getElementById(k).value).join() + layText;
cmd = async function (o) {
  try { const d = await Link.cmd(o); if (o.do === 'load' && !d.error && Link.mode === 'usb') inTester = boardKey(); note = d.error || ''; if (note) { const w = WHY[note] || note.charAt(0).toUpperCase() + note.slice(1) + '.'; say(w, 1); toast(w); } return d; }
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
    t.textContent = mode === 'usb' ? 'Connected to the tester by USB' : mode === 'demo' ? 'DEMO: a pretend tester. Its faults are invented, nothing is measured.' : (Link.supported ? 'Not connected' : 'USB needs Chrome or Edge on a computer. The demo works everywhere.');
    document.getElementById('lbUsb').hidden = mode !== 'none' || !Link.supported;
    document.getElementById('lbDemo').hidden = mode !== 'none';
    document.getElementById('lbOff').hidden = mode === 'none';
    document.getElementById('lbSample').hidden = mode === 'none';
    if (mode === 'none') {   // nothing is known about the tester any more, also when the cable was pulled out during a test
      if (S) S = { ...S, busy: false, done: 0, total: 0, current: -1 };
      document.querySelectorAll('main button').forEach(b => { b.disabled = false; });
      [['#pClamp', 'Clamp'], ['#pArms', 'Arms'], ['#pProbe', 'Probes'], ['#pCal', 'Calibration']].forEach(([q, t]) => pill(q, '', t));
      marks(); kpis(); curPair();
    }
  }
  Link.on(show); show(Link.mode);
  const OFF = OFFLINE;
  Link.on(m => { if (m !== 'none') OFFLINE = OFF; });
  // the page asks for the status twice a second and would write over the reason: keep the reason as its offline message
  document.getElementById('lbUsb').onclick = async () => { try { await Link.connect(); OFFLINE = OFF; } catch (e) { if (e.name === 'NotFoundError' || e.name === 'AbortError') return; OFFLINE = 'Not connected: ' + e.message; say(OFFLINE, 1); } };
  document.getElementById('lbDemo').onclick = () => Link.demo(true);
  document.getElementById('lbOff').onclick = () => Link.mode === 'demo' ? Link.demo(false) : Link.close();
  document.getElementById('lbSample').onclick = async () => {
    try {
      if (!await example()) return;
      await read();
      if (Link.mode === 'demo') await Link.cmd({ do: 'close' }); else location.hash = '#files';
    } catch (e) { say('The example board could not be loaded.', 1); }
  };
  const el = id => document.getElementById(id);
  let sample = '';   // the example's layout text, once it was used
  async function example() {
    const m = Link.mode;
    const [a, c] = await Promise.all(['samples/demo_100x100.kicad_pcb', 'samples/demo_100x100.d356'].map(f => fetch(f).then(r => { if (!r.ok) throw new Error(f); return r.text(); })));
    if (Link.mode !== m) return false;   // the demo was left meanwhile
    sample = layText = a; coText = c; coName = 'demo_100x100.d356';
    el('side').value = el('turn').value = '0';
    el('dLayT').textContent = 'demo_100x100.kicad_pcb'; el('dLay').classList.add('done');
    el('dCoT').textContent = coName; el('dCo').classList.add('done');
    return true;
  }
  // The demo starts with a board in a closed clamp, so Start works at once: the page's board, or else the example.
  // Afterwards the page is as before, and results of the demo and of the tester never mix.
  const FIELDS = ['side', 'turn', 'all', 'basis', 'bw', 'bh'];
  const snap = () => { let saved = null; try { saved = localStorage.getItem('board'); } catch (e) {}
    return { layText, coText, coName, saved, v: FIELDS.map(k => el(k).value), t: ['dLay', 'dCo'].map(k => [el(k + 'T').textContent, el(k).classList.contains('done')]), sub: el('dashSub').textContent }; };
  const clear = () => { R = []; running = false; t0 = 0; renderRes(); drawMap(); kpis(); };
  function putBack(o) {
    try { if (o.saved === null) localStorage.removeItem('board'); else localStorage.board = o.saved; } catch (e) {}
    if (layText === sample) {
      layText = o.layText; coText = o.coText; coName = o.coName;
      FIELDS.forEach((k, i) => { el(k).value = o.v[i]; });
      ['dLay', 'dCo'].forEach((k, i) => { el(k + 'T').textContent = o.t[i][0]; el(k).classList.toggle('done', o.t[i][1]); });
      P = []; W = H = 0; el('rNotes').innerHTML = el('cNotes').innerHTML = ''; [...el('rStats').children].forEach(c => { c.firstChild.textContent = '–'; });
      if (layText) read(true);
      plan(); el('dashSub').textContent = o.sub;
    }
    clear();
  }
  let was = 'none', before = null;
  Link.on(async m => {
    if (m === was) return;
    if (was === 'demo') putBack(before);
    was = m;
    try {
      if (m === 'demo') {
        before = snap(); clear();
        if (!layText && !await example()) return;
        await read(); if (Link.mode === 'demo') await Link.cmd({ do: 'close' });
      } else if (m === 'usb') {   // the tester forgets its board when it restarts: give it the one on the page
        const s = await Link.status();
        if (!layText) { await restore(); if (layText) inTester = boardKey(); }
        else if (!s.busy && (!s.total || inTester !== boardKey())) await read();
      }
    } catch (e) { if (m === 'demo') say('The example board could not be loaded.', 1); }
  });
  Link.reconnect();   // a tester picked before is taken again without asking
})();
