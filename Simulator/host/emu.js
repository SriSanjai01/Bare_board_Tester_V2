// RV32IMC emulator with a web server in front: runs the real firmware code, wired to a simulated machine (world/world.js).
// node emu.js file.elf speed port      then open http://localhost:<port>/lab/
const fs=require('fs'),path=require('path'),net=require('net');const [,,file,sp='1',port='8092']=process.argv;let SPEED=+sp;let elf=fs.readFileSync(file);
const {World,ik}=require('./world/world.js');const W=new World();
const M=new ArrayBuffer(1<<26),u8=new Uint8Array(M),u16=new Uint16Array(M),i16=new Int16Array(M),i8=new Int8Array(M),i32=new Int32Array(M);
let pc=0;const x=new Int32Array(32);let vt=0,bootVt=0,count=0,done=false,cpuOn=true,boots=0;const q=[],snaps={};const pages=()=>{const o=[],d=new Float64Array(M);for(let a=0;a<u8.length;a+=65536){let e=0;for(let i=a>>3;i<(a+65536)>>3;i++)if(!Object.is(d[i],0)){e=1;break}if(e)o.push([a,u8.slice(a,a+65536)])}return o};let cur=null;let wall0=Date.now(),vt0=0;
function boot(){ // like pressing EN: memory and CPU start again, the flash and the machine stay as they are
 u8.fill(0);const phoff=elf.readUInt32LE(28),phn=elf.readUInt16LE(44);for(let i=0;i<phn;i++){const o=phoff+i*32;if(elf.readUInt32LE(o)!==1)continue;elf.copy(u8,elf.readUInt32LE(o+8),elf.readUInt32LE(o+4),elf.readUInt32LE(o+4)+elf.readUInt32LE(o+16));}
 x.fill(0);pc=elf.readUInt32LE(24);bootVt=vt;done=false;boots++;for(const r of q.splice(0))r.sock.end('HTTP/1.1 503 X\r\nContent-Length: 0\r\nConnection: close\r\n\r\n');cur=null;}
boot();
const allowed=()=>vt0+(Date.now()-wall0)*SPEED;
let lastAsk=Date.now(),working=0,asleep=false;const awake=()=>{lastAsk=Date.now();if(asleep){asleep=false;vt0=vt;wall0=Date.now()}};   // nobody asks for 4 seconds: the simulated time stands still, an idle emulator costs no computing power
const cstr=a=>{let e=a;while(u8[e])e++;return Buffer.from(u8.slice(a,e)).toString();};
// unaligned-safe access
const lw=a=>a&3?(u8[a]|u8[a+1]<<8|u8[a+2]<<16|u8[a+3]<<24):i32[a>>2],sw=(a,v)=>{if(a&3){u8[a]=v;u8[a+1]=v>>8;u8[a+2]=v>>16;u8[a+3]=v>>24}else i32[a>>2]=v},lh=a=>a&1?((u8[a]|u8[a+1]<<8)<<16>>16):i16[a>>1],sh=(a,v)=>{u8[a]=v;u8[a+1]=v>>8};
const mulhu=(a,b)=>Number(BigInt.asIntN(32,(BigInt(a>>>0)*BigInt(b>>>0))>>32n)),mulh=(a,b)=>Number(BigInt.asIntN(32,(BigInt(a)*BigInt(b))>>32n)),mulhsu=(a,b)=>Number(BigInt.asIntN(32,(BigInt(a)*BigInt(b>>>0))>>32n));
function die(m){console.log('EMU',m,'pc',pc.toString(16));process.exit(2)}
function alu(f3,a,b,alt){switch(f3){case 0:return alt?a-b|0:a+b|0;case 1:return a<<(b&31);case 2:return a<b?1:0;case 3:return(a>>>0)<(b>>>0)?1:0;case 4:return a^b;case 5:return alt?a>>(b&31):a>>>(b&31)|0;case 6:return a|b;default:return a&b}}
function run(n){ // returns true when the program waits
 for(;n>0;n--){count++;
  const h=lh(pc)&0xffff;
  if((h&3)!==3){ // compressed
   const op=h&3,f=h>>13,r=h>>7&31,r1=(h>>7&7)+8,r2=(h>>2&7)+8,imm6=((h>>12&1)<<5|h>>2&31)<<26>>26;let np=pc+2;
   if(op===0){const uw=(h>>10&7)<<3|(h>>6&1)<<2|(h>>5&1)<<6;if(f===0){const im=(h>>7&15)<<6|(h>>11&3)<<4|(h>>5&1)<<3|(h>>6&1)<<2;if(!im)die('illegal 0');x[r2]=x[2]+im}else if(f===2)x[r2]=lw(x[r1]+uw);else if(f===6)sw(x[r1]+uw,x[r2]);else die('c0 '+f)}
   else if(op===1){if(f===0){if(r)x[r]=x[r]+imm6}else if(f===1||f===5){let j=(h>>12&1)<<11|(h>>11&1)<<4|(h>>9&3)<<8|(h>>8&1)<<10|(h>>7&1)<<6|(h>>6&1)<<7|(h>>3&7)<<1|(h>>2&1)<<5;j=j<<20>>20;if(f===1)x[1]=pc+2;np=pc+j}
    else if(f===2){if(r)x[r]=imm6}else if(f===3){if(r===2){let i=(h>>12&1)<<9|(h>>6&1)<<4|(h>>5&1)<<6|(h>>3&3)<<7|(h>>2&1)<<5;x[2]+=i<<22>>22}else if(r)x[r]=imm6<<12}
    else if(f===4){const k=h>>10&3;if(k===0)x[r1]=x[r1]>>>(imm6&31);else if(k===1)x[r1]=x[r1]>>(imm6&31);else if(k===2)x[r1]&=imm6;else{const t=h>>5&3;x[r1]=t===0?x[r1]-x[r2]:t===1?x[r1]^x[r2]:t===2?x[r1]|x[r2]:x[r1]&x[r2]}}
    else{let b=(h>>12&1)<<8|(h>>10&3)<<3|(h>>5&3)<<6|(h>>3&3)<<1|(h>>2&1)<<5;b=b<<23>>23;if((x[r1]===0)===(f===6))np=pc+b}}
   else{const rs=h>>2&31;if(f===0){if(r)x[r]=x[r]<<(imm6&31)}else if(f===2){x[r]=lw(x[2]+((h>>12&1)<<5|(h>>4&7)<<2|(h>>2&3)<<6));x[0]=0}else if(f===4){if(!(h>>12&1)){if(!rs)np=x[r]&~1;else if(r)x[r]=x[rs]}else if(!rs){if(!r)die('ebreak');const t=x[r]&~1;x[1]=pc+2;np=t}else if(r)x[r]=x[r]+x[rs]}else if(f===6)sw(x[2]+((h>>9&15)<<2|(h>>7&3)<<6),x[rs]);else die('c2 '+f)}
   pc=np;continue}
  const w=lw(pc),op=w&127,rd=w>>>7&31,f3=w>>>12&7,a=x[w>>>15&31],b=x[w>>>20&31],im=w>>20;let np=pc+4;
  switch(op){
   case 0x13:x[rd]=f3===0?a+im:alu(f3,a,im,f3===5&&w>>>30&1);break;
   case 0x33:if(w>>>25===1){switch(f3){case 0:x[rd]=Math.imul(a,b);break;case 1:x[rd]=mulh(a,b);break;case 2:x[rd]=mulhsu(a,b);break;case 3:x[rd]=mulhu(a,b);break;case 4:x[rd]=b===0?-1:a/b|0;break;case 5:x[rd]=b===0?-1:(a>>>0)/(b>>>0)|0;break;case 6:x[rd]=b===0?a:a%b;break;case 7:x[rd]=b===0?a:(a>>>0)%(b>>>0)}}else x[rd]=alu(f3,a,b,w>>>30&1);break;
   case 3:{const p=a+im;x[rd]=f3===2?lw(p):f3===0?i8[p]:f3===4?u8[p]:f3===1?lh(p):lh(p)&0xffff;break}
   case 0x23:{const p=a+((w>>25)<<5|rd);if(f3===2)sw(p,b);else if(f3===0)u8[p]=b;else sh(p,b);break}
   case 0x63:{const t=f3===0?a===b:f3===1?a!==b:f3===4?a<b:f3===5?a>=b:f3===6?(a>>>0)<(b>>>0):(a>>>0)>=(b>>>0);if(t)np=pc+((w>>31)<<12|(w>>>7&1)<<11|(w>>>25&63)<<5|(w>>>8&15)<<1);break}
   case 0x37:x[rd]=w&0xfffff000;break;case 0x17:x[rd]=pc+(w&0xfffff000);break;
   case 0x6f:x[rd]=pc+4;np=pc+((w>>31)<<20|(w>>>12&255)<<12|(w>>>20&1)<<11|(w>>>21&1023)<<1);break;
   case 0x67:np=a+im&~1;x[rd]=pc+4;break;
   case 0x0f:break;
   case 0x2f:{const k=w>>>27,v=lw(a);if(k===2)x[rd]=v;else if(k===3){sw(a,b);x[rd]=0}else{x[rd]=v;sw(a,k===0?v+b:k===1?b:k===4?v^b:k===8?v|b:k===12?v&b:die('amo'))}break}
   case 0x73:if(f3===0){pc=np;x[0]=0;if(sys())return true;continue}x[rd]=0;break;
   default:die('op '+op.toString(16)+' '+(w>>>0).toString(16))}
  x[0]=0;pc=np}
 return false}
function sys(){switch(x[17]){
 case 1:x[10]=vt-bootVt;return false;
 case 2:if(!q.length){x[10]=0;return false}cur=q.shift();u8.set(cur.raw,x[10]);x[10]=cur.raw.length;return false;
 case 3:if(cur)cur.sock.end(Buffer.from(u8.slice(x[10],x[10]+x[11])));cur=null;return false;
 case 4:vt+=Math.max(0,x[10]);W.step(vt);return true;
 case 5:done=true;return true;
 case 6:fs.writeSync(1,Buffer.from(u8.slice(x[10],x[10]+x[11])));x[10]=x[11];return false;
 case 10:W.step(vt);W.attach(x[10]);return false;
 case 11:W.step(vt);W.write(x[10],x[11]>>>0);return false;
 case 12:W.step(vt);W.detach(x[10]);return false;
 case 13:W.step(vt);W.digitalWrite(x[10],x[11]);return false;
 case 14:W.step(vt);x[10]=W.digitalRead(x[10]);return false;
 case 17:{W.step(vt);x[10]=W.i2cWrite(x[10],Array.from(u8.slice(x[11],x[11]+x[12])));return false}
 case 18:{W.step(vt);const r=W.i2cRead(x[10],x[12]);if(!r){x[10]=0;return false}u8.set(r,x[11]);x[10]=r.length;return false}
 case 15:W.flash[cstr(x[10])]=Buffer.from(u8.slice(x[11],x[11]+x[12]));return false;
 case 16:{const v=W.flash[cstr(x[10])];if(!v){x[10]=-1;return false}if(x[12]>0)u8.set(v.subarray(0,Math.min(v.length,x[12])),x[11]);x[10]=v.length;return false}
 default:die('ecall '+x[17])}}

// ---- one whole experiment in one request: put the machine back, send a command, wait until the firmware is done, tell everything ----
const ask=(m,u,b='')=>new Promise(ok=>q.push({raw:Buffer.from(`${m} ${u} HTTP/1.1\r\nHost: x\r\nX-V2: 1\r\nContent-Length: ${Buffer.byteLength(b)}\r\n\r\n${b}`),sock:{end(d){const t=d.toString(),i=t.indexOf('\r\n\r\n');try{ok(JSON.parse(t.slice(i+4)))}catch{ok({raw:t.slice(0,200)})}}}}));
const later=ms=>new Promise(ok=>{const t=vt+ms,f=()=>vt>=t?ok():setImmediate(f);f()});
async function combo(o){
 if(o.back!==undefined){const r=ours('POST','/world/back',new URLSearchParams({n:o.back}),'');if(r.error)return r}
 const quiet=async max=>{const t=vt+max;for(;;){const s=await ask('GET','/status');if(s.busy===false)return s;if(vt>t)return{stuck:true};await later(15)}};
 const w0=W.state(),s0=await ask('GET','/status'),e0=W.events.length,r=await ask('POST','/cmd',o.body);let s;
 for(let i=0;i<(o.keep||0);i++)await ask('POST','/cmd','{"do":"keep"}');
 if(o.off){await later(o.off);await ask('POST','/cmd','{"do":"off"}')}
 s=await quiet(o.max||400000);return{r,s0,s,w0,w:W.state(),ev:W.events.slice(e0)}}
// ---- the simulated machine's own requests (not seen by the firmware) ----
function power(on){if(!on){cpuOn=false;for(const m of W.m)W.detach(m.pin);W.drive=0;}else{boot();cpuOn=true;}}
function ours(m,u,qs,body){
 const j=()=>body?JSON.parse(body):{};
 if(u==='/world')return W.state(qs.has('draw'));
 if(u==='/world/events')return W.events.slice(+qs.get('from')||0);
 if(u==='/world/measures')return W.measures.slice(+qs.get('from')||0);
 if(u==='/world/reset'){const o=j();const fl=W.flash;W.reset(o);W.flash=o.flash==='clear'?{}:o.flash&&typeof o.flash==='object'?Object.fromEntries(Object.entries(o.flash).map(([k,v])=>[k,Buffer.from(v,'base64')])):fl;W.t=vt;W.lastCheck=-1e9;power(true);return{ok:true,boots}}
 if(u==='/world/board'){W.setBoard(j());return{ok:true}}
 if(u==='/world/fault'){W.fault(j());return{ok:true}}
 if(u==='/world/flash')return Object.fromEntries(Object.entries(W.flash).map(([k,v])=>[k,v.toString('base64')]));
 if(u==='/world/elf'){elf=fs.readFileSync(path.resolve(qs.get('f')||file));for(const k in snaps)delete snaps[k];power(true);return{ok:true,size:elf.length}}   // other firmware, as if it was flashed
 if(u==='/world/power'){power(!!j().on);return{ok:true,boots}}
 if(u==='/world/silent'){q.push({raw:Buffer.from('SILENT'),sock:{end(){}}});return{ok:true}}   // somebody connects and says nothing
 if(u==='/world/speed'){vt0=vt;wall0=Date.now();SPEED=+j().speed||1;return{ok:true}}
 if(u==='/world/hand'){const o=j();if(W.m[o.arm*2].on||W.m[o.arm*2+1].on)return{error:'the motors hold it'};const a=ik(o.tip,W.geo[o.arm]);for(const n of[0,1]){W.m[o.arm*2+n].horn=W.m[o.arm*2+n].out=a[n];}W.calc();return{ok:true}}
 if(u==='/world/lifthand'){const o=j(),mm=W.m[4+o.side];if(mm.on)return{error:'the motor holds it'};mm.horn=mm.out=W.touchAt[o.side]-o.h/(8/57.2958);W.calc();return{ok:true}}
 if(u==='/world/snap'){if(cur)return{error:'busy answering'};const w={};for(const[k,v]of Object.entries(W))if(typeof v!=='function')w[k]=v;snaps[qs.get('n')||'0']={u8:pages(),x:x.slice(),pc,vt,bootVt,cpuOn,w:structuredClone(w)};return{ok:true}}
 if(u==='/world/back'){const s=snaps[qs.get('n')||'0'];if(!s)return{error:'no such snapshot'};for(const r of q.splice(0))r.sock.end('HTTP/1.1 503 X\r\nContent-Length: 0\r\nConnection: close\r\n\r\n');cur=null;u8.fill(0);for(const[a,d]of s.u8)u8.set(d,a);x.set(s.x);pc=s.pc;const d=vt-s.vt;vt=s.vt;bootVt=s.bootVt;cpuOn=s.cpuOn;done=false;Object.assign(W,structuredClone(s.w));for(const[k,v]of Object.entries(W.flash))W.flash[k]=Buffer.from(v);vt0=vt;wall0=Date.now();return{ok:true}}
 if(u==='/world/info')return{vt,ms:vt-bootVt,boots,cpuOn,speed:SPEED,instructions:count};
 return null}
const TYPES={'.mjs':'text/javascript; charset=utf-8','.html':'text/html; charset=utf-8','.js':'text/javascript; charset=utf-8','.json':'application/json','.css':'text/css'};
function answer(sock,code,type,data){const b=Buffer.isBuffer(data)?data:Buffer.from(data);sock.end(Buffer.concat([Buffer.from(`HTTP/1.1 ${code} X\r\nContent-Type: ${type}\r\nCache-Control: no-store\r\nContent-Length: ${b.length}\r\nConnection: close\r\n\r\n`),b]));}
function handle(d,e,h,s){
 const [meth,url]=h.split(' '),U=new URL(url,'http://x');
 if(U.pathname==='/lab'||U.pathname.startsWith('/lab/')){let f=U.pathname.slice(5)||'index.html';f=path.join(__dirname,'world','site',path.normalize(f).replace(/^(\.\.[\/\\])+/,''));fs.readFile(f,(err,b)=>err?answer(s,404,'text/plain','not found'):answer(s,200,TYPES[path.extname(f)]||'application/octet-stream',b));return}
 if(U.pathname==='/world/combo'){working++;combo(JSON.parse(d.slice(e+4).toString())).finally(()=>{working--;awake()}).then(r=>answer(s,200,'application/json',JSON.stringify(r)),er=>answer(s,200,'application/json',JSON.stringify({error:String(er)})));return}
 if(U.pathname.startsWith('/world')){let r;try{r=ours(meth,U.pathname,U.searchParams,d.slice(e+4).toString())}catch(er){r={error:String(er)}}if(r===null)answer(s,404,'text/plain','no');else answer(s,200,'application/json',JSON.stringify(r));return}
 if(!cpuOn){answer(s,503,'application/json','{"error":"no power"}');return}
 q.push({raw:d,sock:s})}
if(+port)net.createServer(s=>{let d=Buffer.alloc(0);s.on('error',()=>{});
 // one connection carries many requests: a test asks many times a second, and Windows runs out of ports otherwise
 const back=keep=>({end(b){b=Buffer.isBuffer(b)?b:Buffer.from(b||'');if(s.destroyed)return;if(!keep){s.end(b);return}const i=b.indexOf('Connection: close');s.write(i>=0&&i<600?Buffer.concat([b.slice(0,i),Buffer.from('Connection: keep-alive'),b.slice(i+17)]):b)}});
 const take=()=>{for(;;){const e=d.indexOf('\r\n\r\n');if(e<0)return;const h=d.slice(0,e).toString(),m=/content-length: *(\d+)/i.exec(h),n=e+4+(m?+m[1]:0);if(d.length<n)return;const one=d.slice(0,n);d=d.slice(n);awake();handle(one,e,h,back(/HTTP\/1\.1/.test(h)&&!/connection: *close/i.test(h)))}};
 s.on('data',c=>{d=Buffer.concat([d,c]);take()})}).listen(+port,'127.0.0.1');
(function loop(){const t=Date.now();if(+port&&!working&&!q.length&&!cur&&t-lastAsk>4000){asleep=true;setTimeout(loop,60);return}
 if(!cpuOn){vt=Math.max(vt,Math.floor(allowed()));W.step(vt);setTimeout(loop,5);return}
 while(!done&&Date.now()-t<15){if(vt>allowed()+2)break;run(2e6)}if(done)process.exit(0);vt>allowed()+2?setTimeout(loop,1):setImmediate(loop)})();
