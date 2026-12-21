import atexit,http.client,json,time,math,sys,random,subprocess
P=8093; sp=float(sys.argv[1]) if len(sys.argv)>1 else 8; random.seed(int(sys.argv[2]) if len(sys.argv)>2 else 3); P+=random.randint(1,500)
import os; em=subprocess.Popen(['node','emu.js',os.environ.get('ELF','sim.elf'),str(sp),str(P)],stdout=subprocess.PIPE); atexit.register(em.kill); time.sleep(1)
def rq(m,p,b=None,h=None):
    c=http.client.HTTPConnection('127.0.0.1',P,timeout=20); c.request(m,p,b,h or {}); r=c.getresponse(); d=r.read(); c.close(); return r.status,d
def cmd(**o): return json.loads(rq('POST','/cmd',json.dumps(o),{'X-V2':'1'})[1])
st=lambda:json.loads(rq('GET','/status')[1]); sim=lambda:json.loads(rq('GET','/sim')[1]); trace=lambda:[list(map(float,l.split(','))) for l in rq('GET','/trace')[1].decode().split()]
def idle(t=30):
    e=time.time()+t
    while time.time()<e:
        s=st()
        if not s['busy']: return s
        time.sleep(.02)
    raise SystemExit('never idle')
bad=0
def ok(n,c,x=''):
    global bad; bad+=not c; print('ok  ' if c else 'FAIL',n,x,flush=True)
def do(**o):
    r=cmd(**o); assert r.get('ok'),(o,r); return idle()
# the "real" machine: cranks fitted a few degrees wrong, motors with a slightly different scale
REF=(-93.0,31.6); OFF=[random.uniform(-7.2,7.2) for _ in range(4)]; GAIN=[random.uniform(10.4,11.8) for _ in range(4)]
def meet(p,r,q,s,side):
    dx,dy=q[0]-p[0],q[1]-p[1]; d=math.hypot(dx,dy); a=(r*r-s*s+d*d)/(2*d); h=side*math.sqrt(r*r-a*a); return p[0]+(a*dx-h*dy)/d,p[1]+(a*dy+h*dx)/d
def tip(arm,u):  # forward: pulses -> tip in the arm's own view
    a=[math.radians(REF[m]+OFF[arm*2+m]+(u[m]-1500)/GAIN[arm*2+m]) for m in (0,1)]
    e=(-246+120*math.cos(a[0]),-54+120*math.sin(a[0])); f=(-246+120*math.cos(a[1]),54+120*math.sin(a[1])); m=meet(e,196,f,196,1)
    if m[0]<e[0]: m=meet(e,196,f,196,-1)
    k=244/196; return e[0]+(m[0]-e[0])*k,e[1]+(m[1]-e[1])*k
real=lambda u:(tip(0,u[:2]),tuple(-v for v in tip(1,u[2:4])))
s=st(); ok('no motor signal at start',sum(sim()['on'])==0); ok('not ready at start',not s['ready'])
ok('other web pages are refused','error' in json.loads(rq('POST','/cmd','{"do":"centre","n":0}')[1]))
for c in (dict(do='park'),dict(do='armson'),dict(do='jog',x=1),dict(do='probes',n=1),dict(do='test'),dict(do='load',w=150,h=150,pads=[]),dict(do='load',w=150,h=150,pads=[[1,2]]),dict(do='load',w=40,h=40,pads=[[1,2,0],[3,4,0]]),dict(do='close',w=100,h=100),dict(do='over',w=150,h=150),dict(do='savecross'),dict(do='centre',n=12),dict(do='lift',x=50),dict(do='open',w=300,h=300),dict(do='jog',side=5)): ok('refused before set-up: '+str(c),'error' in cmd(**c) and sum(sim()['on'])==0)
ok('broken message refused',rq('POST','/cmd','{"do":',{'X-V2':'1'})[0]==409)
do(do='centre',n=2); ok('centre switches on one motor',sim()['on']==[0,0,1,0,0,0,0,0,0,0]); do(do='centre',n=6); ok('and the others off',sim()['on']==[0,0,0,0,0,0,1,0,0,0]); cmd(do='off')
for k in (0,1):
    do(do='lift',side=k,x=1)
    for _ in range(6): do(do='lift',side=k,x=-5)
    assert cmd(do='saveup',side=k)['ok']
    for _ in range(14): do(do='lift',side=k,x=5)
    assert cmd(do='savedown',side=k)['ok']; 
    for _ in range(14): do(do='lift',side=k,x=-5)
do(do='armson'); ok('arms on',st()['armsOn'])
CR=[(-45,-45),(-70,-70),(-70,40),(40,-70),(-20,-20)]; jogs=0
us=lambda:st()['us']
for k in (0,1):
    ok('cross 2 refused before cross 1','error' in cmd(do='cross',side=k,n=1))
    for i,c in enumerate(CR):
        do(do='cross',side=k,n=i); first=None
        for _ in range(60):
            t=tip(k,us()[k*2:k*2+2]); d=(c[0]-t[0],c[1]-t[1]); first=first or math.hypot(*d)
            if math.hypot(*d)<.5: break
            g=-1 if k else 1; s_=.8; q=lambda v:max(-5,min(5,round(v*s_*2)/2 or (.5 if v>.25 else -.5 if v<-.25 else 0))); jogs+=1
            r=cmd(do='jog',side=k,x=g*q(d[0]),y=g*q(d[1])); assert r.get('ok'),(r,k,i,d,st()['tip']); s=idle(); assert 'error' not in s,(s['error'],k,i,d)
        r=cmd(do='savecross',side=k,n=i); ok(f'arm {k} cross {i+1} saved','ok' in r,f'first miss {first:.1f} mm, fit {st()["fit"][k]:.2f} deg {r.get("error","")}')
s=idle(); ok('calibrated and ready',s['ready'],str(s['fit']))
do(do='open',w=150,h=100); cmd(do='close',w=150,h=100); cmd(do='keep'); time.sleep(.3/sp)
cmd(do='release'); s=idle(); ok('let go early: only the front and back pads are in, clamp half closed',s['clamp']=='half closed',s['clamp'])
r=cmd(do='load',w=150,h=100,pads=[[10,10,0],[20,20,0]]); ok('test refused while half closed','error' in cmd(do='test'))
do(do='open',w=150,h=150); cmd(do='close',w=150,h=150)
for _ in range(8): cmd(do='keep'); time.sleep(.3/sp)
cmd(do='release'); s=idle(); ok('clamp closed by letting go',s['clamp']=='closed',s['clamp'])
do(do='park'); trace(); T=[]
def pt(h):
    while 1:
        x,y=random.uniform(2,148),random.uniform(2,148)
        if (x+y-150)*h>0: return round(x,1),round(y,1)
for i in range(16): a,b=pt(-1),pt(1); a,b=(b,a) if i%3==0 else (a,b); T.append(dict(id=f'R{i}',x1=a[0],y1=a[1],x2=b[0],y2=b[1],expect='connected'))
for i in range(8):   # pads close to the diagonal
    q=random.uniform(-60,60); d=random.uniform(4.5,7); e=random.uniform(4.5,7); z=random.choice((-1,1))*random.uniform(20,26); T.append(dict(id=f'N{i}',x1=75+q-d*.71,y1=75-q-d*.71,x2=75+q+e*.71+z*.71,y2=75-q+e*.71-z*.71,expect='connected'))
T+=[dict(id='same half',x1=20,y1=20,x2=40,y2=40,expect='connected'),dict(id='close',x1=74,y1=74,x2=76,y2=76,expect='connected'),dict(id='iso',x1=30,y1=30,x2=120,y2=120,expect='isolated')]
L=dict(do='load',w=150,h=150,pads=[q for i,t in enumerate(T) for q in ([t['x1'],t['y1'],2*i],[t['x2'],t['y2'],2*i+1])],tests=[[2*i,2*i+1,int(t['expect']=='connected')] for i,t in enumerate(T)]); rq('GET','/fault?v=1')
r=cmd(**L); assert r.get('ok'),r
r=cmd(do='test'); ok('test started','ok' in r,r.get('error','')); s=idle(50); R=json.loads(rq('GET','/results?from=0')[1])['results']
ok('all tests reported',len(R)==len(T) and 'error' not in s,s.get('error','')); from collections import Counter; R=[dict(status=['','PASS','FAIL','SKIPPED'][x[4]],**({'reason':x[5]} if len(x)>5 else {})) for x in R]; print('    ',Counter(x['status'] for x in R),set(x.get('reason') for x in R if 'reason' in x)); ok('wrong expectation fails',R[-1]['status']=='FAIL'); ok('same half skipped',R[-3]['status']=='SKIPPED')
tr=trace(); up=st()['us'][4]; near=1e9; miss=[]; moved=0; prev=None; hits=[]
for u in tr:
    l,r_=real(u); near=min(near,math.dist(l,r_)); line=min(-(l[0]+l[1]),r_[0]+r_[1])/2**.5
    if math.dist(l,r_)<33: assert line>.5,(l,r_)
ok('probe heads stay apart (true positions)',near>14,f'closest tips {near:.1f} mm over {len(tr)} steps')
for ti,t in enumerate(T[:24]):   # accuracy: above each pair
    r=cmd(do='over',n=ti)
    if 'error' in r: continue
    s=idle(); assert 'error' not in s,s; l,r_=real(s['us']); g=sorted([(t['x1']-75,t['y1']-75),(t['x2']-75,t['y2']-75)],key=sum); miss+=[math.dist(l,g[0]),math.dist(r_,g[1])]
ok('tips hit the pads after calibration',max(miss)<1.5,f'average {sum(miss)/len(miss):.2f} mm, worst {max(miss):.2f} mm, {jogs} arrow presses')
m=sim()['maxstep']; ok('no sudden moves',m<=24.5,f'largest step {m} us = {m/11.1:.1f} deg per 20 ms')
cmd(do='test'); 
while st()['probes']=='up': time.sleep(.005)
cmd(do='stop'); s=idle(); ok('Stop: probes come up, motors stay on',s['probes']=='up' and s['us'][4]>0 and s['armsOn'],s.get('error',''))
do(do='park'); cmd(do='test'); time.sleep(1.2/sp); ok('busy refuses','error' in cmd(do='park')); cmd(do='off'); s=idle(); ok('Motors off: every signal gone, at once',sum(sim()['on'])==0 and not s['armsOn'],s.get('error',''))
ok('test refused after Off','error' in cmd(do='test')); r=cmd(do='open',w=100,h=100); ok('clamp says what to do after Off','error' not in r or 'switch the arms on' in r['error']); idle(); do(do='armson'); do(do='open',w=150,h=150); u0=st()['us'][8]; cmd(do='close',w=150,h=150); s=idle(); ok('clamp stops when the page goes quiet',s['clamp'] in ('half closed','closed') and 0<abs(u0-s['us'][8])<130,f"front pad moved {abs(u0-s['us'][8]):.0f} of about 121 us possible, clamp {s['clamp']}")

# a board from its KiCad file, with a hidden open and a hidden short
ALL=int(len(sys.argv)>3); bd=json.loads(subprocess.check_output(['node','rd.js','demo_100x100.kicad_pcb'])); pads=bd['pads']; nets=[]; [nets.append(p['net']) for p in pads if p['net'] not in nets]; ni=[nets.index(p['net']) for p in pads]
PL=[[round(p['x'],2),round(p['y'],2),n] for p,n in zip(pads,ni)]; do(do='armson'); 
while st()['clamp']!='open': do(do='open',w=100,h=100)
ok('test refused while the clamp is open','error' in cmd(do='test')); cmd(do='close',w=100,h=100); [(cmd(do='keep'),time.sleep(.3/sp)) for _ in range(8)]; cmd(do='release'); ok('clamp closed for the KiCad board',idle()['clamp']=='closed')
P_=sorted(range(len(pads)),key=lambda i:ni[i]); badpad=next(i for i in range(len(pads)) if 20<PL[i][0]+PL[i][1]<90); found_o=set(); found_s=set(); near=lambda a,b:min(math.dist(p[:2],q[:2]) for p in PL for q in PL if p[2]==a and q[2]==b)
pr=sorted((near(a,b),a,b) for a in range(len(nets)) for b in range(a+1,len(nets))); sa,sb=pr[-1 if ALL else 0][1:]; rq('GET',f'/fault?v=o{badpad}s{sa}_{sb}'); grp=list(range(len(pads)))
def root(i):
    while grp[i]!=i: i=grp[i]
    return i
done=set()
for turn in (0,1):
    r=cmd(do='load',w=100,h=100,turn=turn,pads=PL,all=ALL); assert 'ok' in r,r; print('     position',turn,{k:v for k,v in r.items() if k!='ok'}); t0=sim()['ms']
    r2=cmd(do='test'); assert 'ok' in r2,r2; s=idle(100); assert 'error' not in s,s; n=s['done']; R=[]
    while len(R)<n: R+=json.loads(rq('GET',f'/results?from={len(R)}')[1])['results']
    print(f'     {n} tests, {(sim()["ms"]-t0)/max(n,1)/1000:.1f} s each'); ok('every planned test could run',all(x[4] in (1,2) for x in R))
    for a,b,w,i,res,*_ in R:
        assert w==(ni[a]==ni[b]); 
        if w: grp[root(b)]=root(a)
        else: done.add((min(ni[a],ni[b]),max(ni[a],ni[b])))
        if res==2: (found_o if w else found_s).add((a,b))
left_o=len({root(i) for i in range(len(pads))})-len(nets); left_s=sum((ALL or d<=10) and (a,b) not in done for d,a,b in pr)
ok('counts of what is left are right',(left_o,left_s)==(r['opensLeft'],r['shortsLeft']),(left_o,left_s)); ok('hidden open found, only there',found_o and all(badpad in x for x in found_o),[pads[a]['name']+'-'+pads[b]['name'] for a,b in found_o]+[pads[badpad]['name']])
ok('hidden short found, only there',found_s and all({ni[a],ni[b]}=={sa,sb} for a,b in found_s),[nets[sa],nets[sb]]); big=[[(i*7)%97+1.5,(i*13)%97+1.5,i%130] for i in range(400)]; t1=time.time(); r=cmd(do='load',w=100,h=100,pads=big,all=1); ok('400 pads, all nets: answered',True,str(r)[:90]); r=cmd(do='load',w=100,h=100,pads=big); ok('400 pads, nearby nets',True,str(r)[:90])
# a rectangular board: the clamp is set to its width and depth, and to the swapped size after a quarter turn
RB=json.loads(subprocess.check_output(['node','rd.js','C:/Program Files/KiCad/10.0/share/kicad/demos/pic_programmer/pic_programmer.kicad_pcb'])); w,h=RB['w'],RB['h']; nl=[]; [nl.append(p['net']) for p in RB['pads'] if p['net'] not in nl]
RL=[[round(p['x'],2),round(p['y'],2),nl.index(p['net'])] for p in RB['pads']]; idle(); do(do='armson')
r=cmd(do='load',w=w,h=h,pads=RL); ok(f'rectangular KiCad board {w} x {h} mm, {len(RL)} pads loaded','ok' in r,str(r)[:110])
do(do='open',w=w,h=h); cmd(do='close',w=w,h=h); [(cmd(do='keep'),time.sleep(.3/sp)) for _ in range(8)]; cmd(do='release'); ok('clamp closed on the rectangle',idle()['clamp']=='closed')
r=cmd(do='test'); ok('test starts on the rectangle','error' not in r,str(r)); time.sleep(.5/sp); cmd(do='stop'); idle()
r=cmd(do='load',w=w,h=h,turn=1,pads=RL); ok('quarter turn loaded','ok' in r,str(r)[:110]); r=cmd(do='test'); ok('after the quarter turn the old clamp size is refused','error' in r and 'another board size' in r['error'],str(r))
do(do='open',w=h,h=w); cmd(do='close',w=h,h=w); [(cmd(do='keep'),time.sleep(.3/sp)) for _ in range(20)]; cmd(do='release'); idle(); r=cmd(do='test'); ok(f'test starts with the clamp at {h} x {w} mm','error' not in r,str(r)); time.sleep(.5/sp); cmd(do='stop'); idle()
# the same commands over the USB cable
rq('GET','/serout')
def usb(line,t=3):
    rq('POST','/ser',line+'\n'); e=time.time()+t; got=''
    while time.time()<e:
        got+=rq('GET','/serout')[1].decode()
        for l in got.split('\n'):
            if l.startswith('@'+line.split(' ')[0]+' '): i,c,j=l[1:].split(' ',2); return int(c),json.loads(j)
        time.sleep(.02)
    return None,None
c,d=usb('1 /hello'); ok('USB: the tester answers',c==200 and d.get('version')==2,str(d))
c,d=usb('2 /status'); ok('USB: status has the same fields as over Wi-Fi',c==200 and set(d)==set(st()),str(c))
c,d=usb('3 /cmd '+json.dumps(dict(do='load',w=100,h=100,pads=big[:40]))); ok('USB: a board loads over the cable',c==200 and 'ok' in d,str(d)[:100])
c,d=usb('4 /cmd {"do":'); ok('USB: a broken line is refused',c==409 and 'error' in d,str(d))
c,d=usb('5 /results 0'); ok('USB: results answer',c==200 and 'results' in d,str(d)[:80])
c,d=usb('6 /cmd '+json.dumps(dict(do='stop'))); ok('USB: stop works',c==200,str(d))
print('RESULT:',bad,'failed'); em.kill()
