// The dashboard, served by the ESP32 itself (no internet needed: no outside fonts or scripts).
#pragma once
const char PAGE[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="en" data-theme="dark"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Bare Board Tester V2</title>
<style>
:root{--bg:#0f1012;--s1:#17181b;--s2:#1f2024;--s3:#2a2b30;--line:rgba(255,255,255,.09);--line2:rgba(255,255,255,.16);--ink:#ececec;--soft:#a3a3a3;--faint:#6f7177;
--acc:#4c8dff;--good:#0aac23;--goodT:#53c556;--warn:#fbb315;--warnT:#fbb315;--bad:#dc3c3d;--badT:#ff6b6b;--grid:#303030;--board:#1d2a24;--boardLine:#3c5a4b;--pad:#c9a54a}
[data-theme=light]{--bg:#f3f4f6;--s1:#fff;--s2:#f7f8fa;--s3:#eceef2;--line:rgba(11,11,11,.10);--line2:rgba(11,11,11,.18);--ink:#0b0b0b;--soft:#55595f;--faint:#8a8f96;
--acc:#1f6feb;--good:#0aac23;--goodT:#006c10;--warnT:#8a5a00;--badT:#b3261e;--grid:#e7e7e7;--board:#e3efe8;--boardLine:#6f9c84;--pad:#a8841f}
*{box-sizing:border-box}html,body{height:100%}body{margin:0;font:14px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;color:var(--ink);background:var(--bg);font-variant-numeric:tabular-nums}
button,input,select{font:inherit;color:inherit}
.app{display:grid;grid-template-columns:220px 1fr;grid-template-rows:56px 1fr;height:100vh}
.top{grid-column:1/3;display:flex;align-items:center;gap:12px;padding:0 16px;background:var(--s1);border-bottom:1px solid var(--line)}
.brand{display:flex;align-items:center;gap:10px;font-weight:650;letter-spacing:.2px;min-width:200px}.logo{width:28px;height:28px;border-radius:7px;background:linear-gradient(135deg,var(--acc),#7a5cff);display:grid;place-items:center;color:#fff;font-size:12px;font-weight:800}
.brand small{display:block;color:var(--faint);font-weight:500;font-size:11px;letter-spacing:.4px;text-transform:uppercase}
.pills{display:flex;gap:8px;flex:1;flex-wrap:wrap;overflow:hidden;height:30px}.pill{display:inline-flex;align-items:center;gap:6px;height:28px;padding:0 10px;border:1px solid var(--line);border-radius:999px;color:var(--soft);font-size:12.5px;white-space:nowrap}
.dot{width:8px;height:8px;border-radius:50%;background:var(--faint)}.on .dot{background:var(--good);box-shadow:0 0 0 3px rgba(10,172,35,.18)}.off .dot{background:var(--bad)}.mid .dot{background:var(--warn)}
.estop{height:40px;padding:0 18px;border:0;border-radius:9px;background:var(--bad);color:#fff;font-weight:750;letter-spacing:.6px;cursor:pointer;box-shadow:0 0 0 3px rgba(220,60,61,.25)}
.estop:hover{filter:brightness(1.1)}.ghost{height:36px;padding:0 12px;border:1px solid var(--line2);border-radius:8px;background:transparent;cursor:pointer;color:var(--ink)}
nav{background:var(--s1);border-right:1px solid var(--line);padding:14px 10px;display:flex;flex-direction:column;gap:2px}
nav a{display:flex;align-items:center;gap:10px;padding:9px 12px;border-radius:8px;color:var(--soft);text-decoration:none;font-weight:550}
nav a:hover{background:var(--s2);color:var(--ink)}nav a.cur{background:var(--s3);color:var(--ink)}nav svg{width:17px;height:17px;stroke:currentColor;fill:none;stroke-width:1.8}
nav .sep{margin:14px 12px 6px;font-size:11px;color:var(--faint);text-transform:uppercase;letter-spacing:.6px}nav .foot{margin-top:auto;padding:10px 12px;color:var(--faint);font-size:12px}
main{overflow:auto;padding:20px 24px 40px}.view{display:none;max-width:1360px;margin:auto}.view.cur{display:block}
h1{font-size:20px;margin:0 0 2px;font-weight:650}h2{font-size:14px;margin:0;font-weight:650}.sub{color:var(--soft);margin:0 0 18px}
.card{background:var(--s1);border:1px solid var(--line);border-radius:12px;padding:16px}.card>header{display:flex;align-items:center;gap:8px;margin:-2px 0 12px}.card>header .r{margin-left:auto}
.grid{display:grid;gap:14px}.kpis{grid-template-columns:repeat(6,minmax(0,1fr))}.cols{grid-template-columns:minmax(0,1.55fr) minmax(320px,1fr);align-items:start}.two{grid-template-columns:repeat(auto-fit,minmax(300px,1fr))}
.kpi{padding:14px 16px}.kpi .l{color:var(--soft);font-size:12px;display:flex;align-items:center;gap:6px}.kpi .v{font-size:26px;font-weight:650;margin-top:4px;letter-spacing:-.3px}.kpi .s{color:var(--faint);font-size:12px}
.ico{width:14px;height:14px;display:inline-block;flex:none}
.btn{height:38px;padding:0 14px;border:1px solid var(--line2);border-radius:8px;background:var(--s2);cursor:pointer;font-weight:550;display:inline-flex;align-items:center;gap:6px}
.btn:hover{background:var(--s3)}.btn.pri{background:var(--acc);border-color:var(--acc);color:#fff}.btn.pri:hover{filter:brightness(1.08)}.btn:disabled{opacity:.4;cursor:default;filter:none}
.btn.danger{color:var(--badT)}button:focus-visible,input:focus-visible,select:focus-visible,a:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}.soft{color:var(--soft)}.faint{color:var(--faint)}.mt{margin-top:12px}
input[type=number],select,input[type=search]{height:36px;padding:0 10px;border:1px solid var(--line2);border-radius:8px;background:var(--s2)}input[type=number]{width:86px}
label.f{display:flex;flex-direction:column;gap:4px;font-size:12px;color:var(--soft)}
.bar{height:10px;border-radius:5px;background:var(--s3);display:flex;gap:2px;overflow:hidden}.bar i{display:block;height:100%}
.legend{display:flex;gap:14px;flex-wrap:wrap;margin-top:8px;font-size:12px;color:var(--soft)}.legend span{display:inline-flex;align-items:center;gap:6px}.sw{width:10px;height:10px;border-radius:3px;display:inline-block}
#map{width:100%;height:auto;display:block;background:var(--s2);border-radius:10px}
.tip{position:fixed;pointer-events:none;z-index:9;background:var(--s3);border:1px solid var(--line2);border-radius:8px;padding:7px 10px;font-size:12px;box-shadow:0 6px 24px rgba(0,0,0,.3);display:none;max-width:280px}
.now{display:grid;grid-template-columns:1fr auto 1fr;gap:8px;align-items:center;text-align:center}.now b{display:block;font-size:16px}.now .arrow{color:var(--faint)}
.log{list-style:none;margin:0;padding:0;max-height:248px;overflow:auto}.log li{display:flex;gap:8px;padding:6px 0;border-bottom:1px solid var(--line);font-size:12.5px}.log li:last-child{border:0}
.tag{display:inline-flex;align-items:center;gap:5px;font-weight:650;font-size:12px}.PASS{color:var(--goodT)}.FAIL{color:var(--badT)}.SKIP{color:var(--warnT)}
table{width:100%;border-collapse:collapse}th{position:sticky;top:0;background:var(--s1);text-align:left;font-size:12px;color:var(--soft);font-weight:600;padding:8px 10px;border-bottom:1px solid var(--line2)}
td{padding:8px 10px;border-bottom:1px solid var(--line);vertical-align:top}tr:hover td{background:var(--s2)}.tw{max-height:560px;overflow:auto;border:1px solid var(--line);border-radius:10px}
.chips{display:flex;gap:6px;flex-wrap:wrap}.chip{height:30px;padding:0 12px;border:1px solid var(--line2);border-radius:999px;background:transparent;cursor:pointer;color:var(--soft);font-size:12.5px}.chip.cur{background:var(--ink);color:var(--bg);border-color:var(--ink)}
.drop{border:1.5px dashed var(--line2);border-radius:12px;padding:18px;display:flex;gap:14px;align-items:center;cursor:pointer;background:var(--s2)}.drop:hover,.drop.over{border-color:var(--acc)}.drop input{display:none}
.drop .fi{width:40px;height:40px;border-radius:10px;background:var(--s3);display:grid;place-items:center;flex:none}.drop b{display:block}.drop.done{border-style:solid;border-color:var(--good)}
.note{border-radius:10px;padding:10px 12px;font-size:13px;display:flex;gap:10px;align-items:flex-start;margin-top:10px;border:1px solid var(--line)}
.note.good{background:rgba(10,172,35,.08);border-color:rgba(10,172,35,.35)}.note.warn{background:rgba(251,179,21,.08);border-color:rgba(251,179,21,.4)}.note.bad{background:rgba(220,60,61,.08);border-color:rgba(220,60,61,.45)}
.note ul{margin:6px 0 0;padding-left:18px;max-height:140px;overflow:auto}
.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}.stat{background:var(--s2);border-radius:8px;padding:8px 10px}.stat b{display:block;font-size:18px}.stat span{color:var(--soft);font-size:12px}
.steps{counter-reset:s}.step{display:grid;grid-template-columns:28px 1fr;gap:12px;padding:14px 0;border-top:1px solid var(--line)}.step:first-child{border:0;padding-top:0}
.step>i{counter-increment:s;width:28px;height:28px;border-radius:50%;background:var(--s3);display:grid;place-items:center;font-style:normal;font-weight:650;font-size:13px}.step>i::before{content:counter(s)}
.step.ok>i{background:var(--good);color:#fff}.step.ok>i::before{content:"✓"}.step p{margin:4px 0 10px;color:var(--soft);max-width:70ch}
.motors{display:grid;grid-template-columns:repeat(auto-fill,minmax(190px,1fr));gap:8px}.motor{background:var(--s2);border-radius:8px;padding:8px 10px;font-size:12px}.motor .mb{height:6px;border-radius:3px;background:var(--s3);margin-top:6px;position:relative}.motor .mb i{position:absolute;top:-2px;width:3px;height:10px;border-radius:2px;background:var(--acc)}
.jog{display:grid;grid-template-columns:repeat(3,48px);gap:6px}.jog button{height:48px;justify-content:center}
#msg{min-height:20px;margin-bottom:6px}.err{color:var(--badT);font-weight:600}
.warnTxt{color:var(--warnT);font-weight:600}
@media (max-width:1100px){.kpis{grid-template-columns:repeat(3,1fr)}.cols{grid-template-columns:1fr}}
@media (max-width:760px){.app{grid-template-columns:1fr;grid-template-rows:auto auto 1fr}nav{flex-direction:row;overflow:auto;padding:6px;border-right:0;border-bottom:1px solid var(--line)}nav .sep,nav .foot{display:none}.top{flex-wrap:wrap;padding:8px 12px;height:auto}.pills{display:none}main{padding:14px}.kpis{grid-template-columns:repeat(2,1fr)}.stats{grid-template-columns:repeat(2,1fr)}}
@media (forced-colors:active){.bar i{border:1px solid CanvasText}}
</style></head><body>
<svg width="0" height="0" style="position:absolute"><defs>
<symbol id="i-ok" viewBox="0 0 16 16"><circle cx="8" cy="8" r="7" fill="#0aac23"/><path d="M4.5 8.2l2.3 2.3 4.7-4.9" stroke="#fff" stroke-width="1.8" fill="none"/></symbol>
<symbol id="i-bad" viewBox="0 0 16 16"><circle cx="8" cy="8" r="7" fill="#dc3c3d"/><path d="M5.3 5.3l5.4 5.4M10.7 5.3l-5.4 5.4" stroke="#fff" stroke-width="1.8"/></symbol>
<symbol id="i-skip" viewBox="0 0 16 16"><path d="M8 1.5l7 12.5H1z" fill="#fbb315"/><path d="M8 6v4M8 11.6v.4" stroke="#0b0b0b" stroke-width="1.6"/></symbol>
<symbol id="i-info" viewBox="0 0 16 16"><circle cx="8" cy="8" r="7" fill="#4c8dff"/><path d="M8 7v4.5M8 4.6v.4" stroke="#fff" stroke-width="1.7"/></symbol>
</defs></svg>
<div class="app">
<div class="top"><div class="brand"><div class="logo">BT</div><div>Bare Board Tester<small>V2 · Sri Sanjai A</small></div></div>
<div class="pills"><span class="pill" id="pConn"><i class="dot"></i><span>Connecting</span></span><span class="pill" id="pClamp"><i class="dot"></i><span>Clamp</span></span><span class="pill" id="pArms"><i class="dot"></i><span>Arms</span></span><span class="pill" id="pProbe"><i class="dot"></i><span>Probes</span></span><span class="pill" id="pCal"><i class="dot"></i><span>Calibration</span></span></div>
<button class="ghost" id="theme" title="Light or dark" aria-label="Light or dark">◐</button><button class="ghost" data-do="off">Motors off</button><button class="estop" data-do="stop" title="Stops every motor at once (key: Esc)">EMERGENCY STOP</button></div>
<nav>
<a href="#dash" class="cur"><svg viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="9" rx="1.5"/><rect x="14" y="3" width="7" height="5" rx="1.5"/><rect x="14" y="12" width="7" height="9" rx="1.5"/><rect x="3" y="16" width="7" height="5" rx="1.5"/></svg>Live test</a>
<a href="#files"><svg viewBox="0 0 24 24"><path d="M14 3H6a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V9z"/><path d="M14 3v6h6M8 13h8M8 17h5"/></svg>Board files</a>
<a href="#results"><svg viewBox="0 0 24 24"><path d="M4 6h16M4 12h16M4 18h10"/></svg>Results</a>
<div class="sep">Machine</div>
<a href="#setup"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1"/></svg>Set-up</a>
<a href="#cal"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="8"/><path d="M12 2v5M12 17v5M2 12h5M17 12h5"/></svg>Calibrate</a>
<div class="foot">Designed by Sri Sanjai A · Bannari Amman Institute of Technology</div></nav>
<main>
<div id="msg" role="status" aria-live="polite"></div>

<section class="view cur" id="v-dash"><h1>Live test</h1><p class="sub" id="dashSub">Load a board on the Board files page, then start the test.</p>
<div class="grid kpis">
<div class="card kpi"><div class="l">Progress</div><div class="v" id="kDone">0 %</div><div class="s" id="kDoneS">0 of 0 tests</div></div>
<div class="card kpi"><div class="l"><svg class="ico"><use href="#i-ok"/></svg>Passed</div><div class="v" id="kPass">0</div><div class="s">as expected</div></div>
<div class="card kpi"><div class="l"><svg class="ico"><use href="#i-bad"/></svg>Opens</div><div class="v" id="kOpen">0</div><div class="s">should connect, do not</div></div>
<div class="card kpi"><div class="l"><svg class="ico"><use href="#i-bad"/></svg>Shorts</div><div class="v" id="kShort">0</div><div class="s">should be apart, touch</div></div>
<div class="card kpi"><div class="l"><svg class="ico"><use href="#i-skip"/></svg>Skipped</div><div class="v" id="kSkip">0</div><div class="s">could not be probed</div></div>
<div class="card kpi"><div class="l">Time left</div><div class="v" id="kEta">–</div><div class="s" id="kEtaS">about 4.5 s per test</div></div>
</div>
<div class="grid cols mt">
<div class="card"><header><h2>Board</h2><span class="soft" id="mapInfo"></span><span class="r legend" style="margin:0"><span><i class="sw" style="background:var(--pad)"></i>Pad</span><span><i class="sw" style="background:var(--acc)"></i>Probing now</span><span><svg class="ico"><use href="#i-bad"/></svg>Fault</span></span></header>
<svg id="map" viewBox="0 0 100 100" role="img" aria-label="Board map with pads and the pair being tested"></svg>
<div class="row mt"><button class="btn pri" id="run">▶ Start test</button><button class="btn" id="over">Move above first pair</button><button class="btn" data-do="probes" data-n="1">Probes down</button><button class="btn" data-do="probes" data-n="0">Probes up</button><button class="btn" id="touch">Tips connected?</button></div></div>
<div class="grid">
<div class="card"><header><h2>Probing now</h2><span class="r soft" id="nowTag"></span></header><div class="now"><div><span class="faint">Left probe</span><b id="nowA">–</b><span class="soft" id="nowAn"></span></div><div class="arrow">⟷</div><div><span class="faint">Right probe</span><b id="nowB">–</b><span class="soft" id="nowBn"></span></div></div></div>
<div class="card"><header><h2>Outcome</h2><span class="r soft" id="outPct"></span></header><div class="bar" id="outBar" role="img" aria-label="Share of passed, failed and skipped tests"></div>
<div class="legend"><span><i class="sw" style="background:var(--good)"></i>Passed</span><span><i class="sw" style="background:var(--bad)"></i>Open or short</span><span><i class="sw" style="background:var(--warn)"></i>Skipped</span><span><i class="sw" style="background:var(--s3)"></i>To do</span></div></div>
<div class="card"><header><h2>Faults found</h2><a class="r soft" href="#results">All results →</a></header><ul class="log" id="log"><li class="faint">No faults yet.</li></ul></div>
</div></div></section>

<section class="view" id="v-files"><h1>Board files</h1><p class="sub">The layout gives the pads, the outline and the routed copper. The coordinate file, if you have it, is used to double-check every position.</p>
<div class="grid two">
<label class="drop" id="dLay"><input type="file" id="fLay" accept=".kicad_pcb"><span class="fi">▦</span><span><b>Layout file (.kicad_pcb)</b><span class="soft" id="dLayT">Required. Click or drop the file here.</span></span></label>
<label class="drop" id="dCo"><input type="file" id="fCo" accept=".d356,.ipc,.pos,.csv,.txt"><span class="fi">⌖</span><span><b>Coordinate file (optional)</b><span class="soft" id="dCoT">IPC-D-356 test netlist (.d356, .ipc) or KiCad position file (.pos, .csv).</span></span></label>
</div>
<div class="card mt"><header><h2>How the board lies</h2></header><div class="row" style="gap:16px">
<label class="f">Side facing up<select id="side"><option value="0">Top</option><option value="1">Bottom</option></select></label>
<label class="f">Position<select id="turn"><option value="0">As drawn</option><option value="1">Quarter turn left</option></select></label>
<label class="f">What should connect<select id="basis"><option value="cu">Routed copper (tracks, vias, zones)</option><option value="net">Net names only</option></select></label>
<label class="f">Short tests<select id="all"><option value="1">Every pair of nets</option><option value="0">Only nets closer than 10 mm</option></select></label>
</div><div id="plan" class="note" hidden></div></div>
<div class="grid two mt">
<div class="card"><header><h2>Routing found in the layout</h2></header><div class="stats" id="rStats"><div class="stat"><b>–</b><span>Tracks</span></div><div class="stat"><b>–</b><span>Vias</span></div><div class="stat"><b>–</b><span>Zones</span></div><div class="stat"><b>–</b><span>Copper layers</span></div></div><div id="rNotes"><p class="soft mt">No layout loaded.</p></div></div>
<div class="card"><header><h2>Coordinate check</h2></header><div id="cNotes"><p class="soft">Add a coordinate file to compare every pad with the layout.</p></div></div>
</div></section>

<section class="view" id="v-results"><h1>Results</h1><p class="sub" id="resSub">Updated live while the test runs.</p>
<div class="row" style="justify-content:space-between;margin-bottom:10px"><div class="chips" id="chips"><button class="chip cur" data-f="all">All</button><button class="chip" data-f="bad">Faults</button><button class="chip" data-f="open">Opens</button><button class="chip" data-f="short">Shorts</button><button class="chip" data-f="skip">Skipped</button></div>
<div class="row"><input type="search" id="q" placeholder="Search pad or net" aria-label="Search pad or net"><button class="btn" id="csv">Export CSV</button></div></div>
<div class="tw"><table><thead><tr><th>#</th><th>Pads</th><th>Net</th><th>Expected</th><th>Measured</th><th>Result</th></tr></thead><tbody id="res"></tbody></table></div></section>

<section class="view" id="v-setup"><h1>Set-up</h1><p class="sub">Needed once. Everything is kept when the power is off.</p>
<div class="grid cols"><div class="card steps">
<div class="step"><i></i><div><h2>Fit the parts</h2><p>Choose a motor and press Centre. It turns to its middle and all other motors switch off. Then push the part on in the position shown. Keep the part off until the motor has stopped.</p>
<div class="row"><select id="motor" aria-label="Motor"></select><button class="btn" id="centre">Centre this motor</button></div><p id="fit" class="soft"></p></div></div>
<div class="step" id="stClamp"><i></i><div><h2>Clamp</h2><p>Four pads push any board, square, rectangular or round, to the exact middle. Front and back close first, then the sides. Hold Close until all four touch. A round board: its diameter both times.</p>
<div class="row"><label class="f">Width (left–right), mm<input id="bw" type="number" min="60" max="160" value="150"></label><label class="f">Depth (front–back), mm<input id="bh" type="number" min="60" max="160" value="100"></label><button class="btn" id="open" style="align-self:flex-end">Open</button><button class="btn pri" id="close" style="align-self:flex-end">Hold to close</button></div>
<p class="faint">60–99 mm: small pads, 100–160 mm: large pads, chosen for each direction.</p>
<details><summary class="soft">Pads wrong?</summary><p class="faint">Press Motors off first.</p><div class="row"><button class="btn" data-do="clampdir">They move the wrong way</button></div><div class="row mt" id="trims"></div></details></div></div>
<div class="step" id="stLift"><i></i><div><h2>Probe heights</h2><p>Put a board in the clamp under both probes. Up: the tip about 10 mm above the board. Down: the needle touches and is pushed up about 1.5 mm. Then press Measure touch: the probe goes down once and the touch sensor learns where the board is. The first press switches the motor on and it may jump.</p><div class="grid two" id="lifts"></div></div></div>
<div class="step" id="stArms"><i></i><div><h2>Arms</h2><p class="warnTxt">The first time (before the crosses): push both arms by hand until each tip is above its cross 1, they jump if they are somewhere else. Once the crosses are saved, the angle sensors know where the arms are and each motor starts right where its arm stands.</p>
<div class="row"><button class="btn pri" data-do="armson">Switch the arms on</button><button class="btn" data-do="park">Park the arms</button><button class="btn" data-do="relearn">Relearn (after a slipped horn)</button></div><p class="soft" id="sens"></p></div></div>
</div>
<div class="card"><header><h2>Motors</h2><span class="r faint">pulse width, live</span></header><div class="motors" id="motors"></div></div></div></section>

<section class="view" id="v-cal"><h1>Calibrate</h1><p class="sub">Put the printed cross sheet in the clamp. Go to a cross, move the tip exactly above it with the arrows, then save. Start with cross 1.</p>
<div class="grid cols"><div class="card"><div class="row" style="gap:16px"><label class="f">Arm<select id="arm"><option value="0">Left arm</option><option value="1">Right arm</option></select></label><label class="f">Step, mm<select id="step"><option>0.5</option><option>1</option><option selected>2</option><option>5</option></select></label></div>
<div class="row mt" id="crosses"></div>
<div class="row mt" style="gap:20px;align-items:center"><div class="jog"><span></span><button class="btn" data-jog="0,1" aria-label="Away from you">▲</button><span></span><button class="btn" data-jog="-1,0" aria-label="Left">◀</button><span></span><button class="btn" data-jog="1,0" aria-label="Right">▶</button><span></span><button class="btn" data-jog="0,-1" aria-label="Towards you">▼</button><span></span></div>
<button class="btn pri" id="savecross">Save cross 1</button></div><p id="fitmsg" class="soft mt"></p>
<details><summary class="soft">Arms wrong?</summary><p class="faint">Press Motors off first. Both buttons delete saved crosses.</p><div class="row"><button class="btn" data-do="armdir">Arms move the wrong way</button><button class="btn danger" id="clearcross">Delete this arm's crosses</button></div></details></div>
<div class="card"><header><h2>Accuracy</h2></header><div class="stats" style="grid-template-columns:1fr 1fr"><div class="stat"><b id="acc0">–</b><span>Left arm, worst miss</span></div><div class="stat"><b id="acc1">–</b><span>Right arm, worst miss</span></div></div><p class="faint mt">The board test is refused until both arms are calibrated.</p></div></div></section>
</main></div>
<div class="tip" id="tip"></div>
<script src="/board.js"></script>
<script>
const $=s=>document.querySelector(s),all=s=>document.querySelectorAll(s),esc=t=>String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'})[c]);
let S={},cross=0,note='',running=false,B=null,CO=null,P=[],R=[],W=0,H=0,TURN=0,filt='all',t0=0;
const SEC=4.5;var OFFLINE='No answer from the tester. Is this device on the V2-Tester Wi-Fi?';   // the web copy changes this
const M=[['Left arm, front motor (GPIO16)','Fit the crank as close as the teeth allow: point it straight towards you.'],['Left arm, back motor (GPIO17)','Fit the crank as close as the teeth allow: point it at the base, then turn it about 30° away from you.'],['Right arm, back motor (GPIO18)','Fit the crank as close as the teeth allow: point it straight away from you.'],['Right arm, front motor (GPIO19)','Fit the crank as close as the teeth allow: point it at the base, then turn it about 30° towards you.'],
['Left probe up/down (GPIO21)','Push the slider to the middle of its travel, about 6 mm below the top, then fit the gear.'],['Right probe up/down (GPIO22)','Push the slider to the middle of its travel, about 6 mm below the top, then fit the gear.'],
['Clamp, left pad (GPIO25)','Fit the gear with the pad where a board 133 mm wide would touch it (large pads), or 93 mm (small pads).'],['Clamp, right pad (GPIO26)','Fit the gear with the pad where a board 133 mm wide would touch it (large pads), or 93 mm (small pads).'],
['Clamp, front pad (GPIO27)','Fit the gear with the pad where a board 133 mm deep would touch it (large pads), or 93 mm (small pads).'],['Clamp, back pad (GPIO13)','Fit the gear with the pad where a board 133 mm deep would touch it (large pads), or 93 mm (small pads).']];
function say(t,e){const m=$('#msg');m.textContent=t||'';m.className=e?'err':'soft'}
async function get(p){const r=await fetch(p,{signal:AbortSignal.timeout(4000)});return r.json()}
async function cmd(o){try{const r=await fetch('/cmd',{method:'POST',headers:{'X-V2':'1','Content-Type':'application/json'},body:JSON.stringify(o),signal:AbortSignal.timeout(4000)}),d=await r.json();note=d.error||'';if(note)say(note,1);return d}catch(e){note='';say(OFFLINE,1);return{error:'lost'}}}
// views
function route(){const v=(location.hash||'#dash').slice(1);all('.view').forEach(s=>s.classList.toggle('cur',s.id=='v-'+v));all('nav a').forEach(a=>a.classList.toggle('cur',a.getAttribute('href')=='#'+v))}
addEventListener('hashchange',route);route();
$('#theme').onclick=()=>{const d=document.documentElement,t=d.dataset.theme=='dark'?'light':'dark';d.dataset.theme=t;localStorage.theme=t};if(localStorage.theme)document.documentElement.dataset.theme=localStorage.theme;
addEventListener('keydown',e=>{if(e.key=='Escape')cmd({do:'stop'})});
// set-up
M.forEach((m,i)=>$('#motor').add(new Option(m[0],i)));const showFit=()=>$('#fit').textContent=M[$('#motor').value][1];$('#motor').onchange=showFit;showFit();
$('#centre').onclick=()=>cmd({do:'centre',n:+$('#motor').value});
$('#motors').innerHTML=M.map((m,i)=>`<div class="motor"><div>${esc(m[0])}</div><div class="faint" id="mu${i}">off</div><div class="mb"><i id="mb${i}" style="left:50%;display:none"></i></div></div>`).join('');
$('#trims').innerHTML=['Left','Right','Front','Back'].map((n,k)=>`<button class="btn" data-do="trim" data-pad="${k}" data-x="0.5">${n} pad 0.5 mm out</button><button class="btn" data-do="trim" data-pad="${k}" data-x="-0.5">${n} 0.5 mm in</button>`).join('');
['Left probe','Right probe'].forEach((n,k)=>{const d=document.createElement('div');d.className='card';d.style.background='var(--s2)';d.innerHTML=`<b>${n}</b> <span class="soft" id="h${k}"></span><div class="row mt">`+[-5,-1,1,5].map(x=>`<button class="btn" data-do="lift" data-side="${k}" data-x="${x}" aria-label="${n} ${x} degrees">${x>0?'+':'−'}${Math.abs(x)}°</button>`).join('')+`</div><div class="row mt"><button class="btn" data-do="saveup" data-side="${k}">Save as up</button><button class="btn" data-do="savedown" data-side="${k}">Save as down</button><button class="btn" data-do="touchref" data-side="${k}">Measure touch</button></div>`;$('#lifts').append(d)});
for(let i=0;i<5;i++){const b=document.createElement('button');b.className='btn';b.onclick=()=>{cross=i;draw();cmd({do:'cross',side:+$('#arm').value,n:i})};$('#crosses').append(b)}
all('[data-do]').forEach(b=>b.onclick=()=>{const o={do:b.dataset.do};for(const k of['side','x','n','pad'])if(k in b.dataset)o[k]=+b.dataset[k];cmd(o)});
all('[data-jog]').forEach(b=>b.onclick=()=>{const[x,y]=b.dataset.jog.split(','),s=+$('#step').value;cmd({do:'jog',side:+$('#arm').value,x:x*s,y:y*s})});
$('#arm').onchange=()=>{cross=0;draw()};
$('#savecross').onclick=async()=>{const d=await cmd({do:'savecross',side:+$('#arm').value,n:cross});if(d.ok){note='Saved cross '+(cross+1);say(note)}};
$('#clearcross').onclick=()=>cmd({do:'clearcross',side:+$('#arm').value});
const size=()=>({w:+$('#bw').value,h:+$('#bh').value});
$('#open').onclick=()=>cmd({do:'open',...size()});
let hold=0;const c=$('#close');
async function grip(e){e.preventDefault();if(hold)return;hold=1;const d=await cmd({do:'close',...size()});if(d.error){hold=0;return}if(!hold){cmd({do:'release'});return}hold=setInterval(()=>cmd({do:'keep'}),250)}
function letgo(){if(!hold)return;clearInterval(hold);hold=0;cmd({do:'release'})}
c.onpointerdown=grip;for(const n of['pointerup','pointerleave','pointercancel','blur'])c.addEventListener(n,letgo);addEventListener('blur',letgo);
c.onkeydown=e=>{if((e.key==' '||e.key=='Enter')&&!e.repeat)grip(e)};c.onkeyup=letgo;c.oncontextmenu=e=>e.preventDefault();
// files
let layText='',coText='',coName='';
function dropper(lab,inp,fn){lab.addEventListener('dragover',e=>{e.preventDefault();lab.classList.add('over')});lab.addEventListener('dragleave',()=>lab.classList.remove('over'));
lab.addEventListener('drop',e=>{e.preventDefault();lab.classList.remove('over');const f=e.dataTransfer.files[0];if(f)fn(f)});inp.onchange=e=>{const f=e.target.files[0];if(f)fn(f)}}
dropper($('#dLay'),$('#fLay'),async f=>{layText=await f.text();$('#dLayT').textContent=f.name;$('#dLay').classList.add('done');read()});
dropper($('#dCo'),$('#fCo'),async f=>{coText=await f.text();coName=f.name;$('#dCoT').textContent=f.name;$('#dCo').classList.add('done');read()});
for(const i of['#side','#turn','#all','#basis'])$(i).onchange=read;
const li=a=>'<ul>'+a.slice(0,40).map(x=>`<li>${esc(x)}</li>`).join('')+(a.length>40?`<li>… and ${a.length-40} more</li>`:'')+'</ul>';
const icon=k=>`<svg class="ico" style="margin-top:2px"><use href="#i-${k=='good'?'ok':k=='bad'?'bad':k=='warn'?'skip':'info'}"/></svg>`;
const noteH=(k,t,ex)=>`<div class="note ${k}">${icon(k)}<div>${t}${ex||''}</div></div>`;
function plan(k,t){const p=$('#plan');p.hidden=!t;p.className='note '+k;p.innerHTML=t?icon(k)+`<div>${t}</div>`:''}
async function read(keep){if(!layText)return;B=null;CO=null;
try{B=readBoard(layText,$('#side').value=='1')}catch(e){P=[];W=0;plan('bad',esc(e.message));$('#rNotes').innerHTML=noteH('bad',esc(e.message));drawMap();return}
const r=B.routing;[r.tracks,r.vias,r.zones,r.layers].forEach((v,i)=>$('#rStats').children[i].firstChild.textContent=v);let h='';
if(!r.tracks&&!r.zones)h+=noteH('warn','<b>No routed copper in this layout.</b> Choose “Net names only” to test against the net names, or route the board in KiCad first.');
if(r.split.length)h+=noteH('warn',`<b>${r.split.length} nets are not fully routed.</b> Their pads are not joined by copper, so with “Routed copper” the tester expects them to be <b>apart</b> on the bare board.`,li(r.split.map(s=>`${s.net}: ${s.parts} separate pieces`)));
if(r.merged.length)h+=noteH('warn',`<b>Copper joins ${r.merged.length} groups of different nets</b> (a closed solder jumper, a net tie, or a short in the layout). With “Routed copper” the tester expects them to be <b>connected</b>.`,li(r.merged.map(m=>m.join(' + '))));
if(r.unfilled.length)h+=noteH('warn',`<b>${r.unfilled.length} zones have no fill saved.</b> In KiCad press B (fill all zones), save, then load the file again.`);
if(!h)h=noteH('good','Every net is one piece of copper and no copper joins two nets.');$('#rNotes').innerHTML=h;
let blocked=false;
if(coText){try{CO=crossCheck(B.cop,readCoordinates(coText,coName));const x=[];if(CO.moved&&CO.moved.length)x.push(...CO.moved);if(CO.missingInLayout&&CO.missingInLayout.length)x.push('Not in the layout: '+CO.missingInLayout.slice(0,30).join(', '));
let t=`<b>${esc(CO.label)}:</b> ${esc(CO.text)}`;if(CO.missingInFile&&CO.missingInFile.length)t+=` <span class="soft">${CO.missingInFile.length} layout ${CO.label.startsWith('IPC')?'pads':'parts'} are not in the file.</span>`;
let hh=noteH(CO.ok?'good':'bad',t,x.length?li(x):'');if(CO.netWarn&&CO.netWarn.length)hh+=noteH('warn',`<b>${CO.netWarn.length} nets of the test netlist are not one piece of copper in the layout.</b>`,li(CO.netWarn));$('#cNotes').innerHTML=hh;blocked=!CO.ok}
catch(e){$('#cNotes').innerHTML=noteH('bad',esc(e.message));blocked=true}}else $('#cNotes').innerHTML='<p class="soft">Add a coordinate file to compare every pad with the layout.</p>';
P=B.pads.map(p=>({...p,net:$('#basis').value=='net'?p.design:p.net}));
if(blocked){W=0;plan('bad','The board is <b>not</b> loaded into the tester, because the two files do not agree. Export both files again from the same KiCad board, or remove the coordinate file.');drawMap();return}
if(keep){W=B.w;H=B.h;TURN=+$('#turn').value;drawMap();plan('good',`Board ${W} × ${H} mm restored after the page was reloaded (${P.length} pads).`);$('#dashSub').textContent=`Board ${W} × ${H} mm · ${P.length} pads`;return}
await load(B.w,B.h,null,B.other?` ${B.other} pads are on the other side and need their own test.`:'');
if(W)try{localStorage.board=JSON.stringify({layText,coText,coName,side:$('#side').value,turn:$('#turn').value,all:$('#all').value,basis:$('#basis').value})}catch(e){}}
async function restore(){let o;try{o=JSON.parse(localStorage.board||'null')}catch(e){}if(!o)return;let s;try{s=await get('/status')}catch(e){return}if(!s.total)return;   // the tester still holds that board
layText=o.layText;coText=o.coText;coName=o.coName;for(const k of['side','turn','all','basis'])$('#'+k).value=o[k];$('#dLayT').textContent='Restored';$('#dLay').classList.add('done');if(coText){$('#dCoT').textContent=coName;$('#dCo').classList.add('done')}read(true)}
async function load(w,h,tests,extra){const nets=new Map();P.forEach(p=>{if(!nets.has(p.net))nets.set(p.net,nets.size)});const turn=tests?0:+$('#turn').value;
const o={do:'load',w,h,turn,all:+$('#all').value,pads:P.map(p=>[+p.x.toFixed(2),+p.y.toFixed(2),nets.get(p.net)])};if(tests)o.tests=tests;const d=await cmd(o);if(d.error){plan('bad',esc(d.error));return}
W=w;H=h;TURN=turn;$('#bw').value=turn?h:w;$('#bh').value=turn?w:h;R=[];t0=0;running=false;renderRes();drawMap();kpis();
const left=d.opensLeft+d.shortsLeft;const t=`Loaded: board ${w} × ${h} mm, ${P.length} pads, ${nets.size} ${$('#basis').value=='net'?'nets':'copper groups'}. <b>${d.opens}</b> open tests and <b>${d.shorts}</b> short tests, about ${Math.max(1,Math.round((d.opens+d.shorts)*SEC/60))} min.`+esc(extra||'')+(left?` <span class="warnTxt">Not reachable ${turn?'in either position':'like this'}: ${d.opensLeft} open and ${d.shortsLeft} short tests.</span>`+(turn?' Check these with a multimeter.':' Afterwards turn the board a quarter turn to the left, choose that position and test again.'):tests?'':o.all?' Every net and every two nets are covered.':' Shorts between nets further apart are not tested.');
plan(left?'warn':'good',t);$('#dashSub').textContent=`Board ${w} × ${h} mm · ${P.length} pads · ${nets.size} groups. Close the clamp, then start.`}
// map
const xy=p=>TURN?[H-p.y,W-p.x]:[p.x,H-p.y];
const rad=()=>Math.max(.7,Math.max(W,H)/110);
function drawMap(){const m=$('#map');if(!P.length||!W){m.setAttribute('viewBox','0 0 160 100');m.innerHTML='<text x="80" y="52" text-anchor="middle" font-size="5" fill="var(--faint)">No board loaded</text>';$('#mapInfo').textContent='';return}
const Wd=TURN?H:W,Hd=TURN?W:H,cc=Math.min(Wd,Hd)/2,r=rad(),pad=8;m.setAttribute('viewBox',`${-pad} ${-pad} ${Wd+2*pad} ${Hd+2*pad}`);
let g='';for(let x=0;x<=Wd;x+=10)g+=`<path d="M${x} -3V${Hd+3}" stroke="var(--grid)" stroke-width=".15"/>`;for(let y=0;y<=Hd;y+=10)g+=`<path d="M-3 ${y}H${Wd+3}" stroke="var(--grid)" stroke-width=".15"/>`;
const ol=B&&B.outline?B.outline.map(s=>{const a=xy({x:s[0][0],y:s[0][1]}),b=xy({x:s[1][0],y:s[1][1]});return`M${a[0].toFixed(2)} ${a[1].toFixed(2)}L${b[0].toFixed(2)} ${b[1].toFixed(2)}`}).join(''):'';
m.innerHTML=g+(ol?`<path d="${ol}" stroke="var(--boardLine)" stroke-width=".5" fill="none"/>`:`<rect width="${Wd}" height="${Hd}" fill="var(--board)" stroke="var(--boardLine)" stroke-width=".4"/>`)+
`<path d="M${Wd/2-cc} ${Hd/2-cc}L${Wd/2+cc} ${Hd/2+cc}" stroke="var(--faint)" stroke-width=".35" stroke-dasharray="2 2"/><text x="${Wd}" y="${Hd+5.5}" font-size="3.2" fill="var(--faint)" text-anchor="end">left probe tests below the line, right probe above</text>`+
`<g id="pads">`+P.map((p,i)=>{const[x,y]=xy(p);return`<circle data-i="${i}" cx="${x.toFixed(2)}" cy="${y.toFixed(2)}" r="${r}" fill="var(--pad)" stroke="var(--s2)" stroke-width="${r*.25}"/>`}).join('')+`</g><g id="faults"></g><g id="cur"></g>`;
$('#mapInfo').textContent=`${Wd} × ${Hd} mm as it lies`;marks()}
function marks(){const f=$('#faults');if(!f||!W)return;const r=rad(),bad=new Set();R.forEach(x=>{if(x[4]==2){bad.add(x[0]);bad.add(x[1])}});
f.innerHTML=[...bad].filter(i=>P[i]).map(i=>{const[x,y]=xy(P[i]);return`<circle cx="${x}" cy="${y}" r="${r*1.9}" fill="none" stroke="var(--bad)" stroke-width="${r*.55}"/>`}).join('')}
function curPair(){const g=$('#cur');const pr=S.busy&&S.pair&&P[S.pair[0]]&&P[S.pair[1]]&&W?S.pair:null;
if(!pr){if(g)g.innerHTML='';$('#nowA').textContent=$('#nowB').textContent='–';$('#nowAn').textContent=$('#nowBn').textContent='';$('#nowTag').textContent='';return}
const a=P[pr[0]],b=P[pr[1]],[x1,y1]=xy(a),[x2,y2]=xy(b),r=rad(),key=pr.join();
if(g.dataset.k!=key){g.dataset.k=key;g.innerHTML=`<path d="M${x1} ${y1}L${x2} ${y2}" stroke="var(--acc)" stroke-width="${r*.5}" stroke-dasharray="${r} ${r*.8}"/>`+[[x1,y1],[x2,y2]].map(([x,y])=>`<circle cx="${x}" cy="${y}" r="${r*2.4}" fill="none" stroke="var(--acc)" stroke-width="${r*.6}"><animate attributeName="r" values="${r*1.6};${r*3};${r*1.6}" dur="1.2s" repeatCount="indefinite"/></circle><circle cx="${x}" cy="${y}" r="${r*1.1}" fill="var(--acc)"/>`).join('')}
$('#nowA').textContent=a.name;$('#nowB').textContent=b.name;$('#nowAn').textContent=a.net;$('#nowBn').textContent=b.net;$('#nowTag').textContent=a.net==b.net?'Open test: should connect':'Short test: should be apart'}
const tip=$('#tip');$('#map').addEventListener('pointermove',e=>{const i=e.target.dataset&&e.target.dataset.i;if(i===undefined){tip.style.display='none';return}const p=P[+i];
tip.innerHTML=`<b>${esc(p.name)}</b><br><span class="soft">${esc(p.net)}</span>${p.design&&p.design!=p.net?`<br><span class="faint">KiCad net: ${esc(p.design)}</span>`:''}<br><span class="faint">${p.x.toFixed(2)}, ${p.y.toFixed(2)} mm from the front left corner</span>`;tip.style.display='block';tip.style.left=Math.min(innerWidth-290,e.clientX+14)+'px';tip.style.top=e.clientY+14+'px'});
$('#map').addEventListener('pointerleave',()=>tip.style.display='none');
// results
const kind=x=>x[4]==1?'pass':x[4]==2?(x[2]?'open':'short'):'skip';
const pn=(x)=>{const p=P[x[0]],q=P[x[1]];return[p?p.name:'pad '+x[0],q?q.name:'pad '+x[1],p?p.net:'',q?q.net:'']};
function rowH(x,n){const[a,b,na,nb]=pn(x),k=kind(x),exp=x[2]?'Connected':'Apart',got=x[4]==3?'—':x[3]?'Connected':'Apart';
const res=k=='pass'?'<span class="tag PASS"><svg class="ico"><use href="#i-ok"/></svg>Pass</span>':k=='skip'?`<span class="tag SKIP"><svg class="ico"><use href="#i-skip"/></svg>Skipped</span> <span class="faint">${esc(x[5]||'')}</span>`:`<span class="tag FAIL"><svg class="ico"><use href="#i-bad"/></svg>${k=='open'?'OPEN':'SHORT'}</span>`;
return`<tr><td class="faint">${n+1}</td><td>${esc(a)} – ${esc(b)}</td><td>${esc(na==nb?na:na+' / '+nb)}</td><td>${exp}</td><td>${got}</td><td>${res}</td></tr>`}
function renderRes(){const q=$('#q').value.trim().toLowerCase();const out=[];R.forEach((x,n)=>{const k=kind(x);if(filt=='bad'&&!(k=='open'||k=='short'))return;if(filt!='all'&&filt!='bad'&&k!=filt)return;
if(q&&!pn(x).join(' ').toLowerCase().includes(q))return;out.push(rowH(x,n))});
$('#res').innerHTML=out.length?out.slice(-1500).join(''):`<tr><td colspan="6" class="soft" style="padding:24px;text-align:center">${R.length?'Nothing matches.':'No results yet.'}</td></tr>`;
$('#resSub').textContent=R.length?`${R.length} of ${S.total||R.length} tests done.`:'Updated live while the test runs.'}
all('.chip').forEach(b=>b.onclick=()=>{filt=b.dataset.f;all('.chip').forEach(x=>x.classList.toggle('cur',x==b));renderRes()});$('#q').oninput=renderRes;
$('#csv').onclick=()=>{const L=[['test','pad_1','pad_2','net_1','net_2','expected','measured','result','reason']];R.forEach((x,n)=>{const[a,b,na,nb]=pn(x);L.push([n+1,a,b,na,nb,x[2]?'connected':'apart',x[4]==3?'':x[3]?'connected':'apart',kind(x),x[5]||''])});
const bl=new Blob([L.map(r=>r.map(v=>'"'+String(v).replace(/"/g,'""')+'"').join(',')).join('\n')],{type:'text/csv'}),a=document.createElement('a');a.href=URL.createObjectURL(bl);a.download='board_test_results.csv';a.click()};
function kpis(){const C={pass:0,open:0,short:0,skip:0};R.forEach(x=>C[kind(x)]++);const T=S.total||0,d=R.length;
$('#kDone').textContent=T?Math.floor(100*d/T)+' %':'0 %';$('#kDoneS').textContent=`${d} of ${T} tests`;$('#kPass').textContent=C.pass;$('#kOpen').textContent=C.open;$('#kShort').textContent=C.short;$('#kSkip').textContent=C.skip;
const meas=running&&t0&&d>3;let eta=(T-d)*(meas?(Date.now()-t0)/1000/d:SEC);$('#kEta').textContent=T&&d<T?(eta>=60?Math.round(eta/60)+' min':Math.round(eta)+' s'):'–';$('#kEtaS').textContent=meas?`${((Date.now()-t0)/1000/d).toFixed(1)} s per test, measured`:'about 4.5 s per test';
const seg=[['var(--good)',C.pass],['var(--bad)',C.open+C.short],['var(--warn)',C.skip]];$('#outBar').innerHTML=T?seg.filter(s=>s[1]).map(s=>`<i style="width:${100*s[1]/T}%;background:${s[0]}"></i>`).join(''):'';$('#outPct').textContent=T?`${C.open+C.short} faults`:'';
const F=R.map((x,n)=>[x,n]).filter(([x])=>x[4]==2).slice(-30).reverse();$('#log').innerHTML=F.length?F.map(([x,n])=>{const[a,b,na,nb]=pn(x);return`<li><span class="tag FAIL" style="min-width:62px"><svg class="ico"><use href="#i-bad"/></svg>${x[2]?'OPEN':'SHORT'}</span><span>${esc(a)} – ${esc(b)}<br><span class="faint">${esc(na==nb?na:na+' / '+nb)} · test ${n+1}</span></span></li>`}).join(''):'<li class="faint">No faults yet.</li>'}
// test
$('#run').onclick=async()=>{const d=await cmd({do:'test'});if(d.ok){R=[];t0=Date.now();running=true;renderRes();marks();kpis()}};
$('#over').onclick=()=>cmd({do:'over',n:0});
$('#touch').onclick=async()=>{const d=await cmd({do:'touch'});if(!d.error){note=d.connected?'The two tips are connected':'The two tips are not connected';say(note)}};
// status
function pill(id,cls,t){const p=$(id);p.className='pill '+cls;p.lastChild.textContent=t}
function draw(){if(!S.cross)return;const a=+$('#arm').value;[...$('#crosses').children].forEach((b,i)=>{b.textContent=(S.cross[a][i]?'✓ ':'')+'Cross '+(i+1);b.classList.toggle('pri',i==cross)});
$('#savecross').textContent='Save cross '+(cross+1);const n=S.cross[a].filter(x=>x).length;
$('#fitmsg').textContent=S.calibrated[a]?`This arm is calibrated. Worst miss: ${S.fit[a].toFixed(1)}°, about ${(S.fit[a]*2.6).toFixed(1)} mm at the tip.`:n==5?`The crosses do not fit together well (${S.fit[a].toFixed(1)}°). Go through them again.`:`${n} of 5 crosses saved.`;
[0,1].forEach(k=>{$('#h'+k).textContent=(S.liftOn[k]?'on':'off')+' · up '+(S.up[k]?'saved':'not saved')+' · down '+(S.down[k]?'saved':'not saved')+' · touch '+(S.touchRef&&S.touchRef[k]?'measured':'not measured')+(S.touch&&S.touch[k]?' · touching now':'');$('#acc'+k).textContent=S.calibrated[k]?`${S.fit[k].toFixed(1)}° ≈ ${(S.fit[k]*2.6).toFixed(1)} mm`:'not calibrated'});
pill('#pConn','on','Live');pill('#pClamp',S.clamp=='closed'?'on':S.clamp=='open'?'mid':'',`Clamp ${S.clamp}`);pill('#pArms',S.armsOn?'on':'',S.armsOn?'Arms on':'Arms off');pill('#pProbe',S.probes=='down'?'mid':'',`Probes ${S.probes}`);
const cal=S.calibrated[0]&&S.calibrated[1];pill('#pCal',cal?'on':'mid',cal?'Calibrated':'Not calibrated');
$('#stClamp').classList.toggle('ok',S.clamp=='closed');$('#stLift').classList.toggle('ok',S.up[0]&&S.up[1]&&S.down[0]&&S.down[1]&&!!(S.touchRef&&S.touchRef[0]&&S.touchRef[1]));if(S.raw)$('#sens').textContent='Angle sensors: '+S.raw.map((v,i)=>['L steer','L second','R steer','R second'][i]+' '+(v==null?'NO ANSWER':v.toFixed(1)+'°')).join(' · ')+(S.sensors?' · calibrated':' · not calibrated yet (save the crosses)');$('#stArms').classList.toggle('ok',!!S.armsOn);
(S.us||[]).forEach((u,i)=>{const e=$('#mu'+i),b=$('#mb'+i);if(!e)return;e.textContent=u?u+' µs':'off';b.style.display=u?'block':'none';if(u)b.style.left=Math.max(0,Math.min(100,(u-500)/20))+'%'})}
async function poll(){try{S=await get('/status');draw();
if(S.busy){note='';say(S.total&&S.current>=0?`Testing ${S.current+1} of ${S.total}`:'Moving…')}else if(S.error)say(S.error,1);else if(note)say(note,!/^(Saved|The two)/.test(note));else say(S.ready?(S.armsOn?'':'Set-up is finished. Switch the arms on.'):'Connected. Finish the set-up steps.');
all('main button').forEach(b=>{if(b!=c&&!b.classList.contains('chip')&&b.id!='csv')b.disabled=S.busy});
if(P.length&&W&&(running||S.done>R.length)){let r=[];do{r=(await get('/results?from='+R.length)).results;R.push(...r)}while(r.length==60);renderRes();marks();if(!S.busy)running=false}
kpis();curPair()}catch(e){pill('#pConn','off','Offline');say(OFFLINE,1)}setTimeout(poll,500)}
drawMap();kpis();restore().then(poll);
</script></body></html>)PAGE";
