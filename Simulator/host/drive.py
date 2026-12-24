# python drive.py <seed> [emulator speed]   a whole day at the tester over its network page and its USB cable, written apart from the other tests
# (Python, none of their code): a random machine is set up from nothing, then random boards are tested, and every answer is compared with the
# simulated world. It starts its own emulator with sim.elf (another one: ELF=file) and ends it again.
import atexit, http.client, itertools, json, math, os, random, re, socket, subprocess, sys, time
from collections import Counter

SEED = int(sys.argv[1]) if len(sys.argv) > 1 else 1
SPEED = float(sys.argv[2]) if len(sys.argv) > 2 else 1e6
HERE = os.path.dirname(os.path.abspath(__file__))
random.seed(SEED)
with socket.socket() as s:
    s.bind(('127.0.0.1', 0)); PORT = s.getsockname()[1]   # any free port
emulator = subprocess.Popen(['node', 'emu.js', os.environ.get('ELF', 'sim.elf'), str(SPEED), str(PORT)], cwd=HERE, stdout=subprocess.DEVNULL)
atexit.register(emulator.kill)
link = None
bad = 0

# ---------- talking ----------
def ask(method, path, body=None, headers=None):
    global link
    for again in range(40):
        try:
            if link is None: link = http.client.HTTPConnection('127.0.0.1', PORT, timeout=60)
            link.request(method, path, body, headers or {}); r = link.getresponse(); return r.status, r.read()
        except (OSError, http.client.HTTPException):
            link = None; time.sleep(.1)
            if again == 39: raise
def cmd(**o): return json.loads(ask('POST', '/cmd', json.dumps(o), {'X-V2': '1'})[1])
def status(): return json.loads(ask('GET', '/status')[1])
def world(what='', **o): return json.loads(ask('POST' if o else 'GET', '/world' + ('/' + what if what else ''), json.dumps(o) if o else None)[1])
def signals(): return json.loads(ask('GET', '/sim')[1])
def results():
    r = []
    while True:
        more = json.loads(ask('GET', f'/results?from={len(r)}')[1])['results']
        if not more: return r
        r += more
def now(): return world('info')['vt']
def wait(ms):
    t = now()
    while now() - t < ms: time.sleep(.004)
def idle(limit=3.6e6):
    t = now()
    while True:
        s = status()
        if not s['busy']: return s
        if now() - t > limit: raise SystemExit('never idle')
        time.sleep(.01)
def do(**o):
    r = cmd(**o)
    if not r.get('ok'): raise SystemExit(f'{o} refused: {r}')
    return idle()
def ok(name, good, more=''):
    global bad
    bad += not good
    print('ok  ' if good else 'FAIL', name, more, flush=True)
def needle(k): return world()['needle'][k]
def true_distance(k, x, y): n = needle(k); return x - n['x'], y - n['y']

def close_clamp(w, h):
    world('speed', speed=1)   # the page says "still pressed" every 0.3 s
    r = cmd(do='close', w=w, h=h)
    while r.get('ok') and status()['busy']: cmd(do='keep'); time.sleep(.1)
    cmd(do='release'); s = idle(); world('speed', speed=SPEED)
    return s['clamp'] if r.get('ok') else r['error']

# ---------- the machine as it comes out of the workshop ----------
W = H = 150
def put(w, h, pads, **o): world('board', w=w, h=h, pads=pads, **{'r': .8, 'open': [], 'short': [], **o})
world('reset', machine=2000 + SEED, seed=SEED, flash='clear', board=dict(w=W, h=H, pads=[[10, 10, 0], [140, 140, 0]], r=.8)); time.sleep(.1)
s = status()
ok('no motor signal at the start', sum(signals()['on']) == 0)
ok('not ready at the start', not s['ready'] and not s['armsOn'] and not s['heights'])
ok('other web pages are refused', 'error' in json.loads(ask('POST', '/cmd', '{"do":"centre","n":0}')[1]) and sum(signals()['on']) == 0)
early = [dict(do='park'), dict(do='armson'), dict(do='relearn'), dict(do='jog', x=1), dict(do='probes', n=1), dict(do='test'), dict(do='over', n=0), dict(do='topad', n=0), dict(do='here', n=0), dict(do='touchref'),
         dict(do='load', w=W, h=H, pads=[]), dict(do='load', w=W, h=H, pads=[[1, 2]]), dict(do='load', w=39, h=40, pads=[[1, 2, 0], [3, 4, 0]]), dict(do='close', w=100, h=100), dict(do='savecross'),
         dict(do='centre', n=12), dict(do='centre', n=-1), dict(do='lift', x=50), dict(do='open', w=300, h=300), dict(do='jog', side=5), dict(do='saveup'), dict(do='savedown'), dict(do='nonsense'), dict()]
taken = [c for c in early if 'error' not in cmd(**c) or sum(signals()['on'])]
ok(f'{len(early)} commands refused before the set-up, no motor starts', not taken, taken or '')
ok('a broken message is refused', ask('POST', '/cmd', '{"do":', {'X-V2': '1'})[0] == 409)
one = []
for n in random.sample(range(10), 4): do(do='centre', n=n); one.append(signals()['on'] == [int(i == n) for i in range(10)])
ok('"middle" switches on one motor and the others off', all(one)); cmd(do='off'); ok('off: no signal', sum(signals()['on']) == 0)

# ---------- the set-up by a person who sees where a needle is ----------
def lift_to(k, h, near):
    for _ in range(90):
        d = needle(k)['h'] - h
        if abs(d) < near: return
        do(do='lift', side=k, x=max(-5, min(5, round(d / .1396 * 2) / 2 or math.copysign(.5, d))))
    raise SystemExit('the probe does not get there')
do(do='open', w=W, h=H); ok('the clamp closes on a board', close_clamp(W, H) == 'closed')
press = [-random.uniform(1.2, 1.9) for _ in 'LR']
for k in (0, 1):
    do(do='lift', side=k, x=1); lift_to(k, random.uniform(8.3, 9.3), .4); assert cmd(do='saveup', side=k)['ok']
    lift_to(k, press[k], .25); assert cmd(do='savedown', side=k)['ok']; lift_to(k, 8.5, .4)
for k in (0, 1):
    for _ in range(6):
        why = do(do='touchref', side=k).get('error', '')
        if not why: break
        press[k] += -.35 if 'set it lower' in why else .35 if 'set it higher' in why else 0   # the person does what the page says
        lift_to(k, press[k], .25); assert cmd(do='savedown', side=k)['ok']; lift_to(k, 8.5, .4)
    ok(f'probe {k}: heights and touch', not why, why)
do(do='armson'); presses = 0; first = []
CROSS = [[float(v) for v in re.findall(r'-?\d+', p)] for p in re.findall(r'\{([^{}]*)\}', re.search(r'CROSS\[CROSSES\] = \{(.*?)\};', open(next(f for f in (HERE + '/../v2_tester/arm_math.h', HERE + '/../../Firmware/v2_tester/arm_math.h') if os.path.exists(f)), encoding='utf-8').read()).group(1))]
for k in (0, 1):
    ok('cross 2 refused before cross 1', 'error' in cmd(do='cross', side=k, n=1))
    for n, c in enumerate(CROSS):
        do(do='cross', side=k, n=n); want = [-v if k else v for v in c]; eye = [random.uniform(-.12, .12) for _ in 'xy']; first.append(math.hypot(*true_distance(k, *want)))
        for _ in range(80):   # presses the arrows until the needle looks right: 5, 0.5 and at the end 0.2 mm
            step = [math.copysign(.2, d) if .12 < abs(d) < .4 else max(-5, min(5, round(d * 2) / 2)) if abs(d) >= .4 else 0 for d in (a + e for a, e in zip(true_distance(k, *want), eye))]
            if not any(step): break
            presses += 1; r = cmd(do='jog', side=k, x=step[0], y=step[1])
            if 'error' in r or idle().get('error'): ok(f'arrow press at cross {n + 1} of arm {k}', False, r.get('error') or status().get('error')); break
        r = cmd(do='savecross', side=k, n=n)
        if 'error' in r: ok(f'cross {n + 1} of arm {k} saved', False, r['error'])
s = status(); ok('calibrated and ready', s['ready'] and max(s['miss']) <= .3, f"the needle came down {max(first):.1f} mm beside its cross at first, {presses} arrow presses, the crosses fit within {max(s['miss']):.2f} mm")
cmd(do='off'); idle(); put(100, 100, [[10, 10, 0], [90, 90, 0]])   # the big board is out of the way
for size in (100, 160):   # the clamp pads, measured with a ruler and trimmed
    do(do='armson'); do(do='open', w=size, h=size); off = [f - size / 2 - 3 for f in world()['clamp']]; cmd(do='off'); idle()
    for pad, d in enumerate(off):
        r = cmd(do='trim', pad=pad, x=-round(d, 1)) if abs(d) >= .1 else {}
        if 'error' in r: raise SystemExit(f'trim {size} pad {pad}: {d:.2f} mm: {r}')

# ---------- the clamp ----------
put(W, 100, [[10, 10, 0], [140, 90, 0]]); do(do='armson'); do(do='open', w=W, h=100); world('speed', speed=1); cmd(do='close', w=W, h=100); cmd(do='keep'); time.sleep(.35); cmd(do='release'); s = idle(); ok('button let go early: half closed', s['clamp'] == 'half closed', s['clamp'])
cmd(do='load', w=W, h=100, pads=[[10, 10, 0], [140, 90, 0]]); ok('test refused while half closed', 'error' in cmd(do='test'))
do(do='open', w=W, h=100); before = world()['clamp']; t = now(); cmd(do='close', w=W, h=100); s = idle(); moved = max(abs(a - b) for a, b in zip(before, world()['clamp'])); world('speed', speed=SPEED)
ok('the clamp stops by itself when the page goes quiet', s['clamp'] == 'half closed' and 0 < moved < 3, f"after {(now() - t) / 1000:.1f} s, {moved:.1f} mm")

# ---------- random pairs, also right beside the middle line ----------
pads = []; tests = []
def spot(side, lo=2, hi=148):
    while True:
        x, y = round(random.uniform(lo, hi), 1), round(random.uniform(lo, hi), 1)
        if (x + y - 150) * side > 0 and all(math.dist((x, y), p[:2]) > 2.54 for p in pads): return x, y
def pair(a, b, expect, same=True):
    n = len(pads); pads.append([*a, n]); pads.append([*b, n if same else n + 1]); tests.append([n, n + 1, expect])
for i in range(16): a, b = spot(-1), spot(1); pair(*((b, a) if i % 3 == 0 else (a, b)), 1)
i = 0
while i < 8:
    q, d, e, z = random.uniform(-55, 55), random.uniform(5.5, 8), random.uniform(5.5, 8), random.choice((-1, 1)) * random.uniform(22, 28); a = (round(75 + q - d * .71, 1), round(75 - q - d * .71, 1)); b = (round(75 + q + e * .71 + z * .71, 1), round(75 - q + e * .71 - z * .71, 1))
    if all(3 < v < 147 for v in a + b) and all(math.dist(a, p[:2]) > 2.54 and math.dist(b, p[:2]) > 2.54 for p in pads): pair(a, b, 1); i += 1
pair(spot(-1, 5, 60), spot(-1, 5, 60), 1)                       # both in the same half: no other arm for the second pad
pair((74.0, 74.0), (76.2, 76.2), 1)                             # much too close
pair(spot(-1, 40, 60), spot(1, 90, 110), 0); hidden = tests[-1]  # should be apart, but there is a short on the board
pair(spot(-1, 40, 60), spot(1, 90, 110), 1, False)              # should be connected, but is open
pair(spot(-1, 40, 60), spot(1, 90, 110), 0, False)              # apart, as it should be
truth = lambda t: pads[t[0]][2] == pads[t[1]][2]
put(W, H, pads); r = cmd(do='load', w=W, h=H, pads=[p[:2] + [i] for i, p in enumerate(pads)], tests=tests); ok('29 tests of my own loaded', r.get('ok') and len(tests) == 29, r.get('error', ''))
do(do='open', w=W, h=H); ok('clamp closed', close_clamp(W, H) == 'closed'); m0 = len(world('measures')); r = cmd(do='test'); ok('test started', 'ok' in r, r.get('error', '')); s = idle(); R = results()
ok('every test reported', len(R) == len(tests) and 'error' not in s, s.get('error', ''))
say = Counter(['', 'pass', 'fail', 'skipped'][x[4]] for x in R); reasons = Counter(x[5] for x in R if x[4] == 3)
wrong = [(t, x) for t, x in zip(tests, R) if x[4] != 3 and (bool(x[3]) != truth(t) or (x[4] == 1) != (truth(t) == bool(t[2])))]
ok('every answer is true', not wrong, wrong or dict(say)); ok('what cannot be reached is skipped with a reason', R[24][4] == 3 and R[25][4] == 3 and all(len(x) > 5 and x[5] for x in R if x[4] == 3), dict(reasons)); ok('the hidden short and the hidden open are found', R[26][4] == 2 and R[27][4] == 2 and R[28][4] == 1)
ok('at least 20 of the 24 good pairs could be tested', sum(x[4] == 1 for x in R[:24]) >= 20, sum(x[4] == 1 for x in R[:24]))
def worst(ms): return max([max(m['l']['d'], m['r']['d']) for m in ms if m['l']['down'] and m['r']['down']] or [9])
ok('the needles land on the pads', worst(world('measures')[m0:]) < .8, f"worst {worst(world('measures')[m0:]):.2f} mm from the middle of a pad")

# ---------- Stop and emergency stop in the middle ----------
def until_down():
    while status()['probes'] == 'up': time.sleep(.001)
cmd(do='test'); until_down(); cmd(do='stop'); s = idle(); ok('Stop: the probes come up, the motors stay on', s['probes'] == 'up' and s['armsOn'] and min(n['h'] for n in world()['needle']) > 5, s.get('error', ''))
cmd(do='test'); wait(random.uniform(500, 9000)); ok('busy: everything else is refused', all('error' in cmd(**c) for c in (dict(do='park'), dict(do='test'), dict(do='open', w=W, h=H), dict(do='centre', n=1), dict(do='load', w=W, h=H, pads=pads))))
cmd(do='off'); ok('emergency stop: every signal gone at once', sum(signals()['on']) == 0); s = idle(); ok('and it stays off', sum(signals()['on']) == 0 and not s['armsOn'], s.get('error', ''))
ok('test refused after it', 'error' in cmd(do='test')); do(do='armson'); ok('the clamp has to be closed again', 'clamp' in cmd(do='test').get('error', ''))

# ---------- boards from KiCad with a hidden open and a hidden short ----------
def kicad(name):
    b = json.load(open(f'{HERE}/world/site/boards/{name}.json', encoding='utf-8')); nets = list(dict.fromkeys(p['net'] for p in b['pads']))
    return b['w'], b['h'], [[round(p['x'], 2), round(p['y'], 2), nets.index(p['net'])] + ([p['copper'], p.get('hole')] if p.get('copper') else []) for p in b['pads']], nets, [p['name'] for p in b['pads']]
# which two pads the arms can reach together, worked out here once more: it checks the firmware's plan
SRC = open(next(f for f in (f'{HERE}/../v2_tester/arm_math.h', f'{HERE}/../../Firmware/v2_tester/arm_math.h') if os.path.exists(f)), encoding='utf-8').read()
TIP, LINE, BEND, DEEP, REACH, LIP = (float(re.search(rf'\b{n} = ([\d.]+)', SRC)[1]) for n in ('TIP_GAP', 'LINE_GAP', 'LINE_BEND', 'DEEP', 'REACH', 'LIP_IN'))
def can(i, j, turn, ox=0, oy=None):   # ox, oy: how far the board lies off the middle
    oy = ox if oy is None else oy
    def at(p): x, y = p[0] - w / 2, p[1] - h / 2; x, y = (-y, x) if turn else (x, y); return x + ox, y + oy
    W, H = (h, w) if turn else (w, h); a, b = sorted((at(pads[i]), at(pads[j])), key=sum); between = lambda v, lo: lo - 1 <= v <= lo + 27
    lip = lambda p: (p[1] <= LIP - H / 2 and between(p[0], -30)) or (p[1] >= H / 2 - LIP and between(p[0], 4)) or (p[0] <= LIP - W / 2 and between(p[1], -30)) or (p[0] >= W / 2 - LIP and between(p[1], 4))
    if sum(a) > 0 or sum(b) < 0 or max(map(abs, a + b)) > REACH or lip(a) or lip(b): return False
    out = max(abs(a[0] - a[1]), abs(b[0] - b[1])) / 2 ** .5; deep = (sum(b) - sum(a)) / 2 ** .5   # along the middle line, and away from it
    return math.dist(a, b) >= TIP + (LINE + out * out / BEND - TIP) * max(0, 1 - deep / DEEP)
w, h, pads, nets, names = kicad('demo_100x100'); flat = [p[:3] for p in pads]
away = lambda a, b: min(math.dist(p[:2], q[:2]) for p in pads for q in pads if p[2] == a and q[2] == b)
sizes = Counter(p[2] for p in pads); broken = random.choice([i for i, p in enumerate(pads) if any(q[2] == p[2] and i != j and any(all(can(i, j, turn, o) for o in (-1, 0, 1)) for turn in (0, 1)) for j, q in enumerate(pads))]); order = sorted((away(a, b), a, b) for a in range(len(nets)) for b in range(a + 1, len(nets)) if pads[broken][2] not in (a, b))
everything = SEED % 2; a, b = random.choice(order[-8:] if everything else order[:6])[1:]; group = list(range(len(pads))); looked = set(); opens = set(); shorts = set()
def root(i):
    while group[i] != i: i = group[i]
    return i
do(do='armson'); do(do='open', w=w, h=h); ok('test refused while the clamp is open', 'error' in cmd(do='test'))
for turn in (0, 1):   # the second time turned a quarter, for the pairs that share a half
    put(w, h, pads, open=[broken], short=[[a, b]], turn=turn); r = cmd(do='load', w=w, h=h, turn=turn, pads=flat, all=everything); assert r.get('ok'), r
    do(do='open', w=w, h=h); assert close_clamp(w, h) == 'closed'; t = now(); q = cmd(do='test'); assert q.get('ok'), q; s = idle(); R = results()
    # a pair may only be skipped if the arms cannot reach it as the board lies now, and no other pads of these two nets would have done
    of = lambda i: [k for k, p in enumerate(pads) if p[2] == pads[i][2]]; edge = lambda i, j: not all(can(i, j, turn, o) for o in (-1, 0, 1)); off = s.get('boardOff', [0, 0]); skipped = [x for x in R if x[4] not in (1, 2)]
    fair = all(x[4] == 3 and 'off the middle' in x[5] and not can(x[0], x[1], turn, *off) and all(edge(i, j) for i in of(x[0]) for j in of(x[1]) if i != j) for x in skipped)
    ok(f'KiCad board, position {turn + 1}: all {r["opens"] + r["shorts"]} planned tests ran', len(R) == r['opens'] + r['shorts'] and 'error' not in s and fair and len(skipped) < 3, f"{(now() - t) / 1000 / max(1, len(R)):.1f} s each {s.get('error', '')}, board {off} mm off the middle, rightly skipped: {[(names[x[0]], names[x[1]], *x[2:]) for x in skipped] or 'none'}")
    for x in R:
        assert x[2] == (pads[x[0]][2] == pads[x[1]][2])
        if x[2]: group[root(x[1])] = root(x[0])
        else: looked.add(tuple(sorted((pads[x[0]][2], pads[x[1]][2]))))
        if x[4] == 2: (opens if x[2] else shorts).add((x[0], x[1]))
near = [(i, j) for i in range(len(nets)) for j in range(i + 1, len(nets)) if everything or away(i, j) <= 10]; left = (len({root(i) for i in range(len(pads))}) - len(nets), sum(q not in looked for q in near))
group = list(range(len(pads)))
for i, j in itertools.combinations(range(len(pads)), 2):
    if pads[i][2] == pads[j][2] and (can(i, j, 0) or can(i, j, 1)): group[root(j)] = root(i)
have = lambda n: [i for i, p in enumerate(pads) if p[2] == n]; mine = (len({root(i) for i in range(len(pads))}) - len(nets), sum(not any(can(i, j, t) for i in have(m) for j in have(n) for t in (0, 1)) for m, n in near))
ok('nothing is left untested that the arms could reach', mine == left, f'{mine} {left}')
ok('it says rightly what is left untested', left == (r['opensLeft'], r['shortsLeft']), left)
ok('the hidden open is found, and only there', opens and all(broken in x for x in opens), f"{names[broken]}: {[names[i] + '-' + names[j] for i, j in opens]}")
ok('the hidden short is found, and only there', shorts and all({pads[i][2], pads[j][2]} == {a, b} for i, j in shorts), f'{nets[a]} - {nets[b]}')
many = [[(i * 7) % 97 + 1.5, (i * 13) % 97 + 1.5, i % 130] for i in range(400)]; r = cmd(do='load', w=100, h=100, pads=many); ok('400 pads', r.get('ok') and r['opens'] + r['shorts'] > 200, str(r)[:90]); r = cmd(do='load', w=100, h=100, pads=many + [[5, 5, 1]]); ok('401 pads are refused with a reason', bool(r.get('error')), str(r)[:90])

# ---------- a board that is not square, also after a quarter turn ----------
w, h, pads, *_ = kicad('pic_programmer'); flat = [p[:3] for p in pads]; put(w, h, pads); r = cmd(do='load', w=w, h=h, pads=flat); ok(f'KiCad board of {w} x {h} mm, {len(flat)} pads', r.get('ok'), str(r)[:110])
def few():   # the first tests of a run, then Stop
    r = cmd(do='test'); t = now()
    while r.get('ok') and status()['busy'] and status()['done'] < 4 and now() - t < 2e5: time.sleep(.02)
    cmd(do='stop'); s = idle(); q = [x for x in results() if x[4]]; return r.get('error') or (f"{q} {s.get('error', '')}" if len(q) < 4 or any(x[4] == 2 for x in q) else '')
do(do='open', w=w, h=h); ok('clamp closed on it', close_clamp(w, h) == 'closed'); why = few(); ok('the first tests are right', not why, why)
r = cmd(do='load', w=w, h=h, turn=1, pads=flat); ok('loaded turned', r.get('ok'), str(r)[:110]); r = cmd(do='test'); ok('the clamp still has the other size: refused', 'another board size' in r.get('error', ''), str(r))
put(w, h, pads, turn=1); do(do='open', w=h, h=w); ok('clamp closed the other way round', close_clamp(h, w) == 'closed'); why = few(); ok('the first tests are right', not why, why)

# ---------- the same commands over the USB cable ----------
ask('GET', '/serout')
def usb(n, line):
    ask('POST', '/ser', f'{n} {line}\n'); got = ''; end = time.time() + 60
    while time.time() < end:
        got += ask('GET', '/serout')[1].decode('utf-8', 'replace')
        for l in got.split('\n')[:-1]:
            if l.startswith(f'@{n} '): _, code, rest = l.split(' ', 2); return int(code), json.loads(rest)
        time.sleep(.01)
    return None, {}
c, d = usb(1, '/hello'); ok('USB: the tester answers', c == 200 and d.get('tester') == 'Bare Board Tester V2', d)
c, d = usb(2, '/status'); ok('USB: the same status as over Wi-Fi', c == 200 and set(d) == set(status()), c)
c, d = usb(3, '/cmd ' + json.dumps(dict(do='load', w=100, h=100, pads=many))); ok('USB: a board with 400 pads', c == 200 and d.get('ok'), str(d)[:90])
c, d = usb(4, '/cmd {"do":'); ok('USB: a broken line is refused', c == 409 and 'error' in d, d)
c, d = usb(5, '/results 0'); ok('USB: results', c == 200 and 'results' in d)
c, d = usb(6, '/cmd ' + json.dumps(dict(do='off'))); ok('USB: emergency stop', c == 200 and sum(signals()['on']) == 0)

# ---------- the whole day ----------
harm = [e for e in world('events') if e['kind'] in ('collision', 'crash', 'drag', 'lip', 'beside', 'blocked')]; ok('nothing collided, no needle dragged', not harm, [e['text'] for e in harm][:4])
gap = world()['minGap']; ok('the arms stayed apart', gap is None or gap > 2, f'closest {gap} mm'); step = signals()['maxstep']; ok('no sudden move', step <= 24.5, f'largest step {step} us, {step / 11.1:.1f} degrees in 20 ms')
print('RESULT:', bad, 'failed')
