"""Single source of the map: writes Source/MOBA/MapData.h (walk grid, heights, lanes, camps), the ground splat, heights and tree list.
Screen: right = +X, up = -Y. Blue base bottom left, red top right; the map is symmetric under a half turn."""
import numpy as np, json, os, math
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); H = 7500; EDGE = 9100; G = 100; N = 2*H//G+1; rng = np.random.default_rng(12)
K = .94; s = lambda *P: [(x*K, y*K) for x, y in P]
top = s((-6300, 6300), (-6650, 4600), (-6720, 1500), (-6700, -1500), (-6600, -4700), (-5950, -5950), (-4700, -6600), (-1500, -6700), (1500, -6720), (4600, -6650), (6300, -6300))
mid = s((-6300, 6300), (-4300, 4300), (-2300, 2150), (-900, 1050), (0, 0), (900, -1050), (2300, -2150), (4300, -4300), (6300, -6300))
half = lambda P: [(-x, -y) for x, y in P]; anti = lambda P: [(-y, -x) for x, y in P]
bot = half(top)[::-1]; lanes = [top, mid, bot]
river = s((-6900, -6900), (-5200, -5400), (-3900, -3650), (-2700, -2800), (-1300, -1150), (0, 0), (1300, 1150), (2700, 2800), (3900, 3650), (5200, 5400), (6900, 6900)); BASE = (-6300*K, 6300*K); HOME = (-7250*K, 7250*K); PIT = (-3250*K, -3250*K)
# blue jungle between the top and middle lanes; the other three quarters are mirrored
camps = [((-5000, 2500), 'Small'), ((-4750, -350), 'Large'), ((-3250, 1250), 'Medium'), ((-2700, -900), 'Small'), ((-5650, 1050), 'Medium'), ((-5500, -2750), 'Ancient')]
# a hill in every quarter: the forest paths cross it, a ward on top sees far
HILL = (-3980, -2780)
paths = [[(-6700, 3000), (-5000, 2500), (-3250, 1250), (-2000, 1900)], [(-5000, 2500), (-4650, 3650), (-4100, 4100)], [(-6700, -900), (-4750, -350), (-3250, 1250)], [(-4750, -350), (-4500, -1900), (-3700, -3300)], [(-4500, -1900), (-6650, -3000)], [(-3250, 1250), (-2700, -900), (-1700, -1550)], [(-2700, -900), (-1300, 400), (-950, 1000)], [(-5000, 2500), (-5650, 1050), (-4750, -350)], [(-6700, -2700), (-5500, -2750), (-4500, -1900)]]
Q = [lambda P: P, anti, half, lambda P: half(anti(P))]
CAMPS = [(f([tuple(c*K for c in p)])[0], t) for f in Q for p, t in camps]; PATHS = [f(s(*p)) for f in Q for p in paths]; HILLS = [f([(HILL[0]*K, HILL[1]*K)])[0] for f in Q]
def spl(P, n=14):
    P = np.array(P, float); P = np.vstack((2*P[0]-P[1], P, 2*P[-1]-P[-2])); o = []
    for i in range(1, len(P)-2):
        a, b, c, d = P[i-1:i+3]
        for t in np.arange(n)/n: o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return np.array(o+[P[-2]])
def dist(P, X, Y):
    d = np.full(X.shape, 1e9)
    for a, b in zip(P[:-1], P[1:]): v = b-a; t = np.clip(((X-a[0])*v[0]+(Y-a[1])*v[1])/(v@v), 0, 1); d = np.minimum(d, np.hypot(X-a[0]-v[0]*t, Y-a[1]-v[1]*t))
    return d
def smooth_noise(n, cells, seed):
    r = np.random.default_rng(seed); g = r.standard_normal((cells+3, cells+3)); g = (g+g[::-1, ::-1])/1.4; im = Image.fromarray(g.astype('f')).resize((n, n), 3); a = np.array(im); return a/np.abs(a).max()
def sm(a, b, x): t = np.clip((x-a)/(b-a), 0, 1); return t*t*(3-2*t)
L = [spl(p) for p in lanes]; RV = spl(river); PT = [spl(p, 8) for p in PATHS]
def fields(n, ext):
    ax = np.linspace(-ext, ext, n); X, Y = np.meshgrid(ax, ax); w = smooth_noise(n, int(ext/170), 3)*90+smooth_noise(n, int(ext/70), 4)*40
    lane = np.minimum.reduce([dist(p, X, Y) for p in L])+w*.8; riv = dist(RV, X, Y)+w; path = np.minimum.reduce([dist(p, X, Y) for p in PT])+w*.6
    camp = np.minimum.reduce([np.hypot(X-c[0], Y-c[1])-{'Small': 60, 'Medium': 110, 'Large': 160, 'Ancient': 220}[t] for c, t in CAMPS])+w*.6; base = np.minimum(np.hypot(X-BASE[0], Y-BASE[1]), np.hypot(X+BASE[0], Y+BASE[1]))+w*.6; pit = np.minimum(np.hypot(X-PIT[0], Y-PIT[1]), np.hypot(X+PIT[0], Y+PIT[1]))+w*.5
    home = np.minimum(np.hypot(X-HOME[0], Y-HOME[1]), np.hypot(X+HOME[0], Y+HOME[1]))
    walk = (lane < 440) | (riv < 400) | (path < 205) | (camp < 330) | (base < 1560) | (pit < 640) | (home < 620) | (np.minimum.reduce([np.hypot(X-a, Y-b) for a, b in HILLS]) < 300); walk &= (np.abs(X) < H-130) & (np.abs(Y) < H-130); return X, Y, w, lane, riv, path, camp, base, pit, home, walk
X, Y, w, lane, riv, path, camp, base, pit, home, walk = fields(N, H)
# drop pockets that are not connected to the blue base
from collections import deque
ok = np.zeros_like(walk); c0 = (int((BASE[1]+H)/G), int((BASE[0]+H)/G)); q = deque([c0]); ok[c0] = True
while q:
    j, i = q.popleft()
    for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        if 0 <= j+a < N and 0 <= i+b < N and walk[j+a, i+b] and not ok[j+a, i+b]: ok[j+a, i+b] = True; q.append((j+a, i+b))
walk = ok; assert walk[int((-BASE[1]+H)/G), int((-BASE[0]+H)/G)] and all(walk[int(round((c[1]+H)/G)), int(round((c[0]+H)/G))] for c, _ in CAMPS)
def plateau(X, Y, lane, base):
    """the base stands on a hill: gentle ramps on the lanes, steep sides elsewhere"""
    top = np.minimum(base, np.minimum(np.hypot(X-HOME[0], Y-HOME[1]), np.hypot(X+HOME[0], Y+HOME[1]))+900); ramp = 1-sm(360, 640, lane)
    return 170*(1-sm(1560, 1560+260+ramp*340, top))
def height(X, Y, lane, riv, path, base, camp, pit):
    n = X.shape[0]; hills = 60+45*smooth_noise(n, 26, 8); open_ = np.minimum.reduce([lane-440, path-205, camp-330, riv-400]); z = hills*sm(0, 260, open_)+18*smooth_noise(n, 40, 9)*sm(250, 700, riv); r = np.minimum(riv, pit-240); z = z-88*(1-sm(170, 520, r)); z = z*sm(1300, 2000, base)+plateau(X, Y, lane, base); return z+125*(1-sm(190, 560, np.minimum.reduce([np.hypot(X-a, Y-b) for a, b in HILLS])))
hz = height(X, Y, lane, riv, path, base, camp, pit)
dirt = np.maximum.reduce([1-sm(230, 430, lane), .85*(1-sm(70, 190, path)), .8*(1-sm(130, 330, camp))])*sm(250, 420, riv)
def arr(name, a, ty): return f'inline constexpr {ty} {name}[N * N] = {{' + ','.join(map(str, a.ravel()))+'};\n'
lens = []; rows = []
for i, p in enumerate(L): d = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; lens.append(d[-1]); t = np.linspace(0, d[-1], 61); rows.append(list(zip(np.interp(t, d, p[:, 0]), np.interp(t, d, p[:, 1]))))
f2 = lambda P: ','.join('{%.1ff,%.1ff}' % (a, b) for a, b in P)
with open(ROOT+'/Source/MOBA/MapData.h', 'w') as f:
    f.write('// Generated by Tools/map_layout.py: do not edit\n#pragma once\nnamespace MapData\n{\nstruct P2 { float X, Y; };\nstruct FCampSpot { float X, Y; int Size; };\n'); f.write(f'inline constexpr int N = {N}, LaneN = 61, CampN = {len(CAMPS)};\ninline constexpr float Half = {H}.f, Cell = {G}.f, HMin = -128.f;\ninline constexpr P2 Base = {{{BASE[0]:.0f}.f, {BASE[1]:.0f}.f}}, Home = {{{HOME[0]:.0f}.f, {HOME[1]:.0f}.f}}, Pit = {{{PIT[0]:.0f}.f, {PIT[1]:.0f}.f}};\n')
    f.write('inline constexpr float LaneLen[3] = {'+','.join('%.1ff' % x for x in lens)+'};\ninline constexpr P2 Lanes[3][LaneN] = {'+','.join('{'+f2(r)+'}' for r in rows)+'};\n'); f.write('inline constexpr FCampSpot Camps[CampN] = {'+','.join('{%.1ff,%.1ff,%d}' % (c[0], c[1], {'Small': 0, 'Medium': 1, 'Large': 2, 'Ancient': 3}[t]) for c, t in CAMPS)+'};\n')
    f.write(arr('Walk', walk.astype(int), 'unsigned char')); f.write(arr('Dirt', (dirt*255).astype(int), 'unsigned char')); f.write(arr('Hgt', np.clip(np.round((hz+128)/2), 0, 255).astype(int), 'unsigned char')); f.write('}\n')
# ground: splat 0..1 over +-EDGE, R dirt, G river, B paving
S = 2048; X2, Y2, w2, l2, r2, p2, c2, b2, pt2, h2, wk2 = fields(S, EDGE); d2 = np.maximum.reduce([1-sm(230, 430, l2), .85*(1-sm(70, 190, p2)), .8*(1-sm(130, 330, c2))]); rr = np.minimum(r2, pt2-240); riv2 = 1-sm(300, 470, rr); d2 = np.maximum(d2*(1-riv2), .0); bs = 1-sm(1050, 1230, b2); bs = np.maximum(bs, 1-sm(480, 560, h2))
Image.fromarray((np.dstack((d2, riv2, bs))*255).astype('uint8')).save(ROOT+'/Art/Textures/Tile/Splat.png')
M = 329; f3 = fields(M, EDGE); z3 = height(f3[0], f3[1], f3[3], f3[4], f3[5], f3[7], f3[6], f3[8]); z3 += 190*sm(H-60, H+700, np.maximum(np.abs(f3[0]), np.abs(f3[1])))*(f3[4] > 520); np.save(ROOT+'/Art/Nature/height.npy', z3.astype('f'))
# trees: Poisson scatter outside the walkable area, height limited so that crowns never cover a path further up the screen
def W(x, y):
    i, j = int(round((x+H)/G)), int(round((y+H)/G)); return 0 <= i < N and 0 <= j < N and walk[j, i]
def Z(x, y): i, j = [int(np.clip(round((v+EDGE)/(2*EDGE)*(M-1)), 0, M-1)) for v in (x, y)]; return float(z3[j, i])
cell = 250; grid = {}; T = []
for _ in range(80000):
    x, y = rng.uniform(-8800, 8800, 2); c = (int(x//cell), int(y//cell)); near = [t for a in (-1, 0, 1) for b in (-1, 0, 1) for t in grid.get((c[0]+a, c[1]+b), ())]
    if any(math.hypot(x-t[0], y-t[1]) < 232 for t in near): continue
    if any(W(x+dx, y+dy) for dx, dy in ((0, 0), (105, 0), (-105, 0), (0, 105), (0, -105))) or min(math.hypot(x-BASE[0], y-BASE[1]), math.hypot(x+BASE[0], y+BASE[1])) < 1620: continue
    up = next((d for d in range(100, 900, 50) if W(x, y-d) or W(x-130, y-d) or W(x+130, y-d)), 900); lim = (up-70)/.62
    grid.setdefault(c, []).append((x, y)); k = lim/760
    T.append((round(x), round(y), round(Z(x, y)-8), 'Tree' if k > .5 else 'Bush', round(float(min(k, 1.12)*rng.uniform(.86, 1)) if k > .5 else float(rng.uniform(.9, 1.5)), 2), int(rng.integers(0, 360))))
BL = []
def put(kind, team, lane, tier, x, y, yaw): BL.append(dict(kind=kind, x=round(x), y=round(y), z=round(Z(x, y)), team=team, lane=lane, tier=tier, yaw=round(yaw)))
def on(i, S):
    """a point S along a lane from the blue base, and the way the lane runs there"""
    t = S/lens[i]*60; k = min(int(t), 59); a, b = np.array(rows[i][k]), np.array(rows[i][k+1]); return a+(b-a)*(t-k), (b-a)/np.hypot(*(b-a))
for i in range(3):
    for team in (0, 1):
        far = (lambda S: S) if team == 0 else (lambda S: lens[i]-S); sg = 1 if team == 0 else -1
        for tier, S in enumerate(((.40, .245) if i != 1 else (.40, .27))+(1520/lens[i],)): p, d = on(i, far(S*lens[i])); put('Tower', team, i, tier, *p, math.degrees(math.atan2(d[1]*sg, d[0]*sg)))
        for side in (-1, 1): p, d = on(i, far(1090)); put('Barrack', team, i, 3, p[0]-d[1]*side*335, p[1]+d[0]*side*335, math.degrees(math.atan2(d[1]*sg, d[0]*sg)))
for team, sg in ((0, 1), (1, -1)):
    c = np.array(BASE)*sg; d = -c/np.hypot(*c); n = np.array((-d[1], d[0])); yaw = math.degrees(math.atan2(d[1], d[0]))
    for side in (-1, 1): put('Tower', team, -1, 4, *(c+(d*math.cos(.4)+n*side*math.sin(.4))*700), yaw)   # between the lanes, not on them
    put('Throne', team, -1, 5, *c, yaw); h = np.array(HOME)*sg; put('Fountain', team, -1, 9, *(h-d*300), yaw)
# nothing may stand inside anything else, and every lane must stay open
R = dict(Tower=185, Throne=300, Barrack=150, Fountain=190)
for a in range(len(BL)):
    for b in range(a): p, q = BL[a], BL[b]; assert math.hypot(p['x']-q['x'], p['y']-q['y']) > R[p['kind']]+R[q['kind']]+110, (p, q)
RK = []
for _ in range(5000):
    x, y = rng.uniform(-7400, 7400, 2); i, j = int(round((x+H)/G)), int(round((y+H)/G)); edge = walk[j, i] and not walk[max(0, j-2):j+3, max(0, i-2):i+3].all(); wet = riv[j, i] < 330
    if len(RK) < 640 and (edge or (wet and rng.random() < .25)) and base[j, i] > 1300 and all(math.hypot(x-t[0], y-t[1]) > 190 for t in RK[-160:]): RK.append((round(x), round(y), round(Z(x, y)-12), int(rng.integers(0, 4)), round(float(rng.uniform(.3, .95) if edge else rng.uniform(.3, .7)), 2), int(rng.integers(0, 360))))
json.dump(dict(hills=HILLS, trees=T, buildings=BL, rocks=RK, base=BASE, home=HOME, pit=PIT, lanes=[[list(map(float, p)) for p in r] for r in rows], len=lens, half=H, edge=EDGE), open(ROOT+'/Art/Nature/layout.json', 'w'))
im = np.zeros((N, N, 3), 'uint8'); im[:] = (28, 48, 24); im[walk] = (88, 110, 60); im[dirt > .4] = (140, 108, 76); im[(riv < 400) & walk] = (60, 110, 140); im[(base < 1150)] = (150, 145, 135); I = Image.fromarray(im).resize((900, 900), 0); from PIL import ImageDraw; dr = ImageDraw.Draw(I); f = lambda p: ((p[0]+H)/(2*H)*900, (p[1]+H)/(2*H)*900)
for t in T:
    if abs(t[0]) < H and abs(t[1]) < H: a, b = f(t); r = 7*t[4] if t[3] == 'Tree' else 2; dr.ellipse((a-r, b-r, a+r, b+r), fill=(18, 60, 20) if t[3] == 'Tree' else (50, 90, 40))
for c, t in CAMPS: a, b = f(c); dr.ellipse((a-7, b-7, a+7, b+7), fill=(240, 200, 60) if t != 'Large' else (255, 120, 40))
for q in BL: a, b = f((q['x'], q['y'])); w_ = {'Tower': 7, 'Barrack': 5, 'Throne': 12, 'Fountain': 8}[q['kind']]; dr.rectangle((a-w_, b-w_, a+w_, b+w_), fill=((60, 230, 210), (240, 70, 50))[q['team']])
for h in HILLS: a, b = f(h); dr.ellipse((a-16, b-16, a+16, b+16), outline=(255, 255, 255), width=2)
for p, col in ((PIT, (200, 60, 255)), (half([PIT])[0], (200, 60, 255)), (HOME, (255, 255, 255)), (half([HOME])[0], (255, 255, 255))): a, b = f(p); dr.ellipse((a-9, b-9, a+9, b+9), fill=col)
I.save(ROOT+'/Saved/layout.png'); print('grid', N, 'walkable', round(walk.mean(), 2), 'trees', sum(t[3] == 'Tree' for t in T), 'bushes', sum(t[3] == 'Bush' for t in T), 'lanes', [round(x) for x in lens], 'z', hz.min().round(), hz.max().round(), 'asymmetric cells', int((walk != walk[::-1, ::-1]).sum()))
