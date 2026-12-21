// The control page, served by the ESP32 itself.
#pragma once
const char PAGE[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Board Tester V2</title>
<style>
:root{--ink:#17252b;--soft:#5b6b72;--line:#d5dde0;--bg:#f3f6f7;--card:#fff;--go:#0b6b57;--warn:#a65a00;--bad:#b3261e}
*{box-sizing:border-box}body{margin:0;font:16px/1.5 system-ui,sans-serif;color:var(--ink);background:var(--bg)}
header{position:sticky;top:0;z-index:2;background:var(--card);border-bottom:1px solid var(--line)}
header>div,main{max-width:900px;margin:auto;padding:12px 16px}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}.grow{flex:1;min-width:180px}
h1{font-size:18px;margin:0}header .grow{min-width:0}header button{padding:8px 12px}h2{font-size:17px;margin:0 0 4px}p{margin:4px 0 10px;max-width:68ch}
section{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:16px;margin:14px 0}
button{font:inherit;min-height:44px;padding:8px 14px;border:1px solid var(--line);border-radius:8px;background:#fff;color:var(--ink);cursor:pointer;touch-action:manipulation}
button:focus-visible,input:focus-visible,textarea:focus-visible,select:focus-visible{outline:3px solid #7fb8ab;outline-offset:1px}
button:disabled{opacity:.45;cursor:default}.go{background:var(--go);border-color:var(--go);color:#fff}.bad{background:var(--bad);border-color:var(--bad);color:#fff}
input,select,textarea{font:inherit;padding:9px;border:1px solid #9fb0b6;border-radius:8px;background:#fff;color:var(--ink)}input[type=number]{width:92px}
textarea{width:100%;height:130px;font-family:ui-monospace,monospace;font-size:14px}
.two{display:grid;grid-template-columns:repeat(auto-fit,minmax(270px,1fr));gap:16px}.soft{color:var(--soft);font-size:14px}.warn{color:var(--warn);font-weight:600}
#msg{min-height:24px}.err{color:var(--bad);font-weight:600}table{border-collapse:collapse;width:100%}td,th{text-align:left;padding:6px 8px;border-bottom:1px solid var(--line)}
.PASS{color:var(--go);font-weight:600}.FAIL{color:var(--bad);font-weight:600}.SKIPPED{color:var(--warn);font-weight:600}summary{cursor:pointer;min-height:32px;font-weight:600}
.pad{display:grid;grid-template-columns:repeat(3,56px);gap:6px}.pad button{padding:0}
</style></head><body>
<header><div><div class="row"><h1 class="grow">Board Tester V2</h1>
<button class="bad" data-do="stop">Stop</button><button class="bad" data-do="off">Motors off</button></div>
<div id="msg" role="status">Connecting…</div></div></header>
<main>
<section><h2>1. Fit the parts (first time only)</h2>
<p>Choose a motor and press Centre. It turns to its middle and all other motors switch off. Then push the part onto it in the position shown.</p>
<p class="warn">Keep the part off the motor until it has stopped turning.</p>
<div class="row"><select id="motor" aria-label="Motor"></select><button id="centre">Centre this motor</button></div>
<p id="fit" class="soft"></p></section>

<section><h2>2. Clamp</h2>
<p>Square, rectangular or round boards. Four pads, one on each side. The front and back pads close first and push the board to the middle, then the two side pads. Opening makes the pads jump the first time. Hold Close until all four pads touch the board, then let go.</p>
<div class="row"><label>Width <input id="bw" type="number" min="60" max="160" value="150"> mm</label><label>Depth <input id="bh" type="number" min="60" max="160" value="100"> mm</label>
<button id="open">Open</button><button id="close">Hold to close</button><span id="clamp" class="soft"></span></div>
<p class="soft">Width: left to right, depth: front to back, as the board lies. Round board: its diameter both times. Each way 60 to 99 mm: small pads, 100 to 160 mm: large pads.</p>
<details><summary>Pads wrong?</summary><p class="soft">Press Motors off first.</p><div class="row"><button data-do="clampdir">They move the wrong way</button></div>
<div class="row"><button data-do="trim" data-pad="0" data-x="0.5">Left pad 0.5 mm out</button><button data-do="trim" data-pad="0" data-x="-0.5">0.5 mm in</button><button data-do="trim" data-pad="1" data-x="0.5">Right pad 0.5 mm out</button><button data-do="trim" data-pad="1" data-x="-0.5">0.5 mm in</button><button data-do="trim" data-pad="2" data-x="0.5">Front pad 0.5 mm out</button><button data-do="trim" data-pad="2" data-x="-0.5">0.5 mm in</button><button data-do="trim" data-pad="3" data-x="0.5">Back pad 0.5 mm out</button><button data-do="trim" data-pad="3" data-x="-0.5">0.5 mm in</button></div></details></section>

<section><h2>3. Probe heights</h2>
<p>Up: the tip is about 10 mm above the board. Down: the tip touches and its spring is pressed about 2 mm. The first press switches the motor on and it may jump.</p>
<div class="two" id="lifts"></div></section>

<section><h2>4. Arms</h2>
<p class="warn">Before switching on, push both arms by hand until each tip is above its cross 1. They jump if they are somewhere else.</p>
<div class="row"><button class="go" data-do="armson">Arms are in place, switch on</button><button data-do="park">Park the arms</button></div></section>

<section><h2>5. Calibrate with the cross sheet</h2>
<p>Put the printed cross sheet in the clamp. Go to a cross, move the tip exactly above it with the arrows, then save. Start with cross 1.</p>
<div class="row"><label>Arm <select id="arm"><option value="0">Left arm</option><option value="1">Right arm</option></select></label>
<label>Step <select id="step"><option>0.5</option><option>1</option><option selected>2</option><option>5</option></select> mm</label></div>
<div class="row" id="crosses" style="margin:10px 0"></div>
<div class="row"><div class="pad"><span></span><button data-jog="0,1" aria-label="Away from you">▲</button><span></span><button data-jog="-1,0" aria-label="Left">◀</button><span></span><button data-jog="1,0" aria-label="Right">▶</button><span></span><button data-jog="0,-1" aria-label="Towards you">▼</button><span></span></div>
<button class="go" id="savecross">Save cross 1</button></div>
<p id="fitmsg" class="soft"></p>
<details><summary>Arms wrong?</summary><p class="soft">Press Motors off first. Both buttons delete saved crosses.</p><div class="row"><button data-do="armdir">Arms move the wrong way</button><button id="clearcross">Delete this arm's crosses</button></div></details></section>

<section><h2>6. Test a board</h2>
<p>Choose the KiCad file of the board (.kicad_pcb). The pads and nets are read from it and the tests are made for you.</p>
<div class="row"><input type="file" id="file" accept=".kicad_pcb" aria-label="KiCad board file"></div>
<div class="row" style="margin:10px 0"><label>Side up <select id="side"><option value="0">Top</option><option value="1">Bottom</option></select></label>
<label>Position <select id="turn"><option value="0">As drawn</option><option value="1">Turned a quarter turn left</option></select></label>
<label>Short tests <select id="all"><option value="1">All nets (complete)</option><option value="0">Only nets closer than 10 mm (faster)</option></select></label></div>
<div class="two"><div id="plan" class="soft">No board yet.</div><svg id="map" viewBox="0 0 100 100" style="width:100%;max-width:260px" hidden role="img" aria-label="Pads of the board"></svg></div>
<div class="row" style="margin-top:10px"><button class="go" id="run">Start test</button><button id="over">Only move above the first pair</button><button data-do="probes" data-n="1">Probes down</button><button data-do="probes" data-n="0">Probes up</button><button id="touch">Connected now?</button></div>
<details><summary>Type tests by hand</summary><p class="soft">One test per line: name, x1, y1, x2, y2, connected or isolated. Millimetres from the front left corner of the board. The board size is the one in step 2.</p>
<textarea id="list" aria-label="Test list" placeholder="T1, 40, 40, 110, 110, connected"></textarea><button id="typed">Use these tests</button></details>
<p id="sum" class="soft"></p><label id="onlybad" hidden><input type="checkbox" id="bad" checked> Show only problems</label>
<table id="res" hidden><thead><tr><th>Pads</th><th>Net</th><th>Result</th></tr></thead><tbody></tbody></table></section>
</main>
<script src="/board.js"></script>
<script>
const $=s=>document.querySelector(s),all=s=>document.querySelectorAll(s);let S={},cross=0,shown=0,note='',running=false;
const M=[['Left arm, front motor (GPIO16)','Fit the crank as close as the teeth allow: point it straight towards you.'],['Left arm, back motor (GPIO17)','Fit the crank as close as the teeth allow: point it at the base, then turn it about 30° away from you.'],['Right arm, back motor (GPIO18)','Fit the crank as close as the teeth allow: point it straight away from you.'],['Right arm, front motor (GPIO19)','Fit the crank as close as the teeth allow: point it at the base, then turn it about 30° towards you.'],
['Left probe up/down (GPIO21)','Push the slider to the middle of its travel, about 6 mm below the top, then fit the gear.'],['Right probe up/down (GPIO22)','Push the slider to the middle of its travel, about 6 mm below the top, then fit the gear.'],
['Clamp, left pad (GPIO25)','Fit the gear with the pad where a board 133 mm wide would touch it (large pads), or 93 mm (small pads).'],['Clamp, right pad (GPIO26)','Fit the gear with the pad where a board 133 mm wide would touch it (large pads), or 93 mm (small pads).'],
['Clamp, front pad (GPIO27)','Fit the gear with the pad where a board 133 mm deep would touch it (large pads), or 93 mm (small pads).'],['Clamp, back pad (GPIO13)','Fit the gear with the pad where a board 133 mm deep would touch it (large pads), or 93 mm (small pads).']];
function say(t,e){const m=$('#msg');m.textContent=t;m.className=e?'err':''}
async function get(p){const r=await fetch(p,{signal:AbortSignal.timeout(4000)});return r.json()}
async function cmd(o){try{const r=await fetch('/cmd',{method:'POST',headers:{'X-V2':'1','Content-Type':'application/json'},body:JSON.stringify(o),signal:AbortSignal.timeout(4000)}),d=await r.json();note=d.error||'';if(note)say(note,1);return d}catch(e){note='';say('No answer from the tester. Is this device on the V2-Tester Wi-Fi?',1);return{error:'lost'}}}
M.forEach((m,i)=>$('#motor').add(new Option(m[0],i)));const showFit=()=>$('#fit').textContent=M[$('#motor').value][1];$('#motor').onchange=showFit;showFit();
$('#centre').onclick=()=>cmd({do:'centre',n:+$('#motor').value});
['Left probe','Right probe'].forEach((n,k)=>{const d=document.createElement('div');d.innerHTML=`<strong>${n}</strong> <span class="soft" id="h${k}"></span><div class="row" style="margin-top:6px">`+[-5,-1,1,5].map(x=>`<button data-do="lift" data-side="${k}" data-x="${x}" aria-label="${n} ${x} degrees">${x>0?'+':'−'}${Math.abs(x)}°</button>`).join('')+`<button data-do="saveup" data-side="${k}">Save as up</button><button data-do="savedown" data-side="${k}">Save as down</button></div>`;$('#lifts').append(d)});
for(let i=0;i<5;i++){const b=document.createElement('button');b.onclick=()=>{cross=i;draw();cmd({do:'cross',side:+$('#arm').value,n:i})};$('#crosses').append(b)}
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
let text='',P=[],N=[],C=[0,0,0];
const plan=t=>$('#plan').textContent=t;
async function load(w,h,tests,extra){const nets=new Map();P.forEach(p=>{if(!nets.has(p.net))nets.set(p.net,nets.size)});const turn=tests?0:+$('#turn').value;
const o={do:'load',w,h,turn,all:+$('#all').value,pads:P.map(p=>[+p.x.toFixed(2),+p.y.toFixed(2),nets.get(p.net)])};if(tests)o.tests=tests;const d=await cmd(o);if(d.error){plan(d.error);return}
$('#bw').value=turn?h:w;$('#bh').value=turn?w:h;shown=0;C=[0,0,0];$('#res tbody').textContent='';$('#res').hidden=$('#onlybad').hidden=true;$('#sum').textContent='';map(w,h,turn);
const left=d.opensLeft+d.shortsLeft;plan(`Board ${w} x ${h} mm, ${P.length} pads, ${nets.size} nets. Open tests: ${d.opens}. Short tests: ${d.shorts}. About ${Math.max(1,Math.round((d.opens+d.shorts)*SEC/60))} min.`+(extra||'')+(left?` Not reachable ${turn?'in either position':'like this'}: ${d.opensLeft} open and ${d.shortsLeft} short tests.`+(turn?' Check these with a multimeter.':' Afterwards turn the board a quarter turn to the left, choose that position and test again.'):tests?'':o.all?' Every net and every two nets are covered.':'')+(tests||o.all?'':' Shorts between nets further apart are NOT tested.'))}
const SEC=4.5;
function map(w,h,turn){const m=$('#map');m.hidden=false;const W=turn?h:w,H=turn?w:h,c=Math.min(W,H)/2;m.setAttribute('viewBox',`-2 -2 ${W+4} ${H+4}`);const xy=p=>turn?[h-p.y,w-p.x]:[p.x,h-p.y];
m.innerHTML=`<rect width="${W}" height="${H}" fill="#e6efec" stroke="#5b6b72" stroke-width=".6"/><path d="M${W/2-c} ${H/2-c}L${W/2+c} ${H/2+c}" stroke="#5b6b72" stroke-width=".5" stroke-dasharray="3 3"/>`+P.map(p=>{const[x,y]=xy(p);return`<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="${Math.max(W,H)/75}" fill="#0b6b57"/>`}).join('')}
async function read(){if(!text)return;try{const b=readBoard(text,$('#side').value=='1');P=b.pads;await load(b.w,b.h,null,b.other?` ${b.other} pads are on the other side and need their own test.`:'')}catch(e){P=[];$('#map').hidden=true;plan(e.message)}}
$('#file').onchange=async e=>{const f=e.target.files[0];if(f){text=await f.text();read()}};for(const i of['#side','#turn','#all'])$(i).onchange=read;
$('#typed').onclick=()=>{const t=[];P=[];for(const l of $('#list').value.split('\n')){if(!l.trim())continue;const p=l.split(',').map(s=>s.trim()),n=p.slice(1,5).map(Number);if(p.length!=6||p.slice(1,5).some(s=>s==='')||n.some(isNaN)||!/^(connected|isolated)$/i.test(p[5])){say('Cannot read this line: '+l,1);return}const i=P.length;P.push({name:p[0]+' first',net:p[0]+'a',x:n[0],y:n[1]},{name:p[0]+' second',net:p[0]+'b',x:n[2],y:n[3]});t.push([i,i+1,/^c/i.test(p[5])?1:0])}if(!t.length)return say('Type at least one test',1);text='';load(+$('#bw').value,+$('#bh').value,t)};
$('#run').onclick=async()=>{const d=await cmd({do:'test'});if(d.ok){shown=0;C=[0,0,0];$('#res tbody').textContent='';$('#res').hidden=$('#onlybad').hidden=false;running=true}};
$('#over').onclick=()=>cmd({do:'over',n:0});
$('#bad').onchange=()=>all('#res .PASS').forEach(c=>c.parentNode.hidden=$('#bad').checked);
$('#touch').onclick=async()=>{const d=await cmd({do:'touch'});if(!d.error){note=d.connected?'The two tips are connected':'The two tips are not connected';say(note)}};
function draw(){const a=+$('#arm').value;if(!S.cross)return;[...$('#crosses').children].forEach((b,i)=>{b.textContent=(S.cross[a][i]?'✓ ':'')+'Cross '+(i+1);b.style.borderColor=i==cross?'var(--go)':''});
$('#savecross').textContent='Save cross '+(cross+1);const n=S.cross[a].filter(x=>x).length;
$('#fitmsg').textContent=S.calibrated[a]?`This arm is calibrated. Worst miss: ${S.fit[a].toFixed(1)}°, about ${(S.fit[a]*2.6).toFixed(1)} mm at the tip.`:n==5?`The crosses do not fit together well (${S.fit[a].toFixed(1)}°). Go through them again.`:`${n} of 5 crosses saved.`;
[0,1].forEach(k=>$('#h'+k).textContent=(S.liftOn[k]?'on':'off')+', up '+(S.up[k]?'saved':'not saved')+', down '+(S.down[k]?'saved':'not saved'));$('#clamp').textContent='Clamp: '+S.clamp}
async function poll(){try{S=await get('/status');draw();
if(S.busy){note='';say(S.total&&S.current>=0?`Testing ${S.current+1} of ${S.total}`:'Moving…')}else if(S.error)say(S.error,1);else if(note)say(note,!/^(Saved|The two)/.test(note));else say(S.ready?(S.armsOn?'Ready to test':'Set-up is finished. Switch the arms on.'):'Connected. Finish the set-up steps.');
all('main button').forEach(b=>{if(b!=c)b.disabled=S.busy});
if(P.length&&(running||S.done>shown)){let r;do{r=(await get('/results?from='+shown)).results;for(const[a,b,want,is,res,why]of r){C[res-1]++;shown++;const tr=$('#res tbody').insertRow(),p=P[a],q=P[b];
for(const v of[p.name+' – '+q.name,p.net==q.net?p.net:p.net+' / '+q.net,res==1?(want?'Connected, good':'Separate, good'):res==2?(want?'OPEN':'SHORT'):'Skipped: '+why])tr.insertCell().textContent=v;tr.cells[2].className=['','PASS','FAIL','SKIPPED'][res];tr.hidden=res==1&&$('#bad').checked;
if(res==2)for(const i of[a,b])$('#map').children[2+i]?.setAttribute('fill','#b3261e')}}while(r.length==60);
$('#sum').textContent=`${shown} of ${S.total} done: ${C[0]} good, ${C[1]} open or short, ${C[2]} skipped`;if(!S.busy)running=false}
}catch(e){say('No answer from the tester. Is this device on the V2-Tester Wi-Fi?',1)}setTimeout(poll,500)}
poll();
</script></body></html>)PAGE";
