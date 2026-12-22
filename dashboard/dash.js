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
};
function toast(t) {   // the reason, in view wherever the page is scrolled
  let b = document.getElementById('why');
  if (!b) { b = document.createElement('div'); b.id = 'why'; b.setAttribute('role', 'alert');
    b.style.cssText = 'position:fixed;left:50%;bottom:18px;transform:translateX(-50%);max-width:min(680px,92vw);background:var(--s1,#1b1c20);color:var(--errT,#f08a8a);border:1px solid currentColor;border-radius:10px;padding:10px 14px;z-index:99;box-shadow:0 6px 24px #0008;font-size:14px;line-height:1.4';
    document.body.append(b); }
  b.textContent = t; b.hidden = false; clearTimeout(toast.t); toast.t = setTimeout(() => b.hidden = true, 9000);
}
cmd = async function (o) {
  try { const d = await Link.cmd(o); note = d.error || ''; if (note) { const w = WHY[note] || note.charAt(0).toUpperCase() + note.slice(1) + '.'; say(w, 1); toast(w); } return d; }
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
