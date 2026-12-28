"""Seven heroes after Art/Concepts/*.png and the helpers they share. Same units and joints as chars.py"""
from chars import *
MT = dict(mat='Metal'); FUR = dict(kind='cloth')
IRON, STRAW, CLOTHW = hexc('4a4d55'), hexc('cdb07a'), hexc('d8c397')

def joints(m, p=.95, s1=1.08, s2=1.24, hd=1.6, cape=None):
    m.j.update(pelvis=(0, 0, p), spine_01=(0, 0, s1), spine_02=(0, 0, s2), head=(0, 0, hd))
    if cape: z, y = cape; m.j.update(cape_01=(0, y, z), cape_02=(0, y+.08, z-.4), cape_03=(0, y+.14, z-.8))
def stitch(m, pts, c=STRAW, r=.0042, step=.03, **k):
    """a seam: short dashes along a line"""
    L = sum((V(b)-V(a)).length for a, b in zip(pts, pts[1:])); n = max(2, int(L/step)); P = spline(pts, n*2)
    for i in range(0, n*2-1, 2): m.add(tube([tuple(P[i]), tuple(P[i].lerp(P[i+1], 1.1))], [r, r], 4, 1), c, bevel=0, kind='cloth', **k)
def studs(m, pts, r=.012, c=None, **k):
    for p in pts: m.add(ball(r, sub=1), STEEL*1.2 if c is None else c, bevel=0, xf=T(*p), **{**MT, **k})
def folds(m, a, b, ts, r, c, g, **k):
    """soft rolls of cloth across a sleeve or a trouser leg"""
    for t in ts: q = r*g.uniform(1.0, 1.06); m.add(limb(a, b, [(t-.05, q*.94, q*.94), (t, q*1.05, q*1.03), (t+.05, q*.94, q*.94)], 9), c*g.uniform(.95, 1.08), bevel=.006, edge=.03, kind='cloth', **k)
def strap(m, a, b, c=LEATHER, w=.02, th=.35, buck=None, **k):
    m.add(tube([tuple(p) for p in (a, b)] if len(a) == 3 and not isinstance(a[0], (tuple, V)) else a, [w, w], 4, 6, th, up=(0, 1, 0)), c, bevel=.003, **k)
def gown(m, z0, z1, r0, r1, c, g, jag=0, n=9, wave=.014, nu=36, nv=7, ky=.84, th=.022, oy=0, pw=1, **k):
    """skirt with real folds: closed sheet, radius r0 at the top to r1 at the hem"""
    J = [g.uniform(0, 1) for _ in range(nu+1)]; J[-1] = J[0]
    def f(u, v):
        a = 2*pi*u; r = lerp(r0, r1, v**pw)+wave*v*(sin(n*a)+.5*sin((n*2+3)*a+1)); e = jag*J[int(round(u*nu)) % (nu+1)]*max(0, (v-.85)/.15)*(1 if int(round(u*nu)) % 2 else .25)
        return V((sin(a)*r, cos(a)*r*ky+oy, lerp(z0, z1, v)+e))
    m.add(sheet(f, nu, nv, th), c, bevel=0, **{**dict(kind='cloth', grad=(.72, 1.08), jit=.03), **k}); return f
def flower(m, X, c, r=.03, n=5, mid='e0a81e'):
    for i in range(n): m.add(ball(r*.62, r*.42, r*.2, 1), c, bevel=0, xf=X@R('Z', 360*i/n)@T(r*.62, 0, 0)@R('Y', -18), kind='plain', edge=0)
    m.add(ball(r*.34, r*.34, r*.3, 1), hexc(mid), bevel=0, xf=X@T(0, 0, r*.12), kind='plain')
def shroom(m, X, k, cap, dots=False):
    m.add(lathe([(.018*k, 0), (.014*k, .05*k), (.016*k, .08*k)], 7), hexc('d9cba0'), bevel=0, xf=X, kind='plain'); m.add(lathe([(.05*k, .07*k), (.058*k, .085*k), (.045*k, .12*k), (.018*k, .142*k)], 9), cap, bevel=.004*k, xf=X, kind='plain')
    if dots:
        for i in range(5): a = 2.4*i; m.add(ball(.009*k, sub=1), hexc('e8dcc0'), bevel=0, xf=X@T(cos(a)*.036*k, sin(a)*.036*k, .118*k), kind='plain')
def capew(z): return knots([(z, 'spine_02'), (z-.18, 'cape_01'), (z-.58, 'cape_02'), (z-1.0, 'cape_03')])
def leg(m, s, cl, r=(.125, .108, .085), hx=.11, fx=.215, hip=.97, knee=.5, end=.36):
    q = LR(s); m.j.update({'thigh_'+q: (s*hx, 0, hip-.04), 'calf_'+q: (s*lerp(hx, fx, .7), 0, knee), 'foot_'+q: (s*fx, .01, .13)})
    m.b = lambda co: (lambda t: {'thigh_'+q: 1-t, 'calf_'+q: t})(max(0, min(1, (knee+.04-co.z)/.08)))
    m.add(limb((s*hx*.95, 0, hip), (s*fx*.96, 0, end), [(0, r[0], r[0]*1.07), (.45, r[1], r[1]*1.07), (1, r[2], r[2]*1.07)], 8), cl, bevel=.01, edge=.05); return q, T(s*fx, 0, 0)
def boot(m, q, X, s, c, shaft=((.1, .09, .105), (.26, .1, .112), (.42, .118, .125)), k=1, turn=12, sole=None):
    m.b = 'calf_'+q; m.add(body(shaft, 8), c, bevel=.012, xf=X); F = X@R('Z', s*turn)@S(k, k, 1); m.b = 'foot_'+q
    m.add(body([(0, .1, .18, -.065), (.035, .104, .184, -.065), (.095, .094, .155, -.048), (.17, .088, .105, 0)], 8, 2.6), c*1.1, bevel=.013, xf=F)
    m.add(body([(0, .11, .19, -.065), (.03, .11, .19, -.065)], 8, 2.6), sole or c*.5, bevel=.006, xf=F); return F
def arm(m, s, sh, el, h, up, lo):
    """up, lo: (radius at the top, radius at the bottom, colour)"""
    sh, el, h = V(sh), V(el), V(h); d = (h-el).normalized(); q = LR(s); m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q
    m.add(limb(sh, el, [(-.12, up[0]*.82, up[0]*.86), (.2, up[0], up[0]*1.04), (1.05, up[1], up[1])], 8), up[2], bevel=.01, edge=.05); m.b = 'lowerarm_'+q
    m.add(limb(el, h, [(-.1, lo[0]*.92, lo[0]*.92), (.3, lo[0], lo[0]), (.95, lo[1], lo[1])], 8), lo[2], bevel=.008, edge=.05); return sh, el, h, d
def cuff(m, a, b, t, w, r, c, r2=None, n=8, **k): m.add(limb(a, b, [(t, r, r), (t+w, r2 or r, r2 or r)], n), c, **{**dict(bevel=.008), **k})
def openhand(m, h, d, c, k=1, tip=None):
    H = frame(h, h+d)@S(k); m.add(box(.055, .11, .11, .95), c, bevel=.014, xf=H@T(0, 0, .045))
    for i in range(4): y = -.042+.028*i; m.add(tube([(0, y, .09), (.004, y*1.15, .14), (-.012, y*1.25, .185-.012*abs(i-1.5))], [.0165, .0155, .011], 5, 4), (tip or c)*1.08, bevel=0, xf=H)
    m.add(tube([(0, -.045, .03), (-.012, -.085, .07), (-.02, -.092, .115)], [.021, .018, .012], 5, 4), (tip or c)*1.08, bevel=0, xf=H)
def visage(m, z, skin, hair, jaw=1, nose=1, eye='2f5f86', brow=1, lip='a8604f', y=0, k=1, wide=1, eyek=1, white='f4eee0'):
    """face around eye level z: chin at -.146, crown not included"""
    X = T(0, y, z)@S(k*wide, k, k); m.b = 'head'
    m.add(body([(-.146, .036*jaw, .036*jaw, -.068), (-.124, .066*jaw, .07, -.046), (-.073, .106*lerp(1, jaw, .5), .112, -.01), (-.018, .121, .123, 0), (.092, .114, .12, 0), (.14, .08, .09, .01)], 12, 2.05), skin, bevel=.006, edge=.02, smooth=True, xf=X)
    m.add(hull([V((x*nose, -.1+(yy+.1)*nose, zz)) for x, yy, zz in ((-.009, -.118, .012), (.009, -.118, .012), (-.019, -.114, -.043), (.019, -.114, -.043), (0, -.15, -.036), (0, -.132, -.008), (0, -.112, -.052))]), skin*1.06, bevel=.004, edge=.03, xf=X)
    m.add(hull([V((s*x, yy, zz)) for s in (-1, 1) for x, yy, zz in ((.036, -.102, -.086), (.012, -.125, -.077), (.014, -.125, -.095), (0, -.1, -.086))]), hexc(lip), bevel=.003, edge=.05, xf=X)
    for s in (-1, 1):
        m.add(ball(.029*eyek, .013, .019*eyek, 2), hexc(white), bevel=0, xf=X@T(s*.052, -.108, 0)@R('Z', s*20), grad=(1, 1), kind='plain'); m.add(ball(.0145*eyek, .008, .0175*eyek, 2), hexc(eye), bevel=0, xf=X@T(s*.05, -.1185, 0), grad=(1, 1), kind='plain')
        m.add(tube([(s*.016, -.124, .036), (s*.056, -.122, .05), (s*.098, -.092, .038)], [.007*brow, .0085*brow, .003], 4, 6), hair, bevel=0, xf=X, kind='plain')
        m.add(hull([V((s*x, yy, zz)) for x, yy, zz in ((.105, 0, .02), (.142, .012, .03), (.105, .035, .01), (.11, .01, -.05), (.135, .022, -.01))]), skin*.95, bevel=.004, xf=X)
    return X
def rows(m, L, col, g, w, th=.028, bend=.1, kx=1.1, ky=.9, oy=.02, grp='Cape', wob=3, **k):
    """overlapping scales round the back: (z, radius, count, half spread in degrees, length, width, tilt[, centre angle]); col(t along the scale 0..1, random tone)"""
    m.b = w
    for z, r, n, sp, l, W, t, *c in L:
        for i in range(n):
            a = radians((c[0] if c else 180)+lerp(-sp, sp, i/max(1, n-1))+g.uniform(-wob, wob)); X = T(sin(a)*r*kx, -cos(a)*r*ky+oy, z)@R('Z', math.degrees(a))@R('X', -t)@R('Y', g.uniform(-wob, wob)); o = X@V((0, 0, 0)); ll = l*g.uniform(.92, 1.08); tone = g.random()
            m.add(leaf(ll, W, th, bend), lambda f: col(min(1, (f.calc_center_median()-o).length/ll), tone), bevel=.006, xf=X, edge=.12, grad=(.85, 1.1), grp=grp, **k)
def patch(m, xf, k=.075, cloth=TEAL): m.add(plate([(-k, -k), (k, -k), (k, k), (-k, k)], .014, .2), cloth*1.05, bevel=.004, xf=xf); m.add(plate([(x*k*.8, z*k*.8) for x, z in EMBLEM], .026, .2), IVORY, bevel=.003, xf=xf, edge=.1)
def buckle(m, xf, c=GOLD, k=1): m.add(box(.135*k, .045, .125*k), c, bevel=.014*k, xf=xf, edge=.5, **MT); m.add(box(.08*k, .055, .07*k), LEATHER*.6, bevel=.006, xf=xf)
def rope(m, pts, r, c=STRAW, seg=None, **k):
    """two twisted strands"""
    n = seg or (len(pts)-1)*8; P = spline(pts, n)
    for o in (0, pi):
        Q = []
        for i, p in enumerate(P):
            t = (P[min(i+1, n)]-P[max(i-1, 0)]).normalized(); u = t.orthogonal().normalized() if i == 0 else (u-t*u.dot(t)).normalized(); v = t.cross(u); a = o+i*1.15; Q.append(p+(u*cos(a)+v*sin(a))*r*.5)
        m.add(tube(Q, [r*.68, r*.68], 5, n), c*(1 if o else .88), bevel=0, kind='cloth', **k)
def trap(m, X, k=1, grp='Body', c=IRON):
    """steel jaws, open, facing -Y"""
    for s in (0, 180):
        Y = X@R('Y', s); m.add(tube([(-.1*k, 0, 0), (-.095*k, 0, .06*k), (0, 0, .1*k), (.095*k, 0, .06*k), (.1*k, 0, 0)], [.017*k, .017*k], 5, 8), c, bevel=0, xf=Y, grp=grp, **MT)
        for a in (-55, -28, 0, 28, 55): m.add(tube([(sin(radians(a))*.095*k, 0, cos(radians(a))*.095*k), (sin(radians(a))*.05*k, 0, cos(radians(a))*.05*k)], [.015*k, .001], 4, 1), c*1.4, bevel=0, xf=Y, grp=grp, **MT)

def lovchiy():
    m = Model('SM_Lovchiy'); m.seg = 2; g = random.Random(11); joints(m, cape=(1.48, .2)); RUST, OL, sk, hr = hexc('9c5a28'), hexc('3d3a28'), hexc('c08a62'), hexc('4c4038'); HIDE = LEATHER*1.1
    fur = lambda dark=0: lambda t, q: mix(mix(hexc('4f5d6e'), hexc('66758a'), q), hexc('9aa7b6'), t*.75-dark)
    for s in (-1, 1):
        q, X = leg(m, s, OL, (.13, .125, .1)); F = boot(m, q, X, s, LEATHER, ((.1, .092, .105), (.24, .096, .108), (.4, .105, .112))); m.b = 'calf_'+q
        m.add(body([(.36, .128, .134), (.4, .146, .152), (.46, .142, .148), (.48, .12, .126)], 8), hexc('b8b2a8'), bevel=.014, xf=X, **FUR)
        for z in (.19, .27, .34): m.add(body([(z, .108, .12), (z+.022, .108, .12)], 8), STRAW*.9, bevel=.004, xf=X, kind='cloth')
    # tunic and jerkin
    m.b = 'pelvis'; m.add(body([(.84, .19, .155), (.96, .205, .165), (1.12, .175, .14)], 10, 2.2), OL*.9, bevel=.01, edge=.05); m.b = skirt(1.08, .48, .62)
    pn = [(-.1, 0), (.1, 0), (.135, -.4), (.12, -.44), (-.12, -.44), (-.135, -.4)]
    for a in (28, 78, 125, -28, -78, -125): bordered(m, pn, R('Z', a)@T(0, -(.165+.03*abs(sin(radians(a)))), 1.1)@R('X', -11), RUST, .022, .25, .024, LEATHER*.7)
    m.b = knots([(1.3, 'spine_02'), (1.14, 'spine_01'), (.98, 'pelvis')])
    m.add(body([(1.02, .185, .15), (1.14, .18, .145), (1.3, .215, .165), (1.44, .235, .165), (1.52, .19, .135), (1.58, .1, .095)], 10, 2.4), HIDE, bevel=.014, edge=.15)
    m.b = 'spine_02'; m.add(body([(1.53, .1, .1, -.01), (1.62, .088, .09, -.01)], 8), RUST*.9, bevel=.008)
    for s in (-1, 1): m.add(plate([(-.085, -.13), (.08, -.13), (.09, .1), (-.07, .11)], .02, .3), HIDE*1.25, bevel=.008, xf=T(s*.1, -.165, 1.4)@R('Z', s*14))
    patch(m, T(.115, -.196, 1.42)@R('Z', 14), .05)
    m.b = 'pelvis'; m.add(body([(1.055, .205, .17), (1.14, .2, .165)], 10, 2.3), LEATHER, bevel=.012); buckle(m, T(0, -.175, 1.098), IRON*1.1)
    for s in (-1, 1): trap(m, T(s*.225, -.13, .93)@R('Z', s*42)@R('X', -8), .85); m.add(box(.03, .03, .09), LEATHER*.8, bevel=.005, xf=T(s*.215, -.12, 1.04))
    m.b = knots([(1.3, 'spine_02'), (1.14, 'spine_01'), (.98, 'pelvis')])
    for i in range(3): e = .035*i; rope(m, [(-.21+e*.6, -.02, 1.56-e*.3), (-.14+e*.8, -.16, 1.5-e), (.02+e*.5, -.215-.006*i, 1.33-e), (.15, -.19, 1.19-e*.4), (.19, -.15, 1.12)], .021)
    # sheath on the back
    m.b = 'cape_01'; m.add(limb((-.24, .36, 1.0), (.1, .365, 1.12), [(0, .012, .03), (.25, .022, .05), (1, .024, .045)], 6), LEATHER*1.4, bevel=.006, grp='Cape')
    # arms
    for s, el, h in ((-1, (-.4, .02, 1.2), (-.47, -.2, .95)), (1, (.4, .03, 1.2), (.48, -.17, .95))):
        sh, el, h, d = arm(m, s, (s*.25, 0, 1.45), el, h, (.098, .088, RUST), (.075, .056, sk)); m.b = 'upperarm_'+LR(s); cuff(m, sh, el, .78, .24, .104, RUST*.8, bevel=.012); m.b = 'lowerarm_'+LR(s)
        m.add(limb(el, h, [(.25, .084, .084), (.9, .068, .068)], 8), LEATHER, bevel=.01)
        for t in (.32, .5, .68): cuff(m, el, h, t, .06, .092-.02*t, STRAW, kind='cloth')
        m.b = 'hand_'+LR(s); fist(m, h-d*.01, LEATHER*.9, .85, d, skin=sk)
        if s < 0: K = frame(h+d*.055, h+d*.055+V((-.05, -.86, .5)))
        else: J = h+d*.06
    # seams, studs and pouches
    m.b = 'spine_02'; stitch(m, [(0, -.178, 1.52), (0, -.185, 1.4), (0, -.178, 1.28)]); studs(m, [(s*x, -.2+.35*x, z) for s in (-1, 1) for x, z in ((.045, 1.5), (.165, 1.49), (.045, 1.29), (.165, 1.29))], .011, IRON*1.6)
    m.b = 'pelvis'
    for a in (140, 180, -140): X = R('Z', a)@T(0, -.2, 1.04); m.add(box(.1, .055, .1, .95), LEATHER*1.35, bevel=.014, xf=X); m.add(box(.108, .062, .05), LEATHER*1.7, bevel=.01, xf=X@T(0, -.002, .032)); studs(m, [tuple(X@V((0, -.036, .015)))], .009, IRON*1.6)
    for s in (-1, 1):
        m.b = 'thigh_'+LR(s); folds(m, V((s*.11, 0, .97)), V((s*.2, 0, .4)), (.5, .62, .75), .125, OL*1.1, g); m.b = 'foot_'+LR(s); stitch(m, [(s*.215-.09, -.12, .1), (s*.225, -.19, .11), (s*.225+.09, -.12, .1)], STRAW*.7)
    # broad knife in the right hand, coiled lasso with a hook in the left
    m.b = 'weapon'; m.j['weapon'] = K@V((0, 0, 0)); G = dict(grp='Weapon')
    m.add(limb((0, 0, -.13), (0, 0, .07), [(0, .03, .024), (.5, .024, .02), (1, .028, .022)], 8), STRAW*.7, bevel=.004, xf=K, kind='leather', **G); m.add(box(.13, .04, .035), IRON*1.2, bevel=.008, xf=K@T(0, 0, .085), **G, **MT)
    m.add(loft([[K@V((x*w+o, y*th, z)) for x, y in ((-1, 0), (0, -1), (1, 0), (0, 1))] for z, w, o, th in ((.1, .034, 0, .013), (.2, .044, .004, .013), (.36, .052, .008, .012), (.48, .036, -.006, .009), (.57, .003, -.03, .002))]), hexc('aeb6c0'), bevel=.005, edge=.4, **G, **MT)
    m.b = 'hand_l'; C = T(*J)@R('X', 78)@R('Y', 8)
    for i in range(3): r = .13+.012*i; rope(m, [C@V((cos(a)*r, sin(a)*r-.06, .012*(i-1)+.006*sin(3*a))) for a in [2*pi*k/8 for k in range(9)]], .015, seg=32)
    rope(m, [tuple(J+V((.02, -.03, -.05))), tuple(J+V((.04, -.04, -.2))), tuple(J+V((.03, -.03, -.3)))], .014)
    m.add(tube([tuple(J+V(p)) for p in ((.03, -.03, -.29), (.03, -.03, -.4), (.035, -.08, -.47), (.035, -.15, -.45), (.035, -.17, -.37))], [.018, .02, .02, .016, .002], 6, 10), IRON*1.2, bevel=.003, **MT)
    # fur cloak, wolf head as a hood
    def back(u, v): a = radians(lerp(-100, 100, u)); r = lerp(.21, .36, v); return V((sin(a)*r*1.15, cos(a)*r*.9+.02, lerp(1.5, .5, v)))
    w = capew(1.5); m.b = w; m.add(sheet(back, 12, 6, .02), hexc('3a4553'), bevel=0, grp='Cape', **FUR)
    rows(m, ((.72, .36, 7, 82, .42, .2, 7), (.9, .34, 8, 90, .42, .2, 8), (1.08, .32, 7, 94, .4, .2, 9), (1.25, .29, 8, 98, .38, .19, 11), (1.4, .26, 7, 100, .36, .19, 14)), fur(), g, w, **FUR)
    rows(m, ((1.55, .2, 11, 128, .27, .15, 36), (1.6, .15, 9, 125, .24, .14, 30)), lambda t, q: mix(hexc('8f9dae'), hexc('d5dce4'), t), g, 'spine_02', grp='Body', **FUR)
    X = visage(m, 1.75, sk, hr, 1.12, 1.15, '4d5a3a', 1.35, eyek=.86); m.add(limb((0, .01, 1.5), (0, 0, 1.64), [(0, .075, .075), (1, .07, .07)], 8), sk*.85, bevel=0)
    for i in range(9): a = lerp(-80, 80, i/8); m.add(leaf(.1-.03*abs(a)/80, .055, .02, .1), hr*g.uniform(1, 1.3), bevel=.003, xf=T(0, .0, 1.675)@R('Z', a)@T(0, -.1+.0002*abs(a), 0)@R('X', -8), kind='cloth')
    for s in (-1, 1): m.add(tube([(s*.004, -.125, 1.69), (s*.035, -.122, 1.687), (s*.06, -.1, 1.655)], [.012, .013, .003], 5, 4), hr*1.2, bevel=0, kind='cloth')
    W1, W2, W3 = hexc('5b6a7d'), hexc('c9d1da'), hexc('414d5c')
    m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.0, -.06, 2.0), (.09, -.06, 1.95), (.15, .03, 1.9), (.16, .08, 1.78), (.12, .17, 1.72), (.0, .2, 1.8), (.07, .13, 1.97), (.0, .06, 2.02), (.15, .0, 1.84), (.12, -.09, 1.86), (0, -.1, 1.9))]), W1, bevel=.012, **FUR)
    m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.075, -.08, 1.93), (.04, -.24, 1.9), (.035, -.24, 1.86), (.08, -.08, 1.86), (0, -.08, 1.98), (0, -.25, 1.905))]), W1*1.2, bevel=.008, **FUR); m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.05, -.235, 1.885), (.09, -.08, 1.89), (.095, -.08, 1.84), (.045, -.225, 1.85))]), W2, bevel=.006, **FUR)
    m.add(ball(.026, .022, .02, 1), hexc('17171b'), bevel=0, xf=T(0, -.25, 1.905))
    for s in (-1, 1):
        m.add(tube([(s*.045, -.145, 1.945), (s*.075, -.1, 1.945)], [.007, .005], 4, 2), W3*.5, bevel=0)
        m.add(hull([V((s*x, y, z)) for x, y, z in ((.05, .0, 1.97), (.14, .02, 1.93), (.1, .07, 1.95), (.12, .0, 2.12), (.09, -.03, 1.96))]), W3, bevel=.006, **FUR); m.add(hull([V((s*x, y, z)) for x, y, z in ((.07, -.025, 1.98), (.125, -.01, 1.96), (.118, -.012, 2.08), (.095, -.0, 1.97))]), W2*.8, bevel=.003, **FUR)
        for a, z, l in ((62, 1.84, .24), (85, 1.82, .27), (108, 1.82, .27), (74, 1.72, .22), (98, 1.7, .22)): m.add(leaf(l, .11, .024, .05), lambda f: mix(W1, W2, max(0, (1.75-f.calc_center_median().z)*4)), bevel=.004, xf=R('Z', s*a)@T(0, -.155, z)@R('X', -10), **FUR)
    m.b = 'head'
    for a, z, l in ((180, 1.95, .3), (150, 1.92, .28), (-150, 1.92, .28), (125, 1.88, .28), (-125, 1.88, .28), (165, 1.8, .28), (-165, 1.8, .28)): m.add(leaf(l, .15, .028, .02), mix(W1, W3, .5), bevel=.005, xf=R('Z', a)@T(0, -.165, z)@R('X', -16), **FUR)
    return m.finish()

def lekar():
    m = Model('SM_Lekar'); m.seg = 2; g = random.Random(12); joints(m, .9, 1.04, 1.2, 1.5); PLUM, CREAM, BRASS, PEW, sk, hr = hexc('4f2c4a'), hexc('cfc0a2'), hexc('8d6f38'), hexc('5f5a58'), hexc('d9a284'), hexc('8e8d90'); K = dict(kind='cloth')
    for s in (-1, 1):
        q, X = leg(m, s, hexc('3c332e'), (.15, .15, .125), .13, .24, .92, .47); F = boot(m, q, X, s, hexc('4d3a2e'), ((.1, .11, .125), (.24, .125, .135), (.36, .145, .152)), 1.18); m.b = 'calf_'+q
        m.add(body([(.33, .152, .16), (.39, .158, .166)], 8), hexc('4d3a2e')*1.3, bevel=.012, xf=X); m.b = 'foot_'+q; m.add(hull([V(p) for p in ((-.1, -.245, .03), (.1, -.245, .03), (-.112, -.15, .03), (.112, -.15, .03), (-.085, -.235, .09), (.085, -.235, .09), (-.095, -.13, .135), (.095, -.13, .135))]), PEW*1.3, bevel=.012, xf=F, edge=.4, **MT)
    # robe, then the split apron over it
    m.b = skirt(1.0, .7, .6); m.add(body([(.36, .36, .3), (.6, .335, .28), (.84, .31, .265), (1.0, .285, .245)], 12, 2.2), PLUM, bevel=.01, edge=.05, **K); m.add(body([(.355, .368, .308), (.4, .364, .304)], 12, 2.2), BRASS, bevel=.008, **MT)
    for back in (0, 1):
        for s in (-1, 1):
            def ap(u, v): a = radians(lerp(3, 62, u)); r = lerp(.295, .385, v); return V((s*sin(a)*r*1.02, -cos(a)*r*.86, lerp(1.0, .32, v)))@(R('Z', 180*back).to_3x3().transposed() if back else Matrix.Identity(3))
            m.add(sheet(ap, 5, 8, .026), lambda f: CREAM*(.8 if g.random() < .06 else 1), bevel=0, grad=(.8, 1.05), jit=.03, **K); m.add(sheet(lambda u, v: ap(u, lerp(.88, 1.005, v)), 5, 1, .036), PLUM*1.15, bevel=0, **K)
    m.b = knots([(1.24, 'spine_02'), (1.08, 'spine_01'), (.94, 'pelvis')])
    m.add(body([(.92, .29, .25), (1.04, .3, .262, -.012), (1.18, .3, .25, -.01), (1.32, .285, .21), (1.42, .22, .17), (1.5, .12, .11)], 12, 2.3), PLUM*1.05, bevel=.014, edge=.05, **K)
    m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.2, -.225, .98), (.215, -.215, 1.12), (.14, -.205, 1.34), (.05, -.27, 1.0), (.06, -.275, 1.14), (.05, -.24, 1.34), (.15, -.15, 1.2), (.13, -.13, 1.36))]), CREAM*1.05, bevel=.014, edge=.05, **K)
    m.b = 'spine_02'; patch(m, T(0, -.262, 1.235)@R('X', 5), .078)
    m.add(body([(1.4, .15, .135, -.01), (1.47, .125, .12, -.01), (1.53, .115, .115, -.01)], 10), PEW, bevel=.006, kind='metal')
    m.b = 'pelvis'; m.add(body([(.945, .318, .276, -.006), (1.035, .318, .278, -.008)], 12, 2.3), LEATHER, bevel=.012); buckle(m, T(0, -.288, .99), BRASS*1.15, 1.15)
    # potions on the left, satchel on the right, blanket behind
    for i, c in enumerate(('3f8a2c', 'd68a1a', 'b0261c')):
        a = radians(24+17*i); X = T(sin(a)*.345, -cos(a)*.315, .93)@R('Z', math.degrees(a)); m.add(lathe([(.036, -.075), (.042, -.06), (.042, .02), (.018, .05), (.018, .085)], 8), hexc(c), bevel=.005, xf=X, kind='plain', edge=.4); m.add(lathe([(.02, .08), (.018, .115)], 8), STRAW*.8, bevel=.003, xf=X); m.add(lathe([(.047, -.04), (.047, -.005)], 8), LEATHER*1.2, bevel=.004, xf=X)
    m.b = lambda co: {'pelvis': .6, 'thigh_r': .4}; X = T(-.36, -.1, .78)@R('Z', -62)@R('X', -4); m.add(box(.29, .13, .25, .96), LEATHER*1.35, bevel=.022, xf=X); m.add(box(.31, .15, .14, .95), LEATHER*1.65, bevel=.018, xf=X@T(0, -.006, .075)); m.add(box(.07, .17, .07), BRASS*1.1, bevel=.008, xf=X@T(0, -.006, .015), **MT)
    for i in range(2): m.add(lathe([(.045, -.05), (.05, -.045), (.05, .05), (.045, .055)], 10), CLOTHW*1.15, bevel=.004, xf=X@T(-.06+.11*i, 0, .17)@R('X', 70), **K)
    m.b = knots([(1.2, 'spine_02'), (1.0, 'spine_01'), (.8, 'pelvis')]); m.add(tube([(-.33, -.13, .9), (-.17, -.285, 1.08), (.05, -.29, 1.25), (.2, -.17, 1.42), (.2, .02, 1.47), (.05, .23, 1.32), (-.17, .26, 1.12), (-.35, .06, .9)], [.036, .036], 4, 24, .35, up=(0, 1, 0)), LEATHER*1.5, bevel=.004)
    m.b = 'spine_01'; m.add(limb((-.27, .335, 1.05), (.27, .335, 1.05), [(0, .1, .1), (.03, .108, .108), (.97, .108, .108), (1, .1, .1)], 12, 2), hexc('ad7f28'), bevel=.01, **K)
    for s in (-1, 1): m.add(limb((s*.13-.025, .335, 1.05), (s*.13+.025, .335, 1.05), [(0, .117, .117), (1, .117, .117)], 12, 2), LEATHER*1.3, bevel=.006)
    # shoulder cape and pauldron
    m.b = lambda co: (lambda t: {'spine_02': 1-t, 'upperarm_'+('l' if co.x > 0 else 'r'): t})(max(0, min(.45, (abs(co.x)-.16)*2.2)))
    def cp(u, v): a = radians(lerp(-140, 140, u)); r = lerp(.13, .385, v**.75); return V((sin(a)*r*1.06, cos(a)*r*.8+.02, lerp(1.545, 1.27, v**1.35)+.03*abs(sin(a))*v))
    m.add(sheet(cp, 16, 4, .028), PLUM*1.25, bevel=0, grad=(.75, 1.15), **K); trim(m, [cp(i/16, 1) for i in range(17)], .014, BRASS, seg=32)
    m.b = 'spine_02'
    def col(u, v): a = radians(lerp(-135, 135, u)); r = lerp(.13, .165, v); return V((sin(a)*r, cos(a)*r*.95+.01, lerp(1.52, 1.63, v)))
    m.add(sheet(col, 10, 1, .024), PLUM*1.35, bevel=0, **K); trim(m, [col(i/10, 1) for i in range(11)], .012, BRASS, seg=20)
    m.b = lambda co: {'spine_02': .5, 'upperarm_l': .5}; P = T(.33, -.01, 1.42)@R('Y', 24)
    for z, r in ((-.07, 1), (.0, .92)): m.add(body([(z, .165*r, .17*r), (z+.07, .145*r, .15*r), (z+.12, .075*r, .08*r)], 7, 2.8), PEW*1.35, bevel=.014, xf=P, edge=.4, **MT)
    for s, el, h in ((-1, (-.47, .0, 1.12), (-.52, -.22, .92)), (1, (.47, .02, 1.12), (.53, -.17, .88))):
        sh, el, h, d = arm(m, s, (s*.3, 0, 1.37), el, h, (.12, .105, PEW), (.098, .078, sk)); q = LR(s); m.b = 'upperarm_'+q
        for t in (.3, .48): cuff(m, sh, el, t, .14, .124, PEW*1.2, .13, bevel=.008, kind='metal')
        cuff(m, sh, el, .68, .3, .128, PLUM*1.3, bevel=.016, kind='cloth'); m.b = 'lowerarm_'+q
        for t in (.18, .33, .48, .63): cuff(m, el, h, t, .15, .102-.022*t, CLOTHW*1.1, .098-.022*t, kind='cloth')
        cuff(m, el, h, .76, .2, .094, LEATHER*1.2, .084); m.b = 'hand_'+q
        if s < 0: fist(m, h, LEATHER*1.15, .95, d); W = h+d*.06
        else: openhand(m, h, d, LEATHER*1.15, 1.12)
    # stitches on the apron, studs on the pauldron, stains, keys and scissors
    m.b = 'spine_02'; stitch(m, [(-.13, -.235, 1.35), (0, -.262, 1.35), (.13, -.235, 1.35)], PLUM*1.6); studs(m, [(.42+.05*cos(t), -.13, 1.4+.05*sin(t)) for t in (.3, 1.6, 2.8)], .011, PEW*2)
    m.b = skirt(1.0, .7, .6)
    m.b = 'pelvis'
    for k in range(3): m.add(tube([(-.13+.022*k, -.285, .95), (-.135+.03*k, -.3, .86-.015*k)], [.006, .008], 5, 2), BRASS*1.3, bevel=0, **MT)
    m.add(tube([(-.14+.025*cos(t), -.292, .955+.025*sin(t)) for t in [2*pi*i/8 for i in range(9)]], [.004, .004], 4, 16), BRASS*1.4, bevel=0, **MT)
    # staff with a lantern
    m.b = 'weapon'; m.j['weapon'] = W; X = T(W.x, W.y, 0); G = dict(grp='Weapon')
    m.add(lathe([(.034, .1), (.03, .8), (.034, 1.78)], 8), hexc('5f3a26'), bevel=.004, xf=X, **G); m.add(lathe([(.03, .02), (.05, .05), (.046, .15), (.038, .17)], 8), PEW*1.2, bevel=.007, xf=X, **G, **MT); m.add(lathe([(.035, 1.8), (.055, 1.83), (.055, 1.88), (.03, 1.92)], 6), BRASS*1.3, bevel=.006, xf=X, **G, **MT)
    for z in (.62, 1.25): m.add(lathe([(.044, z), (.044, z+.05)], 8), PEW*1.2, bevel=.006, xf=X, **G, **MT)
    m.add(box(.085, .085, .08), PEW*1.1, bevel=.01, xf=X@T(0, 0, 1.755), **G, **MT); m.add(tube([(0, 0, 1.75), (-.02, -.12, 1.81), (-.02, -.22, 1.83), (-.02, -.265, 1.78), (-.02, -.25, 1.735)], [.024, .022, .02, .018, .012], 6, 10), PEW*1.2, bevel=.003, xf=X, **G, **MT)
    L = X@T(-.02, -.25, 0); m.add(lathe([(.012, 1.74), (.03, 1.7), (.095, 1.645), (.085, 1.63)], 6), PEW*.9, bevel=.006, xf=L, **G, **MT); m.add(lathe([(.062, 1.47), (.075, 1.63)], 6), glowc('d9780c', 'ffd676'), 'Glow', bevel=0, xf=L, edge=0, **G); m.add(lathe([(.05, 1.425), (.09, 1.45), (.085, 1.48)], 6), PEW*.9, bevel=.006, xf=L, **G, **MT)
    for i in range(6): a = 2*pi*(i+.5)/6; m.add(limb((cos(a)*.068, sin(a)*.068, 1.47), (cos(a)*.08, sin(a)*.08, 1.635), [(0, .008, .008), (1, .008, .008)], 4), BRASS*.9, bevel=0, xf=L, **G, **MT)
    # head: bald crown, side hair, moustache, spectacles
    X = visage(m, 1.7, sk, hr*1.2, 1.35, 1.5, '4a5a60', 1.9, 'b06a5a', wide=1.1); m.add(limb((0, .01, 1.48), (0, 0, 1.6), [(0, .1, .1), (1, .1, .1)], 8), sk*.85, bevel=0)
    m.add(ball(.128, .135, .125, 2), sk*1.05, bevel=0, smooth=True, xf=T(0, .015, 1.765), kind='plain')
    for a, z, k in ((78, 1.76, 1), (105, 1.75, 1.1), (132, 1.72, 1.1), (160, 1.7, 1.05), (92, 1.68, .9), (120, 1.665, 1), (148, 1.65, 1)):
        for s in (-1, 1): m.add(ball(.06*k, .04, .055*k, 1), hr*g.uniform(.85, 1.15), bevel=.004, xf=T(0, .015, 0)@R('Z', s*a)@T(0, -.142, z), **K)
    for s in (-1, 1):
        m.add(tube([(s*.004, -.142, 1.655), (s*.05, -.152, 1.655), (s*.1, -.135, 1.63), (s*.145, -.1, 1.655)], [.022, .032, .026, .003], 6, 8), hr*1.25, bevel=.003, **K)
        m.add(tube([(s*.055+cos(t)*.041, -.143-.0*cos(t), 1.7+sin(t)*.038) for t in [2*pi*i/10 for i in range(11)]], [.0065, .0065], 4, 20), BRASS*1.5, bevel=0, **MT); m.add(tube([(s*.096, -.135, 1.705), (s*.135, -.06, 1.71), (s*.142, .0, 1.71)], [.005, .005], 4, 4), BRASS*1.4, bevel=0, **MT)
    m.add(tube([(-.016, -.147, 1.705), (0, -.155, 1.712), (.016, -.147, 1.705)], [.006, .006], 4, 3), BRASS*1.4, bevel=0, **MT)
    return m.finish()

def sabre(m, X, grp, IND, COP):
    """grip at the origin, blade along +Z curving to +X"""
    K = dict(grp=grp); m.add(limb((0, 0, -.12), (0, 0, .07), [(0, .022, .026), (.5, .026, .03), (1, .022, .026)], 8), IND, bevel=.004, xf=X, kind='cloth', **K); m.add(ball(.04, sub=1), COP, bevel=.005, xf=X@T(0, 0, -.145), **K, **MT)
    m.add(tube([(-.1, 0, .05), (-.05, 0, .085), (.05, 0, .085), (.1, 0, .12), (.115, 0, .165)], [.004, .022, .024, .018, .003], 6, 10), COP, bevel=.003, xf=X, **K, **MT)
    L = [(.09, 0, .034), (.25, -.012, .04), (.42, -.005, .046), (.58, .03, .05), (.72, .09, .04), (.86, .175, .003)]
    m.add(loft([[V((o-w, 0, z)), V((o+w*.1, -.011, z)), V((o+w, 0, z-.02)), V((o+w*.1, .011, z))] for z, o, w in L]), hexc('b4bac6'), bevel=.004, xf=X, edge=.5, **K, **MT)
def rubaka():
    m = Model('SM_Rubaka'); m.seg = 2; g = random.Random(13); joints(m); IND, SAF, BLK, BLU, COP, sk, hr, RED = hexc('27305f'), hexc('c98a1e'), hexc('26262b'), hexc('46526a'), hexc('b0653a'), hexc('c68e62'), hexc('1a1a20'), hexc('5a2a22'); m.j['plume'] = (0, .1, 1.98); K = dict(kind='cloth')
    for s in (-1, 1):
        q, X = leg(m, s, IND, (.15, .17, .15), .12, .22, 1.0, .52, .44); m.b = lambda co, q=q: (lambda t: {'thigh_'+q: 1-t, 'calf_'+q: t})(max(0, min(1, (.6-co.z)/.12)))
        m.add(limb((s*.14, 0, 1.0), (s*.215, 0, .43), [(0, .13, .15), (.25, .15, .16), (.5, .175, .18), (.75, .178, .182), (.92, .14, .15), (1, .1, .11)], 10), IND*1.1, bevel=.012, **K); folds(m, V((s*.14, 0, 1.0)), V((s*.215, 0, .43)), (.8,), .172, IND*1.15, g)
        F = boot(m, q, X, s, RED, ((.1, .085, .098), (.26, .092, .102), (.42, .108, .114)), .95, sole=STRAW*.6); m.b = 'calf_'+q; m.add(body([(.4, .116, .124), (.455, .122, .13)], 8), RED*1.4, bevel=.012, xf=X); m.add(plate([(-.036, .14), (.036, .14), (.052, .38), (.036, .42), (-.036, .42), (-.052, .38)], .026, .3), BLU*1.3, bevel=.008, xf=X@T(0, -.1, 0), edge=.4, **MT)
    m.b = 'pelvis'; m.add(body([(.86, .18, .15), (.97, .2, .16), (1.12, .16, .13)], 10, 2.2), IND*.9, bevel=.01, **K)
    # jacket: skirt, body, quilting
    m.b = skirt(1.1, .4, .5)
    for a in (35, 88, 140, -35, -88, -140): bordered(m, [(-.09, 0), (.09, 0), (.12, -.24), (-.12, -.24)], R('Z', a)@T(0, -(.18+.03*abs(sin(radians(a)))), 1.1)@R('X', -13), BLK, .022, .25, .02, SAF)
    m.b = knots([(1.32, 'spine_02'), (1.18, 'spine_01'), (1.02, 'pelvis')])
    J = [(1.08, .155, .125), (1.2, .165, .13), (1.34, .215, .16), (1.47, .235, .155), (1.55, .16, .115), (1.6, .085, .085)]; m.add(body(J, 12, 2.3), BLK, bevel=.012, edge=.15, kind='leather')
    def on(a, z):
        for p, q in zip(J, J[1:]):
            if z <= q[0]: t = (z-p[0])/(q[0]-p[0]); a = radians(a); return V((sin(a)*lerp(p[1], q[1], t)*1.03, -cos(a)*lerp(p[2], q[2], t)*1.03, z))
        return V((0, 0, z))
    for d in (-1, 1):
        for a0 in range(-150, 180, 30): m.add(tube([on(a0+d*k*15, 1.2+k*.05) for k in range(7)], [.0045, .0045], 4, 6), SAF*.75, bevel=0, **K)
    for s in (-1, 1): bordered(m, [(-.075, -.05), (.07, -.07), (.075, .02), (-.06, .06)], T(s*.115, -.13, 1.27)@R('Z', s*38), BLU, .02, .2, .016, SAF)
    m.b = 'spine_02'; patch(m, T(0, -.175, 1.43)@R('X', 4), .056)
    def col(u, v): a = radians(lerp(-155, 155, u)); r = lerp(.105, .13, v); return V((sin(a)*r, cos(a)*r*.95+.005, lerp(1.54, 1.66-.05*abs(2*u-1)**4, v)))
    m.add(sheet(col, 10, 1, .022), BLK*1.2, bevel=0, kind='leather'); trim(m, [col(0, 0), col(0, 1)]+[col(i/10, 1) for i in range(1, 10)]+[col(1, 1), col(1, 0)], .0125, SAF, seg=26)
    # sash with tails on the left
    m.b = 'pelvis'
    for i, z in enumerate((1.055, 1.1, 1.145, 1.19)): m.add(body([(z, .19-.004*i, .162), (z+.032, .204-.004*i, .176), (z+.066, .19-.004*i, .16)], 14, 2.2), IND*(1.15+.14*(i % 2)), bevel=.008, xf=R('Y', 3-3*i), **K)
    m.b = skirt(1.12, .75, .55)
    for a, L, w in ((28, .5, .055), (62, .66, .062)): bordered(m, [(-w, 0), (w, 0), (w*1.5, -L+.09), (0, -L), (-w*1.5, -L+.09)], R('Z', a)@T(0, -.19, 1.12)@R('X', -13), IND*1.25, .022, .15, .024, SAF)
    # crossed scabbards
    m.b = 'pelvis'
    for s in (-1, 1): m.add(tube([(s*.09, .17+.02*s, 1.24), (-s*.02, .2+.02*s, 1.06), (-s*.12, .215+.02*s, .9), (-s*.25, .2, .77)], [.032, .034, .03, .014], 6, 10, .6, up=(0, 1, 0)), RED*1.3, bevel=.004); m.add(tube([(s*.095, .17+.02*s, 1.255), (s*.065, .178+.02*s, 1.205)], [.042, .042], 6, 2, .7, up=(0, 1, 0)), COP, bevel=.004, **MT); m.add(tube([(-s*.21, .206, .805), (-s*.262, .2, .762)], [.028, .012], 6, 2, .7, up=(0, 1, 0)), COP, bevel=.003, **MT)
    # layered pauldron on the left only
    m.b = lambda co: {'spine_02': .4, 'upperarm_l': .6}
    for i, (z, r) in enumerate(((-.13, .82), (-.06, .95), (.02, 1.05))): P = T(.285+.02*(2-i), 0, 1.47)@R('Y', 28); bs = [(z, .115*r, .125*r), (z+.05, .108*r, .118*r), (z+.09, .06*r, .07*r)]; m.add(body(bs, 7, 2.8), BLU*(1.1+.12*i), bevel=.01, xf=P, edge=.4, **MT); m.add(body([(z-.016, .122*r, .132*r), (z+.012, .122*r, .132*r)], 7, 2.8), COP, bevel=.007, xf=P, edge=.4, **MT)
    for s, el, h in ((-1, (-.4, .03, 1.24), (-.46, -.2, 1.02)), (1, (.4, .03, 1.24), (.46, -.2, 1.02))):
        sh, el, h, d = arm(m, s, (s*.245, 0, 1.48), el, h, (.092, .07, sk), (.074, .052, sk)); q = LR(s); m.b = 'upperarm_'+q; m.add(ball(.098, .1, .105, 2), sk, bevel=0, xf=T(*sh), smooth=True); m.add(limb(sh, el, [(.25, .07, .07), (.5, .088, .092), (.8, .068, .07)], 10, 2), sk*1.03, bevel=.004, edge=.03)
        m.b = 'lowerarm_'+q; m.add(limb(el, h, [(.12, .086, .086), (.72, .068, .068)], 8), RED*1.2, bevel=.01); m.add(limb(el, h, [(.1, .092, .092), (.2, .094, .094)], 8), RED*1.6, bevel=.006); m.add(limb(el, h, [(.64, .076, .076), (.74, .076, .076)], 8), RED*1.6, bevel=.006)
        O = frame(el, h); m.add(plate([(-.03, .05), (.03, .05), (.036, .2), (-.036, .2)], .02, .3), BLU*1.35, bevel=.006, xf=O@R('Z', 180 if s < 0 else 0)@T(0, -.07, 0), edge=.4, **MT); cuff(m, el, h, .82, .2, .06, CLOTHW, kind='cloth')
        m.b = 'hand_'+q; fist(m, h, CLOTHW*.95, .8, d, skin=sk); m.b = 'weapon' if s < 0 else 'hand_l'; W = h+d*.05; X = frame(W, W+V((s*.18, -.72, .62)))@R('Z', 90 if s > 0 else 90)
        if s < 0: m.j['weapon'] = W
        sabre(m, X, 'Weapon' if s < 0 else 'Body', IND*1.3, COP)
    m.b = 'spine_02'; studs(m, [(.33+.03*i, -.105, 1.53-.05*i) for i in range(3)], .012, COP*1.4)
    for s in (-1, 1): m.b = 'lowerarm_'+LR(s); buckle(m, T(s*.44, -.14, 1.13)@R('X', 40), COP, .32)
    m.b = 'calf_l'; [strap(m, (s*.215-.1, -.03, z), (s*.215+.1, -.03, z), RED*1.7, .013) for s in (1,) for z in (.2, .3)]; m.b = 'calf_r'; [strap(m, (-.215-.1, -.03, z), (-.215+.1, -.03, z), RED*1.7, .013) for z in (.2, .3)]
    # head: shaved sides, topknot
    X = visage(m, 1.81, sk, hr, 1.2, 1, '3d2c20', 1.5, eyek=.86); m.b = 'head'; m.add(limb((0, .01, 1.55), (0, 0, 1.69), [(0, .072, .072), (1, .066, .066)], 8), sk*.88, bevel=0)
    m.add(ball(.127, .138, .12, 2), sk*.55, bevel=0, xf=T(0, .02, 1.87), smooth=True, kind='plain'); m.add(tube([(-.075, -.127, 1.872), (-.06, -.137, 1.84)], [.004, .003], 4, 2), hexc('e6b795'), bevel=0)
    for k in range(-3, 4): m.add(tube([(k*.024, -.118, 1.915), (k*.03, -.06, 1.985), (k*.024, .04, 2.0), (k*.008, .1, 1.985)], [.016, .03, .03, .018], 5, 8, .8), hr*(1.4+.2*(k % 2)), bevel=.003, **K)
    m.add(tube([(0, .075, 1.985), (0, .125, 2.02)], [.042, .042], 8, 2), IND*1.5, bevel=.004, **K); m.b = lambda co: (lambda t: {'head': 1-t, 'plume': t})(max(0, min(1, (co.y-.1)/.08)))
    for dx, k, L in ((0, 1, 0), (-.035, .8, .03), (.035, .8, .05)): m.add(tube([(dx*.3, .11, 2.015), (dx, .19, 2.05), (dx*1.2, .27, 1.96), (dx*1.1, .28, 1.8+L), (dx*.8, .25, 1.64+L), (0, .24, 1.46+L)], [.03*k, .06*k, .066*k, .06*k, .046*k, .003], 6, 12), hr*(1.35+.25*(dx != 0)), bevel=.006, **K)
    return m.finish()

def hands_staff(m, sh, R_, L_, up, lo, fc, k=.85, lk=1, skin=None):
    """right hand closed round a staff, left hand open; returns where the staff goes"""
    out = {}
    for s, (el, h) in ((-1, R_), (1, L_)):
        a, e, w, d = arm(m, s, (s*sh[0], sh[1], sh[2]), el, h, up, lo); m.b = 'hand_'+LR(s); out[s] = (a, e, w, d)
        if s < 0: fist(m, w, fc, k, d, skin=skin)
        else: openhand(m, w, d, fc, lk, skin)
    return out
def top():
    m = Model('SM_Top'); m.seg = 2; g = random.Random(21); joints(m, .92, 1.05, 1.2, 1.52, (1.42, .2)); m.j['head'] = (0, -.05, 1.52); m.j['hat'] = (0, 0, 1.78)
    sk, MUD, OLI, HR, BK = hexc('868a52'), hexc('4a3527'), hexc('5c5f2a'), hexc('1f3b26'), hexc('4b3424'); K = dict(kind='cloth'); reed = lambda t, q: mix(mix(hexc('474a1f'), hexc('7a7634'), q), hexc('9a8c48'), t*.35)
    for s in (-1, 1):
        q, X = leg(m, s, sk, (.1, .075, .055), .11, .2, .95, .48, .14); F = X@R('Z', s*10); m.b = 'foot_'+q
        m.add(hull([V(p) for p in ((-.07, .1, 0), (.07, .1, 0), (-.06, .1, .09), (.06, .1, .09), (-.105, -.16, 0), (.105, -.16, 0), (-.09, -.15, .06), (.09, -.15, .06), (-.045, .02, .17), (.045, .02, .17))]), sk, bevel=.014, xf=F)
        for i in range(5): m.add(ball(.026-.002*abs(i-1), .042, .024, 1), sk*1.08, bevel=0, xf=F@T(s*(-.085+.042*i), -.185+.012*abs(i-1), .026)); m.add(ball(.012, .012, .008, 1), hexc('3c3a26'), bevel=0, xf=F@T(s*(-.085+.042*i), -.222+.012*abs(i-1), .036))
        m.b = 'calf_'+q; rope(m, [tuple(X@V((cos(t)*.082, sin(t)*.082+.005, .13+.016*t))) for t in [k*.8 for k in range(20)]], .012, hexc('8a7a44'), seg=60)
    # layered ragged dress
    m.b = skirt(1.06, .85, .55); gown(m, 1.06, .14, .185, .4, MUD, g, .16, 11, .02, 44, 8); gown(m, 1.07, .42, .2, .37, MUD*1.35, g, .22, 8, .022, 40, 6)
    for a in (-35, 20, 95, -100, 160): m.add(leaf(g.uniform(.5, .75), .15, .02, .05), MUD*g.uniform(1.4, 1.8), bevel=.004, xf=R('Z', a)@T(0, -.21, 1.05)@R('X', -13), **K)
    m.b = knots([(1.28, 'spine_02'), (1.12, 'spine_01'), (.98, 'pelvis')]); m.add(body([(.98, .19, .16), (1.1, .175, .15), (1.26, .2, .16), (1.4, .2, .155, .01), (1.48, .13, .12, -.01), (1.55, .08, .085, -.04)], 12, 2.2), MUD*1.15, bevel=.012, **K); stitch(m, [(0, -.165, 1.4), (0, -.17, 1.28), (0, -.158, 1.14)], hexc('8a7a44'), .006, .045)
    # belt of roots, pike skull, jars
    m.b = 'pelvis'
    for k in range(3): rope(m, [tuple(V((sin(t)*.215, -cos(t)*.18, 1.06+.028*sin(t*2+k*2.1)+.012*k))) for t in [2*pi*i/12 for i in range(13)]], .02, BK*1.5, seg=48)
    m.b = lambda co: {'pelvis': .5, 'thigh_r': .5}; X = T(-.13, -.225, 1.0)@R('Y', 24)@R('X', -12); m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.03, .01, .02), (.05, -.01, -.05), (.042, -.03, -.09), (.02, -.02, -.25), (.012, .0, -.26), (.03, .015, -.1))]), hexc('cbb98c'), bevel=.006, xf=X, kind='plain')
    for s in (-1, 1):
        m.add(ball(.016, .01, .02, 1), hexc('1c1610'), bevel=0, xf=X@T(s*.03, -.034, -.065), kind='plain')
        for i in range(5): m.add(tube([(s*(.032-.004*i), -.018, -.13-.026*i), (s*(.036-.004*i), -.045, -.135-.026*i)], [.006, .001], 4, 1), hexc('e2d5ac'), bevel=0, xf=X, kind='plain')
    m.b = lambda co: {'pelvis': .5, 'thigh_l': .5}
    for x, k in ((.1, 1), (.2, .8)): X = T(x, -.225+.02*(x > .15), .9)@S(k); m.add(lathe([(.03, -.075), (.066, -.04), (.07, .01), (.05, .045), (.036, .055), (.05, .075)], 10), hexc('8a4a2c'), bevel=.005, xf=X, kind='leather'); [m.add(tube([tuple(X@V((cos(a)*r, sin(a)*r, z))) for r, z in ((.036, .06), (.073, .0), (.03, -.075))], [.006, .006], 4, 4), STRAW*.7, bevel=0, **K) for a in [2*pi*i/6 for i in range(6)]]; rope(m, [tuple(X@V((0, 0, .07))), (x, -.2, 1.05)], .009, STRAW*.7)
    # reed cloak, moss collar
    def back(u, v): a = radians(lerp(-104, 104, u)); r = lerp(.19, .38, v); return V((sin(a)*r*1.15, cos(a)*r*.95+.02, lerp(1.42, .3, v)))
    w = capew(1.42); m.b = w; m.add(sheet(back, 14, 7, .02), hexc('33361a'), bevel=0, grp='Cape', **K)
    rows(m, ((.62, .4, 11, 96, .46, .11, 6), (.8, .38, 12, 98, .46, .11, 7), (.98, .35, 12, 102, .44, .11, 8), (1.15, .31, 12, 106, .42, .11, 10), (1.3, .27, 12, 110, .36, .11, 13)), reed, g, w, .022, .04, wob=5, **K)
    rows(m, ((1.42, .22, 15, 135, .27, .1, 34), (1.47, .16, 13, 135, .22, .1, 34)), reed, g, 'spine_02', .022, .05, grp='Body', wob=5, **K)
    m.b = 'spine_02'
    for i in range(20): a = radians(180+lerp(-140, 140, i/19)); m.add(leaf(g.uniform(.08, .15), .1, .03, .1), mix(hexc('5d6b1e'), hexc('8a9230'), g.random()), bevel=.004, xf=T(sin(a)*.17, -cos(a)*.15+.02, 1.5+g.uniform(-.02, .02))@R('Z', math.degrees(a))@R('X', -48), kind='plain')
    # the toad on the left shoulder
    X = T(.285, .0, 1.5)@R('Z', 12); GR = hexc('56682c'); m.b = lambda co: {'spine_02': .8, 'upperarm_l': .2}
    m.add(ball(.105, .125, .08, 2), lambda f: mix(GR, hexc('a3a05c'), max(0, -f.normal.z*1.5-f.normal.y*.6)), bevel=0, xf=X, kind='plain'); m.add(ball(.09, .085, .065, 2), lambda f: mix(GR*1.1, hexc('b0aa66'), max(0, -f.normal.z*2)), bevel=0, xf=X@T(0, -.1, .035), kind='plain'); m.add(tube([(-.075, -.13, .025), (0, -.19, .015), (.075, -.13, .025)], [.004, .006, .004], 4, 6), GR*.4, bevel=0, xf=X)
    for s in (-1, 1): m.add(ball(.03, sub=2), GR*1.2, bevel=0, xf=X@T(s*.052, -.105, .09), kind='plain'); m.add(ball(.02, .012, .014, 1), hexc('d0a52a'), bevel=0, xf=X@T(s*.058, -.128, .09), kind='plain'); m.add(tube([(s*.07, -.06, 0), (s*.11, -.1, -.04), (s*.1, -.14, -.07)], [.032, .024, .018], 6, 4), GR, bevel=0, xf=X, kind='plain'); m.add(tube([(s*.08, .06, 0), (s*.14, .02, -.02), (s*.11, .09, -.07)], [.045, .036, .02], 6, 4), GR*.95, bevel=0, xf=X, kind='plain')
    for i in range(14): a = 2.4*i; m.add(ball(.011, sub=1), GR*1.35, bevel=0, xf=X@T(cos(a)*.07*(i/14)**.5, sin(a)*.09*(i/14)**.5+.01, .072-.03*(i/14)), kind='plain')
    A = hands_staff(m, (.21, 0, 1.36), ((-.36, .02, 1.14), (-.45, -.23, .95)), ((.37, .02, 1.13), (.46, -.2, .9)), (.07, .05, sk), (.047, .036, sk), sk, .82, 1.2)
    for s, (a, e, h, d) in A.items():
        m.b = lambda co, q=LR(s): (lambda t: {'upperarm_'+q: 1-t, 'lowerarm_'+q: t})(max(0, min(1, (1.2-co.z)/.1))); X = frame(a, e); L = (e-a).length
        def sl(u, v, X=X, L=L): t = 2*pi*u; r = lerp(.085, .14, v)*(1+.06*sin(5*t)*v); return X@V((cos(t)*r, sin(t)*r, L*lerp(-.05, 1.25+.18*(int(round(u*18)) % 2), v)))
        m.add(sheet(sl, 18, 5, .018), MUD*1.2, bevel=0, **K)
    # staff: a twisted root holding a glass float
    W = A[-1][2]+A[-1][3]*.05; m.b = 'weapon'; m.j['weapon'] = W; X = T(W.x, W.y, 0); G = dict(grp='Weapon'); ST = [(.02, 0, .02), (-.02, .01, .3), (.03, -.01, .55), (0, 0, .8), (0, 0, 1.05), (.03, .01, 1.25), (-.02, 0, 1.45), (.01, 0, 1.6)]
    for o in (0, 2.1, 4.2): m.add(tube([(x+.02*cos(o+z*7), y+.02*sin(o+z*7), z) for x, y, z in ST], [.026, .032, .03, .026, .026, .03, .032, .036], 6, 22), BK*(1.1+.15*(o > 2)), bevel=0, xf=X, kind='leather', **G)
    for i in range(3): a = 2*pi*i/3+.5; m.add(tube([(cos(a)*.02, sin(a)*.02, 1.55), (cos(a)*.12, sin(a)*.12, 1.62), (cos(a)*.155, sin(a)*.155, 1.75), (cos(a)*.1, sin(a)*.1, 1.86), (cos(a+.4)*.15, sin(a+.4)*.15, 1.95)], [.034, .034, .028, .02, .003], 6, 12), BK*1.25, bevel=0, xf=X, kind='leather', **G)
    m.add(ball(.095, sub=2), glowc('2f6a48', '8fd6a2'), 'Glow', bevel=0, xf=X@T(0, 0, 1.74), smooth=True, **G)
    for i in range(3): rope(m, [tuple(X@T(0, 0, 1.74)@R('Z', 60*i)@V((cos(t)*.1, 0, sin(t)*.1))) for t in [2*pi*k/10 for k in range(11)]], .007, STRAW*.7, seg=30, **G)
    for z in (.72, 1.12): rope(m, [tuple(X@V((cos(t)*.045, sin(t)*.045, z+.007*t))) for t in [k*.8 for k in range(20)]], .009, STRAW*.75, seg=50, **G)
    for x, z in ((.1, 1.42), (.13, 1.34)): m.add(tube([(x*.9, -.06, 1.62), (x, -.08, z)], [.003, .003], 4, 2), STRAW*.6, bevel=0, xf=X, **G); m.add(tube([(x, -.08, z), (x+.006, -.082, z-.04), (x, -.085, z-.09)], [.013, .008, .003], 5, 4), hexc('d4c79a'), bevel=0, xf=X, kind='plain', **G)
    # head: hooked nose, weed hair, reed hat
    X = visage(m, 1.665, sk, HR, .85, 1, '1c160c', 1.4, '5a5a44', -.07, white='d9c860', eyek=.9); m.add(limb((0, .01, 1.46), (0, -.06, 1.57), [(0, .06, .06), (1, .055, .055)], 8), sk*.8, bevel=0); m.add(tube([(0, -.185, 1.68), (0, -.235, 1.665), (0, -.255, 1.62), (0, -.238, 1.578)], [.018, .027, .024, .006], 6, 8), sk*1.12, bevel=.002, kind='plain'); m.add(ball(.009, sub=1), sk*.6, bevel=0, xf=T(.018, -.248, 1.65))
    for s in (-1, 1): m.add(tube([(s*.05, -.175, 1.63), (s*.075, -.16, 1.6), (s*.066, -.15, 1.565)], [.004, .005, .002], 4, 4), sk*.6, bevel=0)
    m.b = lambda co: (lambda t: {'head': 1-t, 'spine_02': t})(max(0, min(.8, (1.5-co.z)*2)))
    for i in range(13):
        a = radians(180+lerp(-128, 128, i/12)); L = g.uniform(.55, .8) if abs(i-6) > 4 else g.uniform(.7, .95); r = .12; f = abs(i-6) > 4; m.add(tube([(sin(a)*r, -cos(a)*r-.04, 1.78), (sin(a)*(r+.045), -cos(a)*(r+.05)-.04, 1.62), (sin(a)*(r+.05), -cos(a)*(r+(.06 if f else .15))-.02, 1.4), (sin(a)*(r+.06+g.uniform(-.02, .02)), -cos(a)*(r+(.08 if f else .24)), 1.75-L)], [.03, .04, .034, .004], 5, 12, .4, up=(sin(a), -cos(a), 0)), HR*g.uniform(1, 1.7), bevel=0, **K)
    m.b = 'head'
    for z, r, n, L, t in ((1.8, .12, 24, .34, 68), (1.835, .1, 20, .26, 60)):
        for i in range(n): a = 360*i/n+g.uniform(-4, 4); m.add(leaf(L*g.uniform(.9, 1.12), .1, .016, .12), mix(hexc('6d6a2c'), hexc('a09248'), g.random()), bevel=.003, xf=T(0, -.045, z)@R('Z', a)@T(0, -r, 0)@R('X', -t), **K)
    m.b = lambda co: (lambda t: {'head': 1-t, 'hat': t})(max(0, min(1, (co.z-1.85)/.1))); m.add(tube([(0, -.04, 1.8), (0, -.02, 1.92), (-.01, .03, 2.02), (-.03, .12, 2.09), (-.05, .22, 2.06), (-.055, .27, 1.97)], [.17, .13, .09, .06, .035, .004], 9, 14), hexc('4c5524'), bevel=.004, **K)
    m.b = 'head'
    for i in range(16): a = 22.5*i; m.add(leaf(g.uniform(.09, .15), .08, .03, .1), mix(hexc('5d6b1e'), hexc('8f9a34'), g.random()), bevel=.003, xf=T(0, -.04, 1.86)@R('Z', a)@T(0, -.14, 0)@R('X', -55), kind='plain')
    for x, y, z, k in ((-.17, -.1, 1.84, 1.1), (-.23, -.05, 1.82, .8), (.18, -.06, 1.84, 1), (.1, .13, 1.85, 1.2), (-.12, .1, 1.86, .7)): shroom(m, T(x, y, z), k, hexc('8a4a34'))
    return m.finish()

def valun():
    m = Model('SM_Valun'); m.seg = 2; g = random.Random(22); RK, BK, MS = hexc('6b625a'), hexc('4a3222'), hexc('667a1e'); K = dict(kind='stone')
    m.j.update(pelvis=(0, 0, .82), spine_01=(0, 0, .95), spine_02=(0, 0, 1.18), head=(0, -.2, 1.66))
    def rk(p, s, n=22, c=1, rot=0): m.add(rock(g, *s, n, .95), lambda f: RK*(c+.2*f.normal.z), xf=T(*p)@R('Z', rot), bevel=.02, edge=.2, grad=(.72, 1.1), **K)
    def root(pts, r): m.add(tube(pts, [r*.8, r, r, r*.7], 7, 14), BK*g.uniform(1, 1.4), bevel=0, kind='leather')
    def moss(p, r, n, L, t, sp=180, c0=180):
        for i in range(n): a = c0+lerp(-sp, sp, i/n); m.add(leaf(L*g.uniform(.75, 1.2), .15, .03, .12), mix(MS*.8, hexc('8f9c30'), g.random()), bevel=.005, xf=T(*p)@R('Z', a)@T(0, -r, 0)@R('X', -t+g.uniform(-6, 6)), kind='plain')
    def ember(pts, r=.016): m.add(tube(pts, [r, r*1.3, r*.3], 4, 6), glowc('d9720a', 'ffc040'), 'Glow', bevel=0, edge=0)
    m.b = 'pelvis'; rk((0, .02, .82), (.34, .28, .22), c=.85); m.b = 'spine_01'; rk((0, .02, 1.0), (.38, .31, .2), c=.8)
    m.b = 'spine_02'; rk((0, -.1, 1.33), (.5, .34, .34), 30, 1.1); rk((0, .08, 1.6), (.3, .24, .17), 18, .9); rk((-.3, .1, 1.42), (.34, .34, .32), 22, .95, 40); rk((.3, .1, 1.42), (.34, .34, .32), 22, .95, 70)
    for x, y, z, s, r in ((0, .36, 1.45, (.3, .16, .26), 0), (-.27, .3, 1.24, (.24, .15, .2), 30), (.25, .32, 1.2, (.25, .15, .22), -20), (.02, .33, 1.02, (.22, .13, .17), 10)): rk((x, y, z), s, 16, 1.12, r)
    m.b = 'pelvis'
    for k in range(4): root([(-.36, -.12+.03*k, .9+.04*k), (-.12, -.34, .84+.05*k+.03*sin(k)), (.14, -.33, .93-.03*k), (.37, -.1, .92+.03*k)], .042)
    for k in range(2): root([(-.36, .1, .95-.05*k), (-.1, .33, .88+.06*k), (.14, .33, .95-.05*k), (.36, .1, .9)], .04)
    m.b = skirt(.88, .4, .55); moss((0, 0, .86), .27, 16, .36, 10); moss((0, 0, .84), .24, 12, .42, 5)
    # burning heart in the chest
    m.b = 'spine_02'; H = mirror([(0, -.13), (.055, -.06), (.095, .02), (.085, .07), (.045, .085), (0, .045)]); m.add(plate(H, .03), glowc('e07a0c', 'ffd05a'), 'Glow', bevel=.006, xf=T(0, -.435, 1.24)@R('X', 4), edge=0); m.add(plate([(x*1.35, z*1.3) for x, z in H], .03), RK*.35, bevel=.01, xf=T(0, -.415, 1.24)@R('X', 4), **K)
    for P in ([(.09, -.435, 1.41), (.17, -.42, 1.47), (.22, -.385, 1.49)], [(-.09, -.435, 1.41), (-.16, -.42, 1.46), (-.24, -.375, 1.45)], [(.05, -.44, 1.26), (.1, -.425, 1.19), (.16, -.4, 1.17)], [(-.01, -.44, 1.23), (-.03, -.43, 1.14), (-.01, -.4, 1.09)], [(-.08, -.44, 1.31), (-.16, -.42, 1.27), (-.2, -.4, 1.2)]): ember([(x, y-.012, z-.12) for x, y, z in P])
    # moss on the shoulders, birch on the left, mushrooms and ferns on the right
    for s in (-1, 1):
        m.b = lambda co, q=LR(s): {'spine_02': .6, 'upperarm_'+q: .4}; m.add(ball(.31, .3, .17, 2), MS*.75, bevel=0, xf=T(s*.5, .02, 1.63)@R('Y', s*16), kind='plain')
        for r, z, L, t in ((.27, 1.64, .28, 14), (.22, 1.7, .25, 36), (.12, 1.76, .22, 62)): moss((s*.5, .02, z), r, int(11+r*16), L, t)
    m.b = 'spine_02'; moss((0, .12, 1.72), .16, 12, .26, 45)
    X = T(.5, .03, 1.7)@R('Y', 4); WH = hexc('d9d2bf'); m.b = lambda co: {'spine_02': .75, 'upperarm_l': .25}; m.add(tube([(0, 0, -.04), (.01, 0, .18), (0, 0, .36)], [.062, .05, .042], 8, 8), WH, bevel=0, xf=X, kind='plain')
    for P in ([(0, 0, .32), (.1, .01, .44), (.19, .02, .5)], [(0, 0, .3), (-.1, -.01, .42), (-.18, 0, .47)], [(0, 0, .34), (.01, -.05, .48), (.02, -.08, .58)]): m.add(tube(P, [.036, .026, .012], 6, 6), WH, bevel=0, xf=X, kind='plain')
    for i in range(9): a = i*2.4; m.add(box(.05, .012, .012), hexc('241f1c'), bevel=0, xf=X@T(cos(a)*.052, sin(a)*.052, .02+.035*i)@R('Z', math.degrees(a)+90))
    m.add(ball(.19, .17, .13, 2), hexc('6f7c1a'), bevel=0, xf=X@T(0, 0, .57), kind='plain')
    for i in range(46): z = 1-2*(i+.5)/46; a = i*2.4; r = math.sqrt(1-z*z); m.add(leaf(g.uniform(.13, .19), .13, .02, .2), mix(hexc('7d8a1c'), hexc('b7b532'), g.random()), bevel=.003, xf=X@T(cos(a)*r*.23, sin(a)*r*.2, .56+z*.15)@R('Z', math.degrees(a)+90)@R('X', -(18+max(z, 0)*50) if z > -.4 else 0), kind='plain')
    m.b = lambda co: {'spine_02': .75, 'upperarm_r': .25}
    for x, y, k in ((-.5, -.06, 2.0), (-.62, -.04, 1.2), (-.42, .06, 1.0)): shroom(m, T(x, y, 1.76), k, hexc('8a4e24'))
    for a in range(0, 360, 60): m.add(tube([(-.36, .06, 1.75), (-.36+cos(radians(a))*.09, .06+sin(radians(a))*.09, 1.9), (-.36+cos(radians(a))*.19, .06+sin(radians(a))*.19, 1.88)], [.007, .006, .002], 4, 5), hexc('5c7a1e'), bevel=0); [m.add(leaf(.05, .03, .006, .1), hexc('6f8f26'), bevel=0, xf=T(-.36+cos(radians(a))*(.05+.03*k), .06+sin(radians(a))*(.05+.03*k), 1.86+.012*k)@R('Z', a+90*q)@R('X', -70), kind='plain') for k in range(4) for q in (0, 2)]
    # limbs
    for s in (-1, 1):
        q = LR(s); sh, el, h = V((s*.6, .02, 1.45)), V((s*.8, .02, 1.05)), V((s*.84, -.12, .66)); m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q; rk((s*.66, .02, 1.38), (.21, .22, .24), 20, .95)
        for k in range(3): root([tuple(sh+V((s*.05, -.13+.12*k, -.1))), tuple(sh.lerp(el, .5)+V((s*.02, -.16+.14*k, .02))), tuple(el+V((-s*.05, .12-.12*k, .05))), tuple(el+V((s*.05, .08-.1*k, -.06)))], .045)
        m.b = 'lowerarm_'+q; rk((s*.84, -.03, .92), (.26, .26, .27), 24, 1.05, s*20); ember([(s*.93, -.26, 1.03), (s*.95, -.285, .92), (s*1.0, -.25, .82)]); ember([(s*.95, -.285, .92), (s*1.03, -.23, .95), (s*1.07, -.16, 1.0)], .012); ember([(s*.95, -.285, .93), (s*.86, -.295, .87), (s*.82, -.285, .8)], .012); moss((s*.8, .03, 1.08), .16, 7, .18, 40)
        m.b = 'hand_'+q; rk((s*.86, -.14, .62), (.2, .21, .17), 18, 1.12)
        for i in range(4): rk((s*(.72+i*.092), -.27, .6), (.055, .085, .075), 12, 1.05); rk((s*(.72+i*.092), -.29, .5), (.05, .07, .075), 12, 1.0)
        rk((s*.68, -.13, .56), (.06, .08, .1), 12, 1.05)
        m.j.update({'thigh_'+q: (s*.25, 0, .78), 'calf_'+q: (s*.31, -.02, .45), 'foot_'+q: (s*.33, .01, .17)}); m.b = 'thigh_'+q; rk((s*.27, 0, .64), (.2, .21, .2), 18, .95)
        for k in range(2): root([(s*.14, -.12+.2*k, .6), (s*.26, -.2+.36*k, .5), (s*.38, -.16+.3*k, .46), (s*.46, -.02, .38)], .04)
        m.b = 'calf_'+q; rk((s*.32, 0, .33), (.2, .21, .18), 18, 1.02); moss((s*.32, -.02, .46), .13, 8, .16, 42); m.b = 'foot_'+q; rk((s*.34, -.03, .11), (.21, .24, .13), 18, .95); [rk((s*(.2+.093*i), -.24, .075), (.052, .1, .075), 12, 1.08) for i in range(4)]
    # head sunk between the shoulders
    m.b = 'head'; rk((0, -.33, 1.75), (.19, .18, .15), 20, 1.12); rk((0, -.37, 1.62), (.15, .14, .08), 14, 1); m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.02, -.53, 1.785), (.17, -.45, 1.79), (.17, -.42, 1.84), (.0, -.48, 1.85), (.02, -.54, 1.81))]), RK*1.05, bevel=.01, **K)
    for s in (-1, 1): m.add(ball(.034, .02, .02, 2), hexc('ffb52a'), 'Glow', bevel=0, xf=T(s*.075, -.515, 1.755)@R('Y', s*-10), grad=(1, 1), jit=0)
    m.add(tube([(-.1, -.505, 1.665), (0, -.53, 1.655), (.1, -.505, 1.665)], [.006, .01, .006], 4, 5), hexc('1d1713'), bevel=0)
    for i in range(15): a = lerp(-75, 75, i/14); m.add(leaf(g.uniform(.16, .3)*(1-.3*abs(a)/75), .07, .02, .1), mix(MS*.8, hexc('8f9c30'), g.random()), bevel=.003, xf=T(0, -.33, 1.62)@R('Z', a)@T(0, -.16, 0)@R('X', -8), kind='plain')
    for i in range(8): a = radians(lerp(-80, 80, i/7)); root([(sin(a)*.16, -.33-cos(a)*.15, 1.62), (sin(a)*.2, -.35-cos(a)*.17, 1.54), (sin(a)*.19, -.33-cos(a)*.16, 1.46), (sin(a)*.22, -.33-cos(a)*.15, 1.38)], .013)
    return m.finish()

def nochnitsa():
    m = Model('SM_Nochnitsa'); m.seg = 2; g = random.Random(23); joints(m, cape=(1.5, .19)); DK, CR, OL, sk, hr, BONE_ = hexc('3a2a22'), hexc('cdb58a'), hexc('3c4022'), hexc('b27f5a'), hexc('35261f'), hexc('d9c9a0'); K = dict(kind='cloth')
    fe = lambda t, q: CR*lerp(.7, 1.0, q) if .5 < t < .78 and q < .62 else mix(mix(DK, hexc('57402f'), q), hexc('8a6d50'), max(0, t-.6)*.9)
    for s in (-1, 1):
        q, X = leg(m, s, OL, (.12, .105, .08)); F = boot(m, q, X, s, hexc('4e3526'), ((.1, .082, .098), (.24, .088, .1), (.42, .11, .116)), .98); m.b = 'thigh_'+q; folds(m, V((s*.105, 0, .97)), V((s*.205, 0, .4)), (.62, .74), .1, OL*1.15, g); m.b = 'foot_'+q
        for i in (-1, 0, 1): m.add(ball(.036, .055, .036, 1), hexc('4e3526')*1.2, bevel=0, xf=F@T(i*.062, -.225+.02*abs(i), .035)); m.add(tube([(i*.066, -.262+.02*abs(i), .042), (i*.072, -.3+.02*abs(i), .02)], [.014, .002], 5, 2), hexc('1f1a18'), bevel=0, xf=F)
        m.b = 'calf_'+q; rope(m, [tuple(X@V((cos(t)*.1, sin(t)*.108, .16+.012*t))) for t in [k*.9 for k in range(16)]], .012, hexc('7a5a3a'), seg=50)
        for r, z, n in ((.108, .47, 11), (.1, .5, 9)):
            for i in range(n): m.add(leaf(.13, .075, .016, .1), CR*g.uniform(.85, 1.1), bevel=.003, xf=X@T(0, .003, z)@R('Z', 360*i/n)@T(0, -r, 0)@R('X', -16), **K)
    m.b = 'pelvis'; m.add(body([(.84, .18, .15), (.96, .2, .16), (1.13, .142, .12)], 10, 2.2), OL*.9, bevel=.01, **K); m.b = skirt(1.1, .4, .6)
    for z, r, n, L in ((1.0, .19, 13, .3), (1.09, .165, 12, .27)):
        for i in range(n): a = 360*i/n+g.uniform(-3, 3); o = R('Z', a)@T(0, -r, z); m.add(leaf(L, .13, .02, .06), lambda f: fe(min(1, (z-f.calc_center_median().z)/L), g.random()), bevel=.004, xf=o@R('X', -14), **K)
    # laced leather bodice
    m.b = knots([(1.3, 'spine_02'), (1.15, 'spine_01'), (1.0, 'pelvis')]); m.add(body([(1.06, .15, .125), (1.16, .134, .115), (1.28, .165, .138), (1.42, .19, .145), (1.5, .17, .12), (1.56, .09, .085)], 12, 2.3), OL*1.15, bevel=.012, kind='leather')
    m.b = 'spine_02'; m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.05, -.185, 1.39), (.125, -.15, 1.4), (.16, -.08, 1.38), (.07, -.12, 1.27), (.1, -.115, 1.51), (.02, -.135, 1.5))]), OL*1.2, bevel=.014, kind='leather')
    for s in (-1, 1): stitch(m, [(s*.03, -.185, 1.42), (s*.035, -.15, 1.28), (s*.03, -.135, 1.14)], hexc('8a7a50')); stitch(m, [(s*.1, -.165, 1.44), (s*.09, -.13, 1.28), (s*.08, -.11, 1.14)], hexc('8a7a50'), .003)
    for i in range(5): z = 1.16+.055*i; y = -.135-.02*max(0, i-2); [m.add(tube([(-s*.032, y, z), (s*.032, y-.004, z+.045)], [.0065, .0065], 5, 2), hexc('8a6238'), bevel=0) for s in (-1, 1)]
    for i in range(9): a = radians(lerp(-62, 62, i/8)); m.add(tube([(sin(a)*.13, -cos(a)*.13-.03, 1.5-.05*cos(a)), (sin(a)*.135, -cos(a)*.14-.035, 1.45-.06*cos(a))], [.011, .003], 5, 2), BONE_, bevel=0, kind='plain')
    m.add(tube([(cos(t)*.055, -.205, 1.385+sin(t)*.055) for t in [radians(a) for a in range(160, 381, 22)]], [.003, .014, .02, .014, .003], 6, 16), BONE_*1.1, bevel=0, kind='plain')
    m.b = 'pelvis'
    for k in range(2): rope(m, [tuple(V((sin(t)*.172, -cos(t)*.148, 1.1+.035*k+.01*sin(3*t+k*3)))) for t in [2*pi*i/12 for i in range(13)]], .017, hexc('8a6238'), seg=44)
    rope(m, [(.0, -.16, 1.11), (.03, -.185, 1.02), (.02, -.18, .92)], .014, hexc('8a6238'))
    for s in (-1, 1): X = T(s*.15, -.135, 1.02)@R('Z', s*40); m.add(box(.12, .065, .12, .94), hexc('5a3d2a'), bevel=.018, xf=X); m.add(box(.128, .074, .062, .92), hexc('70503a'), bevel=.014, xf=X@T(0, -.002, .036)); m.add(tube([(0, -.045, .02), (0, -.05, -.012)], [.008, .008], 5, 2), BONE_, bevel=0, xf=X)
    # arms: long wraps, bark bracers with feathers, clawed gloves
    A = hands_staff(m, (.215, 0, 1.45), ((-.35, .03, 1.22), (-.42, -.21, 1.0)), ((.36, .03, 1.22), (.45, -.15, .97)), (.07, .06, sk), (.062, .046, hexc('352a28')), hexc('3b2c28'), .78, 1.02)
    for s, (a, e, h, d) in A.items():
        q = LR(s); m.b = 'upperarm_'+q; [cuff(m, a, e, t, .16, .068, hexc('3a2e2c')*g.uniform(1, 1.4), .066, kind='cloth') for t in (.45, .6, .75, .9)]; m.b = 'lowerarm_'+q; O = frame(e, h)
        for i in range(7): m.add(box(.045, .016, .15, .9), hexc('5a3f2c')*g.uniform(.85, 1.25), bevel=.004, xf=O@R('Z', 360*i/7)@T(0, -.07, .15), kind='leather')
        rope(m, [tuple(O@V((cos(t)*.078, sin(t)*.078, .085+.003*t))) for t in [k*.8 for k in range(17)]], .01, hexc('8a6238'), seg=40); rope(m, [tuple(O@V((cos(t)*.074, sin(t)*.074, .205+.003*t))) for t in [k*.8 for k in range(17)]], .01, hexc('8a6238'), seg=40)
        for i, r in enumerate((-22, 0, 22)): m.add(leaf(.21-.03*abs(i-1), .058, .012, -.1), lambda f: fe(min(1, (f.calc_center_median()-(O@V((s*.075, 0, .19)))).length/.2), .6), bevel=.002, xf=T(*(O@V((s*.08, .01, .2))))@R('Z', 90 if s > 0 else -90)@R('Y', r)@R('X', 150), **K)
        if s > 0:
            H = frame(h, h+d)*1
            for i in range(4): y = -.042+.028*i; m.b = 'hand_l'; m.add(tube([tuple(H@V((-.012, y*1.25, .183-.012*abs(i-1.5)))), tuple(H@V((-.02, y*1.3, .215-.012*abs(i-1.5))))], [.01, .001], 4, 1), hexc('141112'), bevel=0)
    # sickle
    W = A[-1][2]+A[-1][3]*.05; m.b = 'weapon'; m.j['weapon'] = W; X = frame(W, W+V((-.03, -.62, .78))); G = dict(grp='Weapon'); m.add(tube([(0, 0, -.24), (.008, 0, -.05), (0, 0, .14), (.01, 0, .3)], [.026, .022, .024, .028], 7, 10), hexc('5a3826'), bevel=0, xf=X, kind='leather', **G); m.add(ball(.036, sub=1), hexc('5a3826')*1.4, bevel=.004, xf=X@T(0, 0, -.25), **G)
    for z in (-.2, .16): rope(m, [tuple(X@V((cos(t)*.034, sin(t)*.034, z+.0045*t))) for t in [k*.8 for k in range(20)]], .009, STRAW*.8, seg=50, **G)
    m.add(loft([[X@V((x*1.0+dx*w, y, z+dz*w)) for w, y in ((-1, 0), (0, -.014), (1, 0), (0, .014))] for x, z, dx, dz in ((.0, .27, .045, 0), (-.03, .4, .055, .012), (.0, .53, .05, -.03), (.09, .63, .03, -.052), (.21, .655, .004, -.04), (.33, .6, -.002, -.004))]), BONE_*1.05, bevel=.005, kind='plain', edge=.3, **G)
    for x, z in ((.03, .06), (.05, -.02)): m.add(leaf(.18, .05, .01, .05), lambda f: fe(g.random()*.4+.4, .5), bevel=.002, xf=X@T(x, 0, .15+z)@R('Y', -14), **K, **G)
    # wing cloak in two halves, cream ruff
    def back(u, v): a = radians(lerp(-100, 100, u)); r = lerp(.19, .37, v); return V((sin(a)*r*1.15, cos(a)*r*.9+.02, lerp(1.5, .42, v)))
    w = capew(1.5); m.b = w; m.add(sheet(back, 14, 7, .018), DK*.7, bevel=0, grp='Cape', **K)
    rows(m, ((.66, .38, 8, 80, .42, .19, 6), (.84, .355, 9, 88, .4, .18, 7), (1.02, .325, 8, 92, .38, .18, 8), (1.18, .295, 9, 96, .36, .17, 10), (1.33, .26, 8, 100, .33, .17, 13), (1.45, .22, 9, 104, .28, .16, 18)), fe, g, w, .02, .05, **K)
    rows(m, ((1.52, .17, 14, 140, .24, .12, 44), (1.56, .13, 12, 140, .2, .11, 52), (1.59, .1, 10, 135, .16, .1, 62)), lambda t, q: CR*lerp(.8, 1.12, q) if t < .85 else DK*1.6, g, 'spine_02', .02, .05, grp='Body', **K)
    # head
    X = visage(m, 1.79, sk, DK*.8, .98, .95, '1a120c', 1.5, '8a5044', white='f0d060', eyek=1.22); m.add(limb((0, .01, 1.52), (0, 0, 1.67), [(0, .06, .06), (1, .056, .056)], 8), sk*.85, bevel=0)
    for s in (-1, 1): m.add(hull([V((s*x, y, z)) for x, y, z in ((.028, -.122, 1.83), (.1, -.09, 1.86), (.118, -.05, 1.84), (.112, -.055, 1.79), (.09, -.088, 1.765), (.1, -.07, 1.72))]), hexc('4a3024'), bevel=.002, kind='plain')
    m.add(ball(.13, .14, .125, 2), hr, bevel=0, xf=T(0, .025, 1.875), **K)
    for z, n, r, L, t, sp in ((1.99, 7, .03, .22, 62, 120), (1.965, 10, .07, .22, 46, 125), (1.92, 11, .105, .22, 30, 122), (1.86, 10, .125, .2, 20, 115), (1.8, 8, .125, .18, 14, 100)):
        for i in range(n): a = 180+lerp(-sp, sp, i/(n-1)); m.add(leaf(L*g.uniform(.85, 1.15), .085, .024, .08), hr*g.uniform(.9, 1.9), bevel=.003, xf=T(0, .02, z)@R('Z', a+g.uniform(-5, 5))@T(0, -r, 0)@R('X', -t), **K)
    for s in (-1, 1):
        for d, c, L, rr in ((0, DK*1.3, .19, 34), (.014, CR*.9, .13, 30), (-.02, DK*1.7, .15, 50)): m.add(leaf(L, .075-.02*(d > 0), .018, -.25), c, bevel=.003, xf=T(s*.075, -.03-d, 1.95)@R('Y', s*rr)@R('X', 150), **K)
        for i in range(2): m.add(tube([(s*(.03+.04*i), -.115, 1.915), (s*(.075+.03*i), -.105+.02*i, 1.88), (s*(.115+.012*i), -.07+.02*i, 1.8)], [.02, .022, .004], 5, 6), hr*1.5, bevel=0, **K)
    return m.finish()

def travnitsa():
    m = Model('SM_Travnitsa'); m.seg = 2; g = random.Random(24); joints(m, .82, .95, 1.1, 1.36); LIN, AP, GR, sk, WH, BK = hexc('d6bd8c'), hexc('36502a'), hexc('5c9426'), hexc('c98a66'), hexc('dcd8cf'), hexc('74502f'); K = dict(kind='cloth')
    for s in (-1, 1):
        q, X = leg(m, s, LIN, (.12, .1, .085), .11, .19, .84, .42, .12); m.b = 'calf_'+q
        for i in range(6): m.add(body([(.1+.04*i, .092, .098), (.13+.04*i, .097, .103), (.145+.04*i, .092, .098)], 9), LIN*g.uniform(.9, 1.1), bevel=.004, xf=X@R('X', 4*(-1)**i), **K)
        F = X@R('Z', s*12); m.b = 'foot_'+q; m.add(body([(0, .098, .165, -.055), (.04, .104, .17, -.055), (.1, .085, .13, -.04), (.13, .07, .09, -.01)], 10, 2.4), hexc('8a5f34'), bevel=.012, xf=F, kind='leather')
        for i in range(5): m.add(tube([(-.095, -.02-.04*i, .03), (0, -.03-.042*i, .125-.013*i), (.095, -.02-.04*i, .03)], [.009, .011, .009], 4, 6), hexc('a87a48'), bevel=0, xf=F, kind='leather')
    # bell dress with embroidered leaves, apron with full pockets
    m.b = skirt(.95, .8, .5); f = gown(m, 1.0, .17, .22, .42, LIN, g, 0, 10, .013, 44, 8, .86, pw=.8); gown(m, .2, .165, .418, .424, LIN*.8, g, 0, 10, .013, 44, 1, .86)
    for i in range(12):
        p = f(i/12, .9); a = 360*i/12+180; X = T(p.x*1.03, p.y*1.03, p.z)@R('Z', -a)
        X = T(p.x*1.025, p.y*1.025, p.z-.04)@R('Z', math.degrees(math.atan2(p.x, -p.y)))
        m.add(tube([(0, -.012, 0), (0, -.012, .1)], [.005, .004], 4, 2), AP*1.6, bevel=0, xf=X); [m.add(leaf(L, .034, .008, 0), AP*1.8, bevel=0, xf=X@T(0, -.012, z)@R('Y', r), kind='plain') for r, z, L in ((180, .09, .06), (128, .03, .065), (-128, .03, .065), (140, .07, .05), (-140, .07, .05))]
    def ap(u, v): a = radians(lerp(-72, 72, u)); r = lerp(.225, .392, v**.8)+.01*sin(u*20)*v; return V((sin(a)*r, -cos(a)*r*.88-.012, lerp(.98, .36, v)))
    m.add(sheet(ap, 16, 8, .022), AP, bevel=0, grad=(.75, 1.1), **K); stitch(m, [tuple(ap(i/16, .965)+V((0, -.014, 0))) for i in range(17)], hexc('9aa86a'), .004); [stitch(m, [tuple(ap(u, i/6)*1.02) for i in range(1, 7)], hexc('9aa86a'), .004) for u in (.03, .97)]
    for s in (-1, 1):
        a = s*32; X = R('Z', a)@T(0, -.375, .56)@R('X', -13); m.add(box(.17, .05, .16, 1.06), AP*1.25, bevel=.014, xf=X, **K); m.add(box(.185, .058, .03), AP*1.6, bevel=.008, xf=X@T(0, 0, .072), **K); stitch(m, [tuple(X@V(p)) for p in ((-.07, -.03, .05), (-.07, -.03, -.06), (.07, -.03, -.06), (.07, -.03, .05))], hexc('9aa86a'))
        for i in range(6):
            x = -.065+.026*i; h = g.uniform(.1, .17); m.add(tube([(x, 0, .06), (x*1.2, -.005, .06+h)], [.005, .004], 4, 2), AP*1.8, bevel=0, xf=X)
            if s < 0: [m.add(ball(.0125, .011, .012, 1), hexc('7a62a8')*g.uniform(.8, 1.2), bevel=0, xf=X@T(x*1.2+.008*cos(k*2), -.005+.008*sin(k*2), .06+h-.012*k), kind='plain') for k in range(6)]
            else: flower(m, X@T(x*1.2, -.02, .06+h)@R('X', 50), hexc('d8a31e') if i % 2 else hexc('c25a7a'), .027)
    # body, vine belt, pouches
    m.b = knots([(1.14, 'spine_02'), (.98, 'spine_01'), (.84, 'pelvis')]); m.add(body([(.9, .23, .2), (1.02, .22, .19), (1.16, .235, .185), (1.28, .22, .165), (1.36, .13, .115), (1.42, .085, .085)], 12, 2.2), LIN*1.05, bevel=.014, **K); stitch(m, [(0, -.2, 1.18), (0, -.195, 1.05)], AP*2, .005)
    m.b = 'pelvis'; [rope(m, [tuple(V((sin(t)*.243, -cos(t)*.213, .985+.022*k+.008*sin(4*t)))) for t in [2*pi*i/12 for i in range(13)]], .015, BK*1.2, seg=48) for k in range(2)]
    for i in range(16): a = 22.5*i+10; m.add(leaf(.055, .034, .008, .1), GR*g.uniform(.8, 1.1), bevel=0, xf=R('Z', a)@T(0, -.235, 1.02)@R('Y', g.uniform(-70, 70))@R('X', -25), kind='plain')
    for x, c in ((-.1, LIN*1.05), (0, BK*1.1), (.1, LIN*1.05)): X = T(x, -.235+abs(x)*.2, .905); m.add(lathe([(.02, -.055), (.048, -.035), (.05, .0), (.026, .035), (.018, .045), (.036, .07)], 9), c, bevel=.004, xf=X, **K); m.add(lathe([(.024, .036), (.024, .048)], 8), STRAW*.6, bevel=0, xf=X)
    # wide sleeves, bare hands
    A = hands_staff(m, (.235, 0, 1.25), ((-.37, .02, 1.03), (-.45, -.2, .86)), ((.38, .02, 1.02), (.47, -.16, .8)), (.11, .1, LIN*1.05), (.065, .05, sk), sk, .88, 1.12)
    for s, (a, e, h, d) in A.items():
        m.b = 'lowerarm_'+LR(s); O = frame(e, h); L = (h-e).length
        def sl(u, v, O=O, L=L): t = 2*pi*u; r = lerp(.095, .135, v)*(1+.04*sin(6*t)*v); return O@V((cos(t)*r, sin(t)*r, L*lerp(-.15, .62, v)))
        m.add(sheet(sl, 18, 4, .02), LIN*1.08, bevel=0, **K); m.add(sheet(lambda u, v: sl(u, lerp(.8, 1.02, v)), 18, 1, .032), GR*.75, bevel=0, **K)
        if s > 0: m.add(tube([tuple(O@V((cos(t)*.055, sin(t)*.055, L*.88))) for t in [2*pi*i/8 for i in range(9)]], [.008, .008], 5, 16), hexc('b8485c'), bevel=0)
    # leaf shawl with a wooden brooch
    w = lambda co: (lambda t: {'spine_02': 1-t, 'upperarm_'+('l' if co.x > 0 else 'r'): t})(max(0, min(.5, (abs(co.x)-.17)*2.2)))
    lf = lambda t, q: mix(mix(hexc('3f7a1c'), hexc('6fa82a'), q), hexc('9cc84a'), t*.4); m.b = w; m.add(body([(1.12, .33, .25, .01), (1.3, .25, .19, .01), (1.38, .13, .12, 0)], 12, 2.2), hexc('2f5a1c'), bevel=.01, **K)
    rows(m, ((1.2, .27, 16, 172, .27, .17, 26), (1.28, .22, 14, 172, .27, .17, 34), (1.35, .15, 12, 172, .25, .16, 44), (1.4, .1, 10, 172, .19, .14, 58)), lf, g, w, .02, .12, 1.12, .92, .01, 'Body', 4, kind='plain')
    m.b = 'spine_02'; X = T(0, -.225, 1.31)@R('X', 76); m.add(lathe([(.062, 0), (.066, .012), (.058, .028), (.044, .03)], 14), BK*1.4, bevel=.004, xf=X, kind='leather'); m.add(tube([tuple(X@V((cos(t)*(.036-.005*t), sin(t)*(.036-.005*t), .032))) for t in [k*.6 for k in range(12)]], [.005, .004], 4, 22), BK*.5, bevel=0)
    # basket with herbs
    X = T(0, .37, .9)@R('X', -6); m.b = 'spine_01'; m.add(lathe([(.12, 0), (.15, .04), (.19, .36), (.175, .36)], 14), BK*.7, bevel=0, xf=X)
    for j in range(9):
        z = .02+.04*j; r = lerp(.135, .198, z/.36); m.add(tube([(cos(t)*(r+.009*(1 if (i+j) % 2 else -1)), sin(t)*(r+.009*(1 if (i+j) % 2 else -1)), z) for i, t in enumerate([2*pi*k/20 for k in range(21)])], [.021, .021], 5, 40), hexc('9a6c3c')*g.uniform(.85, 1.2), bevel=0, xf=X, kind='leather')
    rope(m, [tuple(X@V((cos(t)*.205, sin(t)*.205, .375))) for t in [2*pi*k/12 for k in range(13)]], .026, hexc('a87a48'), seg=50)
    for i in range(26): a = 2.4*i; r = .15*(i/26)**.5; m.add(leaf(g.uniform(.16, .28), .08, .014, .25), mix(hexc('356a1e'), hexc('74a832'), g.random()), bevel=0, xf=X@T(cos(a)*r, sin(a)*r, .33)@R('Z', math.degrees(a)+90)@R('X', -150+r*330), kind='plain')
    shroom(m, X@T(-.09, .1, .36), 1.7, hexc('b0301e'), True); shroom(m, X@T(.1, .09, .36), 1.5, hexc('b0301e'), True); [flower(m, X@T(x, y, .5)@R('X', -30), hexc('e8e2d0'), .036) for x, y in ((0, .15), (.05, .13), (-.03, .11))]
    m.b = 'spine_02'; [strap(m, [(s*.13, .22, .98), (s*.17, .2, 1.28), (s*.16, .04, 1.4), (s*.17, -.17, 1.28), (s*.19, -.18, 1.08)], None, BK*1.2, .022) for s in (-1, 1)]
    # staff: pale branch with a spiral and a bell flower
    W = A[-1][2]+A[-1][3]*.05; m.b = 'weapon'; m.j['weapon'] = W; X = T(W.x, W.y, 0); G = dict(grp='Weapon'); PB = hexc('c9b182')
    m.add(tube([(0, 0, .02), (.02, .01, .35), (-.01, 0, .7), (.0, 0, 1.0), (.02, 0, 1.3), (-.01, 0, 1.55), (-.02, -.08, 1.75), (-.02, -.2, 1.79), (-.02, -.28, 1.7), (-.02, -.24, 1.61), (-.02, -.17, 1.63), (-.02, -.17, 1.69)], [.034, .03, .032, .03, .032, .034, .032, .03, .026, .022, .016, .008], 8, 40), PB, bevel=0, xf=X, kind='leather', **G)
    m.add(tube([tuple(V((cos(z*9)*.042, sin(z*9)*.042, z))) for z in [.3+.06*i for i in range(16)]], [.01, .013, .006], 5, 40), BK, bevel=0, xf=X, kind='leather', **G); rope(m, [tuple(X@V((cos(t)*.04, sin(t)*.04, .1+.007*t))) for t in [k*.8 for k in range(24)]], .011, BK*1.3, seg=60, **G)
    for z, a, L in ((1.5, 40, .24), (1.33, 200, .22), (1.1, -40, .2)): m.add(leaf(L, .12, .012, .15), GR*g.uniform(.9, 1.2), bevel=.003, xf=X@T(0, 0, z)@R('Z', a)@R('X', -125), kind='plain', **G)
    Y = X@T(-.02, -.31, 1.6); m.add(tube([(0, .03, .07), (0, 0, .03)], [.007, .009], 5, 2), GR, bevel=0, xf=Y, **G); m.add(lathe([(.012, .03), (.045, .0), (.06, -.06), (.068, -.1), (.1, -.135), (.09, -.135), (.055, -.09)], 12), lambda f: mix(hexc('c7577e'), hexc('eaa0b4'), .5+.5*sin(f.calc_center_median().x*90)), bevel=0, xf=Y, kind='plain', **G)
    for i in range(6): m.add(leaf(.07, .04, .008, -.3), GR*.9, bevel=0, xf=Y@T(0, 0, .02)@R('Z', 60*i)@R('X', -30), kind='plain', **G)
    for i in range(3): m.add(tube([(0, 0, -.06), (.02*cos(i*2.1), .02*sin(i*2.1), -.16)], [.004, .009], 5, 2), hexc('e0b030'), 'Glow', bevel=0, xf=Y, **G)
    # head: braid crown with flowers
    X = visage(m, 1.52, sk, WH*.9, 1.22, 1.35, '3a2a1e', 1.1, 'b0605a', wide=1.08, eyek=.88); m.add(limb((0, .01, 1.34), (0, 0, 1.43), [(0, .075, .075), (1, .075, .075)], 8), sk*.85, bevel=0)
    for s in (-1, 1): m.add(ball(.03, .014, .024, 2), hexc('d8785e'), bevel=0, xf=T(s*.085, -.098, 1.468)@R('Z', s*30), kind='plain'); m.add(tube([(s*.044, -.128, 1.435), (s*.07, -.118, 1.452)], [.004, .002], 4, 2), sk*.55, bevel=0); [m.add(tube([(s*.09, -.1, 1.505-.012*k), (s*.115, -.07, 1.5-.018*k)], [.0025, .001], 4, 1), sk*.6, bevel=0) for k in range(2)]
    m.add(ball(.137, .145, .13, 2), WH, bevel=0, xf=T(0, .02, 1.6), **K)
    for s in (-1, 1): [m.add(tube([(s*.004*k, -.13+.004*k, 1.63+.012*k), (s*(.06+.014*k), -.115+.02*k, 1.615+.012*k), (s*(.125+.004*k), -.04+.02*k, 1.555+.01*k), (s*.13, .05, 1.52)], [.014, .024, .024, .012], 5, 9), WH*g.uniform(.85, 1.1), bevel=0, **K) for k in range(4)]
    for i in range(22): a = 2*pi*i/22; X = T(cos(a)*.132, sin(a)*.14+.025, 1.655+.012*sin(a))@R('Z', math.degrees(a)+90)@R('X', 28*(-1)**i); m.add(ball(.036, .026, .042, 1), WH*g.uniform(.88, 1.12), bevel=.003, xf=X, **K)
    for i, c in enumerate(('d9a41e', 'c8527c', 'd9a41e', 'c8527c', 'd9a41e', 'c8527c', 'd9a41e')): a = -pi/2+(i-3)*.62; flower(m, T(cos(a)*.16, sin(a)*.17+.025, 1.68)@R('Z', math.degrees(a)+90)@R('X', 62), hexc(c), .042)
    return m.finish()

NEW = dict(Lovchiy=lovchiy, Lekar=lekar, Rubaka=rubaka, Top=top, Valun=valun, Nochnitsa=nochnitsa, Travnitsa=travnitsa)
