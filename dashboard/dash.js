// The tester's own dashboard, running from the web site: it reaches the tester over USB instead of Wi-Fi, or runs the demo.
OFFLINE = 'Not connected. Plug the tester in by USB and press Connect, or try the demo.';
get = async function (p) {
  if (p === '/status') return Link.status();
  const m = /^\/results\?from=(\d+)/.exec(p);
  if (m) return Link.results(+m[1]);
  throw new Error('unknown ' + p);
};
cmd = async function (o) {
  try { const d = await Link.cmd(o); note = d.error || ''; if (note) say(note, 1); return d; }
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
  }
  Link.on(show); show(Link.mode);
  const OFF = OFFLINE;
  Link.on(m => { if (m !== 'none') OFFLINE = OFF; });
  // the page asks for the status twice a second and would write over the reason: keep the reason as its offline message
  document.getElementById('lbUsb').onclick = async () => { try { await Link.connect(); OFFLINE = OFF; } catch (e) { if (e.name === 'NotFoundError') return; OFFLINE = 'Not connected: ' + e.message; say(OFFLINE, 1); } };
  document.getElementById('lbDemo').onclick = () => Link.demo(true);
  document.getElementById('lbOff').onclick = () => Link.mode === 'demo' ? Link.demo(false) : Link.close();
  document.getElementById('lbSample').onclick = async () => {
    try {
      const [a, c] = await Promise.all(['samples/demo_100x100.kicad_pcb', 'samples/demo_100x100.d356'].map(f => fetch(f).then(r => r.text())));
      layText = a; coText = c; coName = 'demo_100x100.d356';
      document.getElementById('dLayT').textContent = 'demo_100x100.kicad_pcb'; document.getElementById('dLay').classList.add('done');
      document.getElementById('dCoT').textContent = coName; document.getElementById('dCo').classList.add('done');
      if (Link.mode === 'demo') await Link.cmd({ do: 'close', w: 100, h: 100 });
      location.hash = '#files'; await read();
    } catch (e) { say('The example board could not be loaded.', 1); }
  };
  Link.reconnect();   // a tester picked before is taken again without asking
})();
