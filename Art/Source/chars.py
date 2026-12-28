from lib import *
from build import glowc, crystal, rivet

SKIN, ORANGE, BLACK = hexc('c98d68'), hexc('b8501c'), hexc('0b0a10')
GREEN, LEAF = hexc('27663a'), hexc('6d9c26')
CLOTH = hexc('0e655f')

def hood(st, open_, close, tipx=0, th=.03, nu=14, nv=11):
    """st: (v, z, rx, ry, x off, y off); sheet wrapped round the back, seam closes at the front above `close`"""
    def at(v):
        for a, b in zip(st, st[1:]):
            if v <= b[0]+1e-9:
                t = (v-a[0])/(b[0]-a[0]); t = t*t*(3-2*t)*.5+t*.5; return [lerp(p, q, t) for p, q in zip(a[1:], b[1:])]
    def am(v): return lerp(open_, 180, min(1, max(0, (v-close*.45)/(close*.55)))**1.7)
    def f(u, v):
        z, rx, ry, ox, oy = at(v); a = radians((u*2-1)*am(v)); fr = max(0, -cos(a))
        return V((ox+sin(a)*rx, oy+cos(a)*ry, z+fr*.03))
    e = [f(0, close*k/7) for k in range(8)]+[f(1, close*k/7) for k in range(6, -1, -1)]
    return sheet(f, nu, nv, th), e
def fist(m, p, c, s=1, d=(0, -1, 0), grp='Body', skin=None):
    """hand gripping something; d = knuckle direction"""
    X = frame(p, V(p)+V(d))@S(s)
    m.add(box(.15, .15, .13, .92), c, bevel=.025, xf=X, grp=grp, edge=.2)
    for i in range(4): m.add(box(.036, .11, .07, .85), (skin or c)*1.08, bevel=.012, xf=X@T(-.057+.038*i, 0, .085), grp=grp, edge=.15)
    m.add(tube([(.07, .05, 0), (.085, 0, .06), (.03, -.02, .125)], [.03, .032, .024], 6, 4), (skin or c)*1.05, bevel=0, xf=X, grp=grp)
def trim(m, pts, r, c=GOLD, n=5, seg=None): m.add(tube(pts, [r, r], n, seg), c, 'Metal', bevel=0, grad=(.85, 1.15))
def bow(m, X, k, wood, tip, flat=.6):
    P = [(-.06, 0, .72), (.09, 0, .5), (.12, 0, .26), (.02, 0, .1), (.02, 0, -.1), (.12, 0, -.26), (.09, 0, -.5), (-.06, 0, -.72)]
    m.add(tube(P, [.03, .05, .055, .036, .036, .055, .05, .03], 6, 16, flat, up=(0, 1, 0)), wood, bevel=.008*k, xf=X@S(k), grp='Weapon', edge=.4)
    m.add(tube([(-.03, 0, .67), (-.03, 0, -.67)], [.006, .006], 4, 2), IVORY, bevel=0, xf=X@S(k), grp='Weapon', b=lambda co: {'string': 1} if (co-X@V((-.03*k, 0, 0))).length < .05 else {'weapon': 1})
    m.j['string'] = X@V((-.03*k, 0, 0)); m.j['weapon'] = X@V((.02*k, 0, 0))
    m.add(tube([(.02, 0, .085), (.02, 0, -.085)], [.046, .046], 8, 2), LEATHER, bevel=.006, xf=X@S(k), grp='Weapon')
    for s in (-1, 1):
        for z in (.16, .42): m.add(tube([(.075 if z < .2 else .115, 0, s*z), (.092 if z < .2 else .108, 0, s*(z+.04))], [.062, .062], 6, 1, flat*1.15, up=(0, 1, 0)), tip, 'Metal' if tip == GOLD else 'Paint', bevel=.006, xf=X@S(k), grp='Weapon')

def creep(kind):
    m = Model('SM_Creep_'+kind); g = random.Random(1)
    glove, boot = hexc('5b3a2c'), hexc('4a2e24')
    m.j.update(pelvis=(0, 0, .3), spine_01=(0, 0, .38), spine_02=(0, 0, .48), head=(0, .02, .62), hat=(-.03, .04, 1.0), cape_01=(0, .2, .56), cape_02=(0, .3, .34), foot_l=(.115, -.02, .1), foot_r=(-.115, -.02, .1))
    for s in (-1, 1):
        m.b = 'foot_'+LR(s)
        m.add(body([(0, .095, .15, -.05), (.06, .1, .155, -.05), (.12, .08, .1, -.01), (.2, .075, .08, 0)], 8), boot, bevel=.01, edge=.1, xf=T(s*.115, -.02, 0)@R('Z', s*14))
        m.add(body([(.16, .092, .097), (.2, .092, .097)], 8), GOLD*.8, 'Metal', bevel=.008, xf=T(s*.115, -.02, 0))
    # tunic with pointed gold hem
    m.b = knots([(.56, 'spine_02'), (.44, 'spine_01'), (.34, 'pelvis')])
    m.add(body([(.13, .235, .2), (.3, .22, .185), (.42, .2, .165), (.6, .15, .13)], 12, 2.2), CLOTH, bevel=.008, edge=.1, grad=(.6, 1.05))
    m.add(body([(.125, .245, .21), (.165, .244, .208)], 12, 2.2), GOLD, 'Metal', bevel=.008)
    m.add(plate([(-.08, .42), (.08, .42), (.1, .13), (0, .05), (-.1, .13)], .03, .25), GOLD, 'Metal', bevel=.006, xf=T(0, -.185, 0))
    m.add(plate([(-.058, .42), (.058, .42), (.073, .145), (0, .082), (-.073, .145)], .042, .25), CLOTH*1.15, bevel=.004, xf=T(0, -.185, 0), edge=.1)
    m.add(body([(.33, .226, .193), (.385, .222, .19)], 12, 2.2), glove, bevel=.008)
    m.add(lathe([(.055, 0), (.055, .025), (.035, .04)], 10), GOLD, 'Metal', bevel=.008, xf=T(0, -.19, .357)@R('X', 90))
    # ragged cape
    def wc(co):
        k = max(0, min(1, (co.y+.12)/.22)); w = {n: q*k for n, q in knots([(.56, 'spine_02'), (.42, 'cape_01'), (.16, 'cape_02')])(co).items()}
        w['spine_01'] = 1-k; return w
    m.b = wc
    def cape(u, v):
        a = radians(lerp(-108, 108, u)); r = lerp(.2, .37, v**.8)*(1+.05*sin(u*22)*v); jag = .075*abs(sin(u*pi*4.5))*(v > .95)
        return V((sin(a)*r*1.05, cos(a)*r*.95+.02, lerp(.6, .1, v)+jag))
    m.add(sheet(cape, 18, 5, .022), CLOTH*.85, bevel=0, grad=(.6, 1.1), jit=.04)
    m.add(tube([cape(i/18, .97)+V((0, 0, -.01)) for i in range(19)], [.016, .016], 5, 18), GOLD, 'Metal', bevel=0)
    # cowl
    m.b = 'spine_02'
    m.add(body([(.47, .315, .265, .01), (.53, .3, .25, .01), (.63, .2, .18, .01)], 12, 2.1), CLOTH*1.08, bevel=.012, edge=.15)
    m.add(body([(.455, .323, .272, .01), (.49, .32, .27, .01)], 12, 2.1), GOLD, 'Metal', bevel=.008)
    # hood, dark face, eyes
    m.b = knots([(1.1, 'hat'), (.98, 'head')])
    m.add(ball(.235, .22, .2, 2), BLACK, bevel=0, xf=T(0, -.015, .75), smooth=True, grad=(1, 1))
    st = [(0, .56, .25, .2, 0, .02), (.2, .68, .34, .27, 0, .0), (.42, .84, .315, .28, 0, 0), (.6, .97, .2, .19, .0, .03), (.8, 1.08, .1, .1, -.07, .08), (.92, 1.13, .055, .055, -.16, .1), (1, 1.1, .012, .012, -.235, .1)]
    b, e = hood(st, 112, .5, th=.03); m.add(b, CLOTH*1.1, bevel=0, grad=(.62, 1.2), jit=.05); trim(m, e, .021, seg=28)
    for s in (-1, 1): m.add(ball(.034, .018, .05, 2), hexc('ffd21c'), 'Glow', bevel=0, xf=T(s*.082, -.228, .755), grad=(1, 1), jit=0)
    def arm(s, hand, elbow=None):
        sh = V((s*.2, .0, .52)); h = V(hand); el = V(elbow) if elbow else (sh+h)/2+V((s*.06, .03, -.05))
        d = (h-el).normalized(); cu = h-d*.07; q = LR(s)
        m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q
        m.add(limb(sh, el, [(0, .085, .085), (1.05, .078, .078)], 8), CLOTH, bevel=.008, edge=.1)
        m.b = 'lowerarm_'+q
        m.add(limb(el, cu, [(-.1, .07, .07), (1, .108, .108)], 8), CLOTH*1.05, bevel=.008, edge=.1)
        m.add(limb(cu-d*.025, cu+d*.012, [(0, .114, .114), (1, .118, .118)], 8), GOLD, 'Metal', bevel=.006)
        m.b = 'hand_'+q
        fist(m, h-d*.02, glove, .82, d)
        m.b = 'weapon'
    W = dict(grp='Weapon')
    if kind == 'Sword':
        arm(1, (.2, -.36, .42)); arm(-1, (-.1, -.36, .33), (-.32, -.12, .36))
        X = T(.05, -.42, .38)@R('Y', 46)@S(1.1); m.j['weapon'] = X@V((0, 0, 0))
        m.add(limb((0, 0, -.2), (0, 0, .16), [(0, .032, .032), (1, .032, .032)], 8), LEATHER, bevel=.004, xf=X, **W)
        m.add(ball(.05, sub=1), GOLD, 'Metal', bevel=.006, xf=X@T(0, 0, -.22), **W)
        m.add(body([(.14, .16, .05), (.17, .175, .058), (.21, .16, .05)], 8, 5), GOLD, 'Metal', bevel=.01, xf=X, **W)
        m.add(loft([[V((x*w, y, z)) for x, y in ((-1, 0), (0, -.028), (1, 0), (0, .028))] for z, w in ((.2, .085), (.3, .092), (.66, .078), (.84, .004))]), hexc('b9bfca'), 'Metal', bevel=.008, xf=X, edge=.5, **W)
        m.add(limb((0, 0, .2), (0, 0, .62), [(0, .016, .036), (1, .006, .034)], 4), STEEL*.8, 'Metal', bevel=0, xf=X, **W)
    if kind == 'Mage':
        arm(-1, (-.38, -.2, .44)); arm(1, (.4, -.22, .54), (.34, 0, .42))
        X = T(-.37, -.27, 0)@R('Y', -3); m.j['weapon'] = V((-.38, -.24, .44))
        m.add(tube([(0, 0, .02), (.012, 0, .35), (-.01, 0, .7), (0, 0, .98)], [.024, .03, .028, .032], 7, 8), hexc('6d4428'), bevel=.004, xf=X, **W)
        for z in (.05, .6, .92): m.add(lathe([(.036, z), (.046, z+.02), (.036, z+.06)], 8), GOLD, 'Metal', bevel=.004, xf=X, **W)
        for i in range(4): m.add(tube([(0, 0, .96), (.1, 0, 1.03), (.14, 0, 1.16), (.075, 0, 1.3)], [.034, .036, .032, .006], 6, 9), GOLD, 'Metal', bevel=.006, xf=X@R('Z', 90*i), **W)
        m.add(crystal(.088, .32), glowc('12a99f', '6ff2df'), 'Glow', bevel=.006, xf=X@T(0, 0, 1.06), edge=0, **W)
    if kind == 'Shield':
        arm(1, (.22, -.32, .44), (.36, -.1, .42)); arm(-1, (-.36, -.16, .36))
        X = T(.17, -.4, .4)@R('Z', 14)@R('Y', 3); m.j['weapon'] = X@V((0, 0, 0))
        o = [(-.235, -.33), (.235, -.33), (.25, .33), (-.25, .33)]
        m.add(plate([(x*1.14, z*1.09) for x, z in o], .06, .2), GOLD, 'Metal', bevel=.014, xf=X, edge=.5, **W)
        for i in range(4):
            a, b = -.215+.1085*i, -.215+.1085*(i+1)-.006
            m.add(plate([(a, -.31), (b, -.31), (b, .31), (a, .31)], .02), CLOTH*(1.05+.08*(i % 2)), bevel=.005, xf=X@T(0, -.055+abs(a+b)*.1, 0)@T(0, 0, 0), edge=.2, **W)
        m.add(plate([(x*.2, z*.2) for x, z in ROOK], .03, .2), IVORY, bevel=.005, xf=X@T(0, -.075, 0), edge=.1, **W)
        for sx in (-1, 1):
            for sz in (-1, 1):
                m.add(box(.115, .06, .115), GOLD*1.05, 'Metal', bevel=.014, xf=X@T(sx*.235, -.035+.047, sz*.305), edge=.5, **W)
                m.add(ball(.026, sub=1), GOLD*1.35, 'Metal', bevel=0, xf=X@T(sx*.235, -.02, sz*.305), **W)
    if kind == 'Archer':
        arm(1, (.36, -.3, .5), (.33, -.08, .47)); arm(-1, (-.12, -.33, .5), (-.36, -.16, .47))
        X = T(.36, -.37, .5)@R('Z', 0)@R('Y', 6)
        bow(m, X, .66, hexc('8a4f26'), GOLD)
        A = T(-.12, -.4, .52); m.j['arrow'] = V((-.12, -.4, .52)); m.b = 'arrow'
        m.add(limb((0, 0, 0), (.62, 0, .0), [(0, .009, .009), (1, .009, .009)], 6), hexc('8a5c34'), bevel=0, xf=A, **W)
        m.add(limb((.6, 0, 0), (.72, 0, 0), [(0, .035, .012), (1, .002, .002)], 4), STEEL*1.4, 'Metal', bevel=0, xf=A, **W)
        for q in range(3): m.add(plate([(0, 0), (.1, 0), (.07, .035), (-.02, .035)], .006), CLOTH*1.4, bevel=0, xf=A@R('X', 120*q), **W)
        m.b = 'spine_02'
        Q0, Q1 = V((.08, .27, .3)), V((-.27, .22, .74))
        m.add(limb(Q0, Q1, [(0, .06, .06), (1, .08, .08)], 8), glove, bevel=.008)
        for t in (.08, .93): m.add(limb(Q0, Q1, [(t, .083, .083), (t+.08, .086, .086)], 8), GOLD, 'Metal', bevel=.005)
        for i in range(5):
            F = frame(Q0, Q1)@T(.04*cos(i*1.257), .04*sin(i*1.257), .55+.02*(i % 2))
            m.add(limb((0, 0, -.1), (0, 0, .13), [(0, .008, .008), (1, .008, .008)], 5), LEATHER, bevel=0, xf=F)
            for q in range(3): m.add(plate([(0, .04), (.032, .06), (.032, .13), (0, .14)], .006), CLOTH*1.5, bevel=0, xf=F@R('Z', 120*q))
    if kind == 'Banner':
        arm(1, (.38, -.22, .48), (.35, -.02, .42)); arm(-1, (-.36, -.12, .34))
        X = T(.35, -.29, 0)@R('Y', 5); m.j['weapon'] = V((.38, -.26, .48))
        m.add(limb((0, 0, .03), (0, 0, 1.36), [(0, .026, .026), (1, .026, .026)], 8), hexc('6d4428'), bevel=.003, xf=X, **W)
        for z in (.03, .62, 1.28): m.add(lathe([(.034, z), (.044, z+.02), (.034, z+.06)], 8), GOLD, 'Metal', bevel=.004, xf=X, **W)
        m.add(lathe([(.03, 1.35), (.06, 1.42), (.005, 1.56)], 6), GOLD, 'Metal', bevel=.006, xf=X, **W)
        def flag(u, v): return V((.03+u*.62, -.055*sin(u*7)*u**.5, 1.3-.42*v-.05*sin(u*3)+(.09*(1-abs(2*v-1))*0 if u < .99 else 0)-u*.03))
        m.j['flag'] = X@V((.03, 0, 1.08)); Xi = X.inverted()
        m.b = lambda co: (lambda t: {'weapon': 1-t, 'flag': t})(max(0, min(1, ((Xi@co).x-.03)/.3)))
        m.add(sheet(flag, 14, 6, .018), CLOTH*1.12, bevel=0, grad=(.7, 1.2), xf=X, **W)
        for v in (0, 1): m.add(tube([flag(i/14, v) for i in range(15)], [.014, .014], 5, 14), GOLD, 'Metal', bevel=0, xf=X, **W)
        m.add(tube([flag(1, i/4) for i in range(5)], [.014, .014], 5, 4), GOLD, 'Metal', bevel=0, xf=X, **W)
        for s in (-1, 1):
            b = plate([(.31+x*.19, 1.06+z*.19) for x, z in ROOK], .012)
            for q in range(1, 8): bmesh.ops.bisect_plane(b, geom=b.verts[:]+b.edges[:]+b.faces[:], plane_co=(.21+.025*q, 0, 0), plane_no=(1, 0, 0))
            for v in b.verts: u = (v.co.x-.03)/.62; v.co.y += s*.012+(.006)-.055*sin(u*7)*max(u, 0)**.5; v.co.z -= .05*sin(u*3)+u*.03-.03
            m.add(b, IVORY, bevel=0, xf=X, **W)
    return m.finish()

def bordered(m, o, xf, c, d=.035, fold=.25, k=.045, rim=GOLD, **kw):
    cx = sum(p[0] for p in o)/len(o); cz = sum(p[1] for p in o)/len(o)
    w = max(p[0] for p in o)-min(p[0] for p in o); h = max(p[1] for p in o)-min(p[1] for p in o)
    m.add(plate(o, d, fold), rim, 'Metal', bevel=.008, xf=xf, edge=.45, **kw)
    m.add(plate([(cx+(x-cx)*(1-2*k/w), cz+(z-cz)*(1-2*k/h)) for x, z in o], d+.014, fold), c, 'Metal' if c in (STEEL, DARK) else 'Paint', bevel=.007, xf=xf, edge=.3 if c in (STEEL, DARK) else .08, **kw)

def face(m, z, skin, hair, y=0, k=1):
    X = T(0, y, z)@S(k)
    m.add(body([(-.17, .085, .1, -.03), (-.08, .135, .15), (.06, .15, .16), (.11, .13, .13)], 10), skin, bevel=.012, xf=X, edge=.05)
    m.add(hull([V(p) for p in ((-.022, -.15, .07), (.022, -.15, .07), (-.04, -.15, -.035), (.04, -.15, -.035), (0, -.215, -.02), (0, -.17, .07), (0, -.16, -.05))]), skin*1.1, bevel=.007, xf=X, edge=.05)
    for s in (-1, 1):
        m.add(hull([V((s*x, yy, zz)) for x, yy, zz in ((.03, -.14, -.02), (.12, -.12, .0), (.13, -.08, -.04), (.05, -.14, -.06), (.08, -.16, -.03))]), skin*1.06, bevel=.006, xf=X, edge=.05)
        m.add(ball(.03, .012, .016, 1), hexc('f4eee0'), bevel=0, xf=X@T(s*.065, -.152, .033), grad=(1, 1))
        m.add(ball(.012, .008, .014, 1), hexc('1d2a35'), bevel=0, xf=X@T(s*.06, -.163, .033), grad=(1, 1))
        m.add(hull([V((s*x, yy, zz)) for x, yy, zz in ((.018, -.18, .05), (.02, -.17, .085), (.13, -.13, .085), (.12, -.135, .115), (.018, -.13, .06), (.13, -.1, .1), (.07, -.175, .095))]), hair, bevel=.005, xf=X, edge=.1)

def beard(m, z, hair, L=.26, y=0, k=1, tilt=6):
    X = T(0, y, z)@S(k)
    for row, (zz, r, n, l) in enumerate(((-.12, .12, 7, L*.9), (-.07, .145, 7, L*.8), (-.02, .152, 6, L*.55))):
        for i in range(n):
            a = lerp(-82, 82, i/(n-1)) if row < 2 else (-1 if i < n//2 else 1)*(50+16*(i % (n//2)))
            m.add(leaf(l*(1.15-abs(a)/170), .1, .03, .12), hair*random.uniform(.9, 1.15), bevel=.006, xf=X@R('Z', a)@T(0, -r, zz)@R('X', -tilt), edge=.12, grad=(.75, 1.15))
    for s in (-1, 1): m.add(tube([(s*.008, -.195, -.05), (s*.07, -.19, -.07), (s*.13, -.15, -.13)], [.028, .034, .006], 6, 5), hair*1.15, bevel=.004, xf=X)

WCAPE = knots([(1.58, 'spine_02'), (1.38, 'cape_01'), (.88, 'cape_02'), (.38, 'cape_03')])
def captain():
    m = Model('SM_Captain', 2.2); m.seg = 2
    dome = lambda rx, ry, h, k=.55: body([(0, rx, ry), (h*.45, rx*.93, ry*.93), (h*.82, rx*.68, ry*.68), (h, rx*k*.6, ry*k*.6)], 8, 3)
    M = dict(mat='Metal')
    m.j.update(pelvis=(0, 0, .97), spine_01=(0, 0, 1.08), spine_02=(0, 0, 1.28), head=(0, 0, 1.72), plume=(0, .05, 2.28), cape_01=(0, .3, 1.6), cape_02=(0, .4, 1.12), cape_03=(0, .47, .62))
    for s in (-1, 1):
        q = LR(s); m.j.update({'thigh_'+q: (s*.17, 0, .95), 'calf_'+q: (s*.255, 0, .55), 'foot_'+q: (s*.265, .01, .16)}); m.b = 'thigh_'+q
        m.add(limb((s*.17, 0, .95), (s*.25, 0, .48), [(0, .16, .17), (1, .135, .14)], 8), DARK*.8, bevel=.012)
        m.b = 'calf_'+q
        m.add(body([(.1, .125, .14), (.28, .155, .165), (.42, .175, .18), (.5, .2, .205)], 8, 2.6), STEEL*.9, bevel=.016, xf=T(s*.265, .01, 0), edge=.4, **M)
        m.add(body([(.485, .207, .212), (.53, .205, .21)], 8, 2.6), DARK, bevel=.01, xf=T(s*.265, .01, 0), **M)
        m.add(hull([V((x, y, z)) for x, y, z in ((0, -.31, .57), (-.13, -.2, .66), (.13, -.2, .66), (-.15, -.18, .5), (.15, -.18, .5), (0, -.24, .42), (0, -.24, .73), (-.15, 0, .56), (.15, 0, .56), (0, 0, .7), (0, 0, .46))]), STEEL*1.12, bevel=.016, xf=T(s*.255, .02, 0), edge=.45, **M)
        F = T(s*.27, 0, 0)@R('Z', s*12); m.b = 'foot_'+q
        m.add(body([(0, .155, .235, -.08), (.07, .16, .24, -.08), (.15, .125, .16, -.03), (.2, .12, .13, 0)], 8, 2.8), DARK*1.1, bevel=.018, xf=F, edge=.35, **M)
        m.add(hull([V(p) for p in ((-.13, -.33, 0), (.13, -.33, 0), (-.1, -.37, .0), (.1, -.37, 0), (-.15, -.17, 0), (.15, -.17, 0), (-.11, -.32, .09), (.11, -.32, .09), (-.12, -.16, .15), (.12, -.16, .15))]), STEEL, bevel=.016, xf=F, edge=.45, **M)
        # upper arm / pauldron
        P = T(s*.55, .01, 1.55)@R('Y', s*20); m.b = lambda co, q=q: {'spine_02': .5, 'upperarm_'+q: .5}
        for z, rx, ry, h, c in ((-.21, .2, .22, .14, STEEL*.85), (-.1, .26, .265, .15, STEEL*.95), (.0, .325, .31, .19, STEEL*1.1)):
            m.add(dome(rx, ry, h), c, bevel=.018, xf=P@T(s*.03, 0, z), edge=.4, **M)
            m.add(body([(-.025, rx*1.05, ry*1.05), (.04, rx*1.035, ry*1.035)], 8, 3), GOLD, bevel=.01, xf=P@T(s*.03, 0, z), edge=.5, **M)
        m.add(hull([V(p) for p in ((s*.2, -.13, -.02), (s*.2, .13, -.02), (s*.345, -.12, -.02), (s*.345, .12, -.02), (s*.375, 0, -.02), (s*.27, -.09, .12), (s*.27, .09, .12), (s*.33, 0, .13), (s*.2, 0, .1))]), GOLD, bevel=.012, xf=P@T(s*.01, 0, .01), edge=.5, **M)
    # skirt, tassets, tabard
    m.b = skirt(.97, .4)
    m.add(body([(.6, .37, .3), (.75, .34, .27), (.97, .3, .23)], 12, 2.2), TEAL*.8, bevel=.01, edge=.05)
    ta = [(-.115, 0), (.115, 0), (.145, -.24), (0, -.35), (-.145, -.24)]
    for a in (42, 82, 122, 160, -42, -82, -122, -160):
        X = R('Z', a)@T(0, -(.27+.06*abs(sin(radians(a)))), .97)@R('X', -14); bordered(m, ta, X, STEEL)
    bordered(m, [(-.12, 0), (.12, 0), (.15, -.42), (0, -.58), (-.15, -.42)], T(0, -.3, .96)@R('X', -7), TEAL*1.15, .04, .15)
    # torso
    m.b = knots([(1.32, 'spine_02'), (1.14, 'spine_01'), (.98, 'pelvis')])
    m.add(body([(.92, .29, .21), (1.1, .3, .22), (1.28, .38, .26), (1.5, .42, .27), (1.63, .3, .22), (1.72, .17, .16)], 12, 2.4), STEEL*.85, bevel=.016, **M)
    for i, z in enumerate((1.0, 1.08)): m.add(body([(z, .325-.0*i, .265), (z+.085, .315, .255)], 10, 2.4), STEEL*(.95+.08*i), bevel=.014, edge=.4, **M)
    m.b = 'spine_02'
    q = [(0, -.345, 1.4), (0, -.3, 1.14), (0, -.29, 1.64)]
    for s in (-1, 1): q += [(s*.2, -.27, 1.15), (s*.34, -.23, 1.26), (s*.38, -.21, 1.46), (s*.26, -.24, 1.62), (s*.24, -.315, 1.42), (s*.36, -.05, 1.3), (s*.38, -.05, 1.5), (s*.2, -.1, 1.62)]
    m.add(hull([V(p) for p in q]), STEEL*1.05, bevel=.018, edge=.45, **M)
    m.add(tube([(-.27, -.26, 1.64), (-.13, -.315, 1.6), (0, -.33, 1.57), (.13, -.315, 1.6), (.27, -.26, 1.64)], [.03, .036, .03], 6, 8), GOLD, bevel=.005, **M)
    m.b = 'spine_02'
    m.add(tube([(-.31, -.24, 1.17), (-.15, -.32, 1.12), (0, -.35, 1.08), (.15, -.32, 1.12), (.31, -.24, 1.17)], [.025, .03, .025], 6, 8), GOLD, bevel=.005, **M)
    m.add(plate([(x*.13, z*.135) for x, z in EMBLEM], .05, .22), IVORY, bevel=.006, xf=T(0, -.318, 1.33)@R('X', -9), edge=.15)
    m.b = 'pelvis'
    m.add(body([(.92, .34, .285), (1.02, .34, .285)], 12, 2.3), LEATHER, bevel=.014)
    for s in (-1, 1): m.add(box(.1, .05, .13), GOLD, bevel=.014, xf=T(s*.2, -.275, .97)@R('Z', s*18), edge=.5, **M)
    D = T(0, -.29, .97)@R('X', 90)
    m.add(lathe([(.13, 0), (.13, .035), (.105, .06)], 4, 0), GOLD, bevel=.012, xf=D, edge=.5, **M); m.add(lathe([(.08, .05), (.075, .075), (.02, .1)], 4, 0), STEEL*1.3, bevel=.006, xf=D, edge=.5, **M)
    # arms
    def arm(s, el, h):
        sh, el, h = V((s*.55, 0, 1.45)), V(el), V(h); d = (h-el).normalized(); q = LR(s)
        m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q
        m.add(limb(sh, el, [(0, .13, .13), (1, .12, .12)], 8), TEAL*.85, bevel=.012, edge=.1)
        m.add(limb(sh, el, [(.62, .145, .145), (.8, .145, .145)], 8), GOLD, bevel=.012, edge=.5, **M)
        m.b = 'lowerarm_'+q
        m.add(ball(.14, sub=1), STEEL, bevel=.014, xf=T(*el), edge=.4, **M)
        m.add(limb(el, h, [(.1, .15, .15), (.3, .165, .165), (.78, .12, .12)], 8), STEEL, bevel=.016, edge=.4, **M)
        m.add(limb(el, h, [(.06, .172, .172), (.19, .176, .176)], 8), GOLD, bevel=.012, edge=.5, **M)
        m.add(limb(el, h, [(.72, .13, .13), (.82, .138, .138)], 8), GOLD, bevel=.01, edge=.5, **M)
        m.b = 'hand_'+q
        fist(m, h, LEATHER*1.05, 1.25, d)
    arm(-1, (-.74, .02, 1.14), (-.79, -.2, .88)); arm(1, (.74, .02, 1.14), (.7, -.22, .98))
    # war hammer
    m.b = 'weapon'; m.j['weapon'] = V((-.79, -.28, .87))
    A, B = V((-.68, -.12, 1.02)), V((-1.03, -.62, .58)); H = dict(grp='Weapon')
    m.add(limb(A, B, [(0, .034, .034), (1, .038, .038)], 8), hexc('6b4129'), bevel=.004, **H)
    for t in (-.04, .3, .7): m.add(limb(A, B, [(t, .05, .05), (t+.06, .05, .05)], 8), GOLD, bevel=.008, **H, **M)
    X = frame(A, B)@T(0, 0, (B-A).length-.02)@R('Y', 90)@S(.84)
    m.add(box(.34, .34, .34), STEEL*.95, bevel=.03, xf=X, edge=.4, **H, **M)
    for s in (-1, 1):
        m.add(box(.31, .31, .15, 1.2), STEEL*1.12, bevel=.035, xf=X@R('X', 0 if s > 0 else 180)@T(0, 0, .22), edge=.5, **H, **M)
        m.add(box(.36, .36, .045), DARK, bevel=.012, xf=X@T(0, 0, s*.125), **H, **M)
    # kite shield
    m.b = 'shield'; m.j['shield'] = V((.72, -.3, .95))
    sh = mirror([(0, -.72), (.2, -.48), (.33, -.1), (.36, .42), (.14, .5), (0, .6)]); X = T(.8, -.42, .92)@R('Z', 20)@R('Y', -2); G = dict(grp='Shield')
    m.add(plate([(x*1.12, z*1.08) for x, z in sh], .07, .3), STEEL, bevel=.018, xf=X, edge=.5, **G, **M)
    m.add(plate([(x*.95, z*.96) for x, z in sh], .095, .3), GOLD, bevel=.012, xf=X, edge=.5, **G, **M)
    m.add(plate([(x*.82, z*.86) for x, z in sh], .115, .3), TEAL*1.1, bevel=.012, xf=X, edge=.1, grad=(.7, 1.2), **G)
    m.add(plate([(x*.21, z*.27) for x, z in EMBLEM], .03, .3), IVORY, bevel=.007, xf=X@T(0, -.11, .02), edge=.15, **G)
    for x, z in ((0, .59), (.35, .38), (-.35, .38), (.3, -.13), (-.3, -.13)): m.add(ball(.026, sub=1), STEEL*1.4, bevel=0, xf=X@T(x*1.0, -.075+abs(x)*.3, z), **G, **M)
    # head
    m.b = 'head'
    m.add(limb((0, 0, 1.62), (0, 0, 1.76), [(0, .13, .13), (1, .11, .11)], 8), SKIN*.8, bevel=0)
    face(m, 1.86, SKIN, ORANGE, -.05, 1.1); beard(m, 1.86, ORANGE, .27, -.075, 1.15, 24)
    m.add(body([(1.92, .195, .215, 0), (2.0, .2, .22, 0), (2.1, .165, .185, .005), (2.17, .08, .1, .01)], 12, 2.1), STEEL*1.05, bevel=.014, edge=.4, **M)
    def guard(u, v): a = radians(lerp(-112, 112, u)); r = lerp(1, 1.13, v**2); return V((sin(a)*.195*r, cos(a)*.215*r, lerp(1.96, 1.72, v)))
    m.add(sheet(guard, 14, 3, .025), STEEL*.95, bevel=0, **M); m.add(tube([guard(i/14, 1) for i in range(15)], [.016, .016], 5, 14), GOLD, bevel=0, **M)
    for s in (-1, 1): m.add(plate([(-.05, .0), (.05, 0), (.045, -.17), (0, -.23), (-.05, -.16)], .028), STEEL*1.1, bevel=.008, xf=R('Z', s*62)@T(0, -.19, 1.95), edge=.4, **M)
    m.add(body([(1.925, .207, .23), (1.975, .209, .232)], 12, 2.1), GOLD, bevel=.008, edge=.5, **M)
    m.add(tube([(0, -.235, 1.93), (0, -.222, 2.04), (0, -.1, 2.17), (0, .06, 2.2), (0, .2, 2.07), (0, .23, 1.95)], [.026, .03, .026], 6, 10), GOLD, bevel=.004, **M)
    m.add(hull([V(p) for p in ((-.022, -.225, 1.96), (.022, -.225, 1.96), (0, -.26, 1.95), (-.016, -.21, 1.83), (.016, -.21, 1.83), (0, -.25, 1.83), (0, -.2, 1.8))]), GOLD, bevel=.005, **M)
    m.add(lathe([(.07, 2.15), (.055, 2.22), (.075, 2.27)], 8), GOLD, bevel=.01, edge=.5, **M)
    pl = hexc('12857b'); m.b = lambda co: (lambda t: {'head': 1-t, 'plume': t})(max(0, min(1, (co.y+.02)/.35)))
    for i in range(11):
        u = (i/10-.5)*2; k = 1-.25*abs(u); e = random.uniform(-.03, .03)
        m.add(tube([(u*.03, 0, 2.22), (u*.1, -.03, 2.36*1.0+.04*k), (u*.17, .15, 2.45+.04*k+e), (u*.19, .36, 2.33+e), (u*.17, .47+e, 2.08), (u*.09, .5+e, 1.86+.12*abs(u))], [.03, .05, .062, .06, .045, .004], 5, 12, 1.2), pl*random.uniform(.85, 1.25), bevel=.006, edge=.1, grad=(.6, 1.15))
    # split cape
    m.b = WCAPE
    def cp(u, v):
        x = (u-.5)*2; w = lerp(.4, .68, v**.8); sl = .09*max(0, v-.42)*(1 if x > 0 else -1)*(1-abs(x))
        return V((x*w+sl, lerp(.31, .52, v)-.2*x*x*(1-.35*v)+.035*sin(u*25)*v, lerp(1.63, .14, v)+.05*abs(x)*v))
    for a, b in ((0, .499), (.501, 1)):
        f = lambda u, v, a=a, b=b: cp(lerp(a, b, u), v)
        m.add(sheet(f, 9, 12, .025), TEAL, bevel=0, grad=(.6, 1.12), grp='Cape', jit=.03)
        m.add(sheet(lambda u, v: f(u, lerp(.94, 1.0, v)), 9, 1, .045), GOLD, bevel=0, grp='Cape', **M)
        for e in ((0, .1) if a == 0 else (.9, 1), (.92, 1) if a == 0 else (0, .08)):
            lo = 0 if (e[0] == 0) == (a == 0) else .45
            m.add(sheet(lambda u, v: f(lerp(*e, u), lerp(lo, 1, v)), 1, 10, .042), GOLD, bevel=0, grp='Cape', **M)
    m.add(plate([(x*.2, z*.24) for x, z in EMBLEM], .03), IVORY, bevel=.006, xf=T(0, .39, 1.12)@R('Z', 180)@R('X', -9.5), grp='Cape', edge=.1)
    return m.finish()

def hunter():
    m = Model('SM_Hunter', 2.0); m.seg = 2; g = random.Random(6); M = dict(mat='Metal')
    pants, vest = hexc('33302f'), hexc('5d3d29')
    m.j.update(pelvis=(0, 0, .95), spine_01=(0, 0, 1.05), spine_02=(0, 0, 1.24), head=(0, 0, 1.64), cape_01=(0, .27, 1.52), cape_02=(0, .36, 1.1), cape_03=(0, .42, .7))
    for s in (-1, 1):
        q = LR(s); m.j.update({'thigh_'+q: (s*.15, 0, .93), 'calf_'+q: (s*.195, 0, .52), 'foot_'+q: (s*.225, .01, .14)}); m.b = 'thigh_'+q
        m.add(limb((s*.15, 0, .95), (s*.21, 0, .4), [(0, .15, .16), (.5, .135, .145), (1, .11, .12)], 8), pants, bevel=.01, edge=.08, b=lambda co, q=q: (lambda t: {'thigh_'+q: 1-t, 'calf_'+q: t})(max(0, min(1, (.56-co.z)/.08))))
        X = T(s*.225, 0, 0); m.b = 'calf_'+q
        m.add(body([(.1, .1, .115), (.28, .115, .125), (.42, .13, .14)], 8), LEATHER, bevel=.012, xf=X)
        m.add(body([(.37, .145, .155), (.4, .155, .165), (.48, .15, .16)], 8), LEATHER*1.35, bevel=.014, xf=X)
        for z in (.17, .27): m.add(body([(z, .122, .137), (z+.04, .124, .139)], 8), LEATHER*.65, bevel=.006, xf=X)
        F = X@R('Z', s*14); m.b = 'foot_'+q
        m.add(body([(0, .115, .2, -.075), (.035, .12, .205, -.075), (.1, .108, .175, -.055), (.17, .1, .12, 0)], 10, 2.5), LEATHER*1.1, bevel=.013, xf=F)
        m.add(body([(0, .125, .21, -.075), (.03, .125, .21, -.075)], 10, 2.5), LEATHER*.5, bevel=.006, xf=F)
    # tunic skirt panels
    m.b = skirt(.97, .42)
    m.add(body([(.62, .31, .25), (.8, .28, .22), (1.0, .24, .19)], 12, 2.2), GREEN*.75, bevel=.01, edge=.05)
    pn = [(-.12, 0), (.12, 0), (.17, -.33), (0, -.42), (-.17, -.33)]
    for a in (48, 95, 145, -48, -95, -145): bordered(m, pn, R('Z', a)@T(0, -(.21+.05*abs(sin(radians(a)))), .98)@R('X', -13), GREEN, .025, .25, .035)
    bordered(m, [(-.095, 0), (.095, 0), (.125, -.4), (0, -.53), (-.125, -.4)], T(0, -.265, .97)@R('X', -8), GREEN*1.2, .03, .15, .035)
    # torso
    m.b = knots([(1.3, 'spine_02'), (1.12, 'spine_01'), (.96, 'pelvis')])
    m.add(body([(.94, .245, .185), (1.1, .25, .19), (1.3, .34, .225), (1.46, .36, .22), (1.57, .24, .17), (1.65, .12, .12)], 12, 2.3), vest, bevel=.014, edge=.15)
    q = [(0, -.27, 1.34), (0, -.2, 1.05)]
    for s in (-1, 1): m.add(hull([V((s*x, y, z)) for x, y, z in ((.02, -.25, 1.24), (.02, -.24, 1.5), (.28, -.18, 1.5), (.32, -.13, 1.34), (.2, -.2, 1.2), (.14, -.285, 1.36), (.05, -.1, 1.3), (.28, -.05, 1.4))]), vest*1.18, bevel=.016, edge=.2)
    for i, z in enumerate((1.05, 1.13)): m.add(body([(z, .264, .206), (z+.06, .27, .21)], 12, 2.3), vest*(.8+.1*i), bevel=.01)
    m.add(tube([(-.3, -.12, 1.52), (-.12, -.285, 1.38), (.08, -.275, 1.2), (.25, -.17, 1.04)], [.045, .045], 4, 10, .35, up=(0, 1, 0)), LEATHER*1.5, bevel=.006)
    m.add(tube([(.3, -.12, 1.52), (.12, -.295, 1.38), (-.08, -.285, 1.2), (-.25, -.18, 1.04)], [.045, .045], 4, 10, .35, up=(0, 1, 0)), LEATHER*1.4, bevel=.006)
    D = T(0, -.29, 1.29)@R('X', 90)
    m.add(lathe([(.085, 0), (.085, .025), (.065, .04)], 4, 0), GOLD, bevel=.008, xf=D, edge=.5, **M); m.add(lathe([(.045, .03), (.03, .06)], 4, 0), LEATHER, bevel=.004, xf=D)
    m.b = 'pelvis'
    m.add(body([(.925, .285, .232), (1.02, .285, .232)], 12, 2.3), LEATHER*1.15, bevel=.012)
    X = T(0, -.24, .972)
    m.add(box(.19, .05, .165), GOLD, bevel=.016, xf=X, edge=.5, **M); m.add(box(.12, .06, .095), LEATHER*.7, bevel=.006, xf=X); m.add(box(.03, .08, .1), GOLD, bevel=.008, xf=X, **M)
    X = T(-.25, -.2, .87)@R('Z', -38)
    m.add(box(.18, .1, .18, 1.08), LEATHER*1.3, bevel=.02, xf=X); m.add(box(.2, .12, .09, .95), LEATHER*1.55, bevel=.016, xf=X@T(0, -.004, .07)); m.add(box(.04, .13, .05), GOLD, bevel=.008, xf=X@T(0, -.006, .025), **M)
    # bare arms, bracers
    def arm(s, el, h):
        sh, el, h = V((s*.38, 0, 1.45)), V(el), V(h); d = (h-el).normalized(); q = LR(s)
        m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q
        m.add(ball(.135, .13, .14, 2), SKIN, bevel=0, xf=T(*sh), smooth=True)
        m.add(limb(sh, el, [(0, .105, .11), (.35, .12, .125), (.7, .098, .1), (1, .082, .085)], 10, 2), SKIN, bevel=.006, edge=.03, grad=(.8, 1.05))
        m.b = 'lowerarm_'+q
        m.add(limb(el, h, [(-.08, .085, .085), (.25, .1, .1), (.9, .07, .07)], 10, 2), SKIN, bevel=.006, edge=.03)
        m.add(limb(el, h, [(.2, .112, .112), (.8, .09, .09)], 8), LEATHER, bevel=.01)
        for t in (.18, .45, .7): m.add(limb(el, h, [(t, .122-.03*t, .122-.03*t), (t+.12, .118-.03*t, .118-.03*t)], 8), LEATHER*1.45, bevel=.008)
        m.b = 'hand_'+q
        fist(m, h, LEATHER*.9, 1.0, d, skin=SKIN)
    arm(-1, (-.55, .03, 1.17), (-.6, -.12, .88)); arm(1, (.55, .02, 1.17), (.63, -.23, 1.0))
    # leaf cloak
    m.b = WCAPE
    def lf(a, r, z, L, W, tilt, k=1): m.add(leaf(L*g.uniform(.92, 1.08), W, .028, .1), mix(LEAF, hexc('3f7a2a'), g.uniform(0, .75))*k, bevel=.007, xf=R('Z', a+g.uniform(-3, 3))@T(0, -r, z)@R('X', -tilt)@R('Y', g.uniform(-5, 5)), edge=.18, grad=(.7, 1.25), grp='Cape')
    def back(u, v): a = radians(lerp(-88, 88, u)); r = lerp(.27, .45, v); return V((sin(a)*r*1.1, cos(a)*r*.9+.02, lerp(1.56, .5, v)))
    m.add(sheet(back, 10, 5, .02), hexc('234f22'), bevel=0, grp='Cape')
    for z, r, n, sp, L, W, t in ((.72, .43, 7, 72, .5, .24, 9), (.93, .4, 8, 82, .48, .24, 10), (1.14, .37, 7, 84, .46, .24, 10), (1.34, .34, 8, 92, .44, .23, 11), (1.5, .29, 7, 95, .4, .22, 14)):
        for i in range(n): lf(180+lerp(-sp, sp, i/(n-1)), r, z, L, W, t, 1.0+.12*(z-1))
    for s in (-1, 1):
        m.b = lambda co, q=LR(s): {'spine_02': .75, 'upperarm_'+q: .25}
        for a, z, r, L in ((62, 1.52, .36, .34), (92, 1.55, .37, .38), (122, 1.53, .36, .36), (76, 1.6, .25, .33), (108, 1.6, .25, .33), (45, 1.58, .23, .27)): lf(s*a, r, z+.09, L*1.1, .22, 54, 1.12)
    # antler pauldron on the right shoulder
    m.b = lambda co: {'spine_02': .7, 'upperarm_r': .3}
    m.add(hull([V((-.44, 0, 1.6))+V((x*.24, y*.23, z*.17)) for x, y, z in ((-1, 0, -.7), (-.7, -.7, -.7), (0, -1, -.5), (.6, -.6, 0), (.7, .3, .1), (0, 1, -.4), (-.7, .7, -.7), (-.6, -.4, .5), (0, -.5, .9), (.2, .3, 1), (-.5, .4, .6))]), BONE*.85, bevel=.016, edge=.35)
    for P, r in (([(-.5, -.06, 1.66), (-.72, -.08, 1.68), (-.86, -.08, 1.82), (-.83, -.06, 2.02)], .075), ([(-.44, .04, 1.7), (-.58, .06, 1.84), (-.62, .06, 2.0), (-.53, .04, 2.16)], .065), ([(-.52, -.12, 1.6), (-.72, -.2, 1.55), (-.86, -.24, 1.6), (-.93, -.22, 1.72)], .06), ([(-.36, .1, 1.68), (-.42, .2, 1.84), (-.4, .24, 1.96), (-.32, .22, 2.04)], .048), ([(-.74, -.08, 1.7), (-.88, -.02, 1.68), (-.98, .02, 1.76)], .045)):
        m.add(tube(P, [r, r*.95, r*.65, .004], 6, 9), BONE, bevel=.008, edge=.35, grad=(.72, 1.15))
    # head
    m.b = 'head'
    m.add(limb((0, 0, 1.56), (0, 0, 1.68), [(0, .12, .12), (1, .1, .1)], 8), SKIN*.75, bevel=0)
    hair = hexc('2a1a14'); face(m, 1.76, SKIN*.92, hair, -.045, .96); beard(m, 1.75, hair*1.3, .24, -.05, .98)
    st = [(0, 1.5, .27, .22, 0, .0), (.2, 1.62, .21, .2, 0, .0), (.42, 1.78, .205, .215, 0, -.01), (.62, 1.92, .165, .2, 0, .0), (.82, 2.01, .09, .12, 0, .05), (1, 2.05, .01, .02, 0, .16)]
    b, e = hood(st, 122, .62); m.add(b, GREEN*1.15, bevel=0, grad=(.65, 1.2)); trim(m, e, .017, GREEN*1.8, seg=28)
    m.add(ball(.17, .15, .19, 2), BLACK, bevel=0, xf=T(0, .035, 1.79))
    # quiver
    m.b = 'spine_02'
    A, B = V((-.16, .47, .98)), V((.27, .36, 1.68)); Q = dict(grp='Quiver')
    m.add(limb(A, B, [(0, .075, .075), (.06, .09, .09), (1, .12, .12)], 8), LEATHER*1.2, bevel=.012, **Q)
    for t in (.12, .5): m.add(limb(A, B, [(t, .104+.02*t, .104+.02*t), (t+.06, .108+.02*t, .108+.02*t)], 8), LEATHER*1.8, bevel=.008, **Q)
    m.add(limb(A, B, [(.93, .13, .13), (1.02, .135, .135)], 8), GOLD*.9, bevel=.01, **Q, **M)
    for i in range(8):
        F = frame(A, B)@T(.07*cos(i*2.4)*(i/7)**.5, .07*sin(i*2.4)*(i/7)**.5, .8+g.uniform(-.02, .04))
        m.add(limb((0, 0, -.1), (0, 0, .2), [(0, .008, .008), (1, .008, .008)], 5), LEATHER*1.6, bevel=0, xf=F, **Q)
        for k in range(3): m.add(plate([(0, .06), (.035, .08), (.035, .19), (0, .21)], .008), IVORY, bevel=0, xf=F@R('Z', 120*k+i*20), **Q)
    # bow with bone blades
    m.b = 'weapon'
    X = T(.63, -.33, 1.0)@R('Z', 8)@R('Y', 14); bow(m, X, 1.05, hexc('4d3023'), BONE)
    for s in (-1, 1):
        m.add(tube([(.1, 0, s*.5), (.03, 0, s*.74), (-.12, 0, s*.9), (-.3, 0, s*.93)], [.05, .088, .066, .003], 4, 9, .36, up=(0, 1, 0)), BONE, bevel=.009, xf=X, edge=.4, grp='Weapon')
        m.add(tube([(.09, 0, s*.62), (.17, 0, s*.72), (.2, 0, s*.83)], [.035, .03, .003], 4, 4, .45, up=(0, 1, 0)), BONE, bevel=.005, xf=X, edge=.4, grp='Weapon')
    # nocked arrow: only used by the rigged version, which hides it between shots
    m.b = 'arrow'; m.j['arrow'] = X@V((-.03, 0, .04)); A = X@T(-.03, 0, .04); N = dict(grp='Arrow')
    m.add(limb((0, 0, 0), (1.12, 0, 0), [(0, .011, .011), (1, .011, .011)], 6), LEATHER*1.8, bevel=0, xf=A, **N)
    m.add(limb((1.08, 0, 0), (1.26, 0, 0), [(0, .045, .016), (1, .002, .002)], 4), BONE, bevel=0, xf=A, **N)
    for k in range(3): m.add(plate([(.02, 0), (.18, 0), (.14, .05), (0, .05)], .008), IVORY, bevel=0, xf=A@R('X', 120*k), **N)
    return m.finish()

COPPER = hexc('b8693c')
GCAPE = knots([(1.5, 'spine_02'), (1.32, 'cape_01'), (.92, 'cape_02'), (.5, 'cape_03')])
def gromnitsa():
    """storm mage of the outpost; reference: Art/Concepts/Gromnitsa.png"""
    m = Model('SM_Gromnitsa'); m.seg = 2; M = dict(mat='Metal')
    pants, vest, hair, skin = hexc('3a3a42'), hexc('4e3222'), hexc('1c1a22'), hexc('d8a07c')
    m.j.update(pelvis=(0, 0, .95), spine_01=(0, 0, 1.08), spine_02=(0, 0, 1.24), head=(0, 0, 1.6), cape_01=(0, .19, 1.5), cape_02=(0, .27, 1.1), cape_03=(0, .33, .7))
    for s in (-1, 1):
        q = LR(s); m.j.update({'thigh_'+q: (s*.11, 0, .93), 'calf_'+q: (s*.18, 0, .5), 'foot_'+q: (s*.215, .01, .13)})
        m.b = lambda co, q=q: (lambda t: {'thigh_'+q: 1-t, 'calf_'+q: t})(max(0, min(1, (.54-co.z)/.08)))
        m.add(limb((s*.105, 0, .97), (s*.205, 0, .38), [(0, .125, .135), (.45, .108, .115), (1, .085, .09)], 8), pants, bevel=.01, edge=.05)
        X = T(s*.215, 0, 0); m.b = 'calf_'+q
        m.add(body([(.1, .09, .105), (.26, .1, .112), (.4, .118, .125)], 8), LEATHER, bevel=.012, xf=X)
        m.add(body([(.38, .13, .137), (.47, .138, .145)], 8), LEATHER*1.35, bevel=.014, xf=X)
        m.add(body([(.13, .108, .122), (.17, .108, .122)], 8), LEATHER*.7, bevel=.008, xf=X)
        m.add(plate([(-.05, .18), (.05, .18), (.075, .41), (.055, .44), (-.055, .44), (-.075, .41)], .03, .3), STEEL*1.1, bevel=.01, xf=X@T(0, -.108, 0)@R('X', 3), edge=.4, **M)
        F = X@R('Z', s*12); m.b = 'foot_'+q
        m.add(body([(0, .1, .18, -.065), (.035, .104, .184, -.065), (.095, .094, .155, -.048), (.16, .088, .105, 0)], 8, 2.6), LEATHER*1.1, bevel=.013, xf=F)
        m.add(body([(0, .11, .19, -.065), (.03, .11, .19, -.065)], 8, 2.6), LEATHER*.5, bevel=.006, xf=F)
    # hips and robe panels
    m.b = 'pelvis'
    m.add(body([(.84, .185, .15), (.96, .205, .16), (1.13, .15, .125)], 10, 2.2), pants*.9, bevel=.01, edge=.05)
    m.b = skirt(1.14, .6, .62)
    side = [(-.07, 0), (.07, 0), (.12, -.5), (.1, -.54), (-.1, -.54), (-.12, -.5)]
    for a in (40, 84, -40, -84): bordered(m, side, R('Z', a)@T(0, -(.135+.035*abs(sin(radians(a)))), 1.14)@R('X', -13), TEAL*1.05, .022, .3, .026)
    bordered(m, [(-.068, 0), (.068, 0), (.1, -.76), (0, -.86), (-.1, -.76)], T(0, -.165, 1.14)@R('X', -9), TEAL*1.2, .028, .18, .026)
    # torso
    m.b = knots([(1.3, 'spine_02'), (1.15, 'spine_01'), (1.0, 'pelvis')])
    m.add(body([(1.06, .155, .13), (1.16, .138, .118), (1.28, .168, .14), (1.42, .2, .15), (1.5, .185, .13), (1.56, .1, .09)], 10, 2.3), vest*1.15, bevel=.012, edge=.15)
    for z in (1.2, 1.27): m.add(body([(z, .152+.12*(z-1.2), .13+.1*(z-1.2)), (z+.045, .16+.12*(z-1.2), .137+.1*(z-1.2))], 10, 2.3), vest*.8, bevel=.007)
    m.b = 'spine_02'
    m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.05, -.2, 1.4), (.13, -.16, 1.41), (.17, -.08, 1.38), (.07, -.12, 1.27), (.1, -.12, 1.53), (.02, -.14, 1.53))]), vest, bevel=.012)
    bordered(m, mirror([(0, -.185), (.085, -.165), (.165, -.07), (.165, .06), (.1, .13), (0, .13)]), T(0, -.183, 1.405)@R('X', 5), STEEL, .032, .42, .026)
    m.add(plate([(x*.088, z*.092) for x, z in EMBLEM], .03, .42), IVORY, bevel=.004, xf=T(0, -.215, 1.41)@R('X', 5), edge=.1)
    m.b = 'pelvis'
    m.add(body([(1.095, .172, .15), (1.185, .162, .142)], 10, 2.3), LEATHER*1.15, bevel=.012)
    X = T(0, -.158, 1.14); m.add(box(.135, .045, .125), GOLD, bevel=.014, xf=X, edge=.5, **M); m.add(box(.08, .055, .07), LEATHER*.6, bevel=.006, xf=X)
    # high collar, open at the front
    m.b = 'spine_02'
    def col(u, v): a = radians(lerp(-140, 140, u)); r = lerp(.125, .205, v**.8); return V((sin(a)*r, cos(a)*r*.95+.02, lerp(1.5, 1.73-.07*(abs(2*u-1)**3), v)))
    m.add(sheet(col, 10, 2, .024), TEAL*1.1, bevel=0, grad=(.7, 1.15))
    trim(m, [col(0, 0), col(0, .5)]+[col(i/10, 1) for i in range(11)]+[col(1, .5), col(1, 0)], .017, seg=32)
    # shoulders: leather pad on the right, steel with a lightning rod on the left
    m.b = lambda co: {'spine_02': .6, 'upperarm_r': .4}
    P = T(-.245, 0, 1.485)@R('Y', -28); m.add(body([(0, .105, .115), (.045, .095, .105), (.075, .055, .065)], 6, 2.6), LEATHER*1.3, bevel=.012, xf=P); m.add(body([(-.03, .112, .122), (.008, .112, .122)], 6, 2.6), LEATHER*.85, bevel=.008, xf=P)
    m.add(ball(.02, sub=1), STEEL*1.3, bevel=0, xf=P@T(-.03, -.09, .055), **M)
    m.b = lambda co: {'spine_02': .75, 'upperarm_l': .25}
    P = T(.275, 0, 1.49)@R('Y', 16)
    m.add(body([(0, .15, .155), (.07, .14, .145), (.13, .1, .105), (.16, .055, .06)], 8, 2.6), STEEL*1.05, bevel=.014, xf=P, edge=.4, **M)
    m.add(body([(-.035, .16, .165), (.02, .16, .165)], 8, 2.6), GOLD, bevel=.012, xf=P, edge=.5, **M)
    L = T(.285, .01, 1.63)
    for z, r in ((0, .058), (.045, .05)): m.add(lathe([(r*.8, z), (r, z+.012), (r, z+.03), (r*.8, z+.042)], 8), COPPER, bevel=.005, xf=L, **M)
    m.add(lathe([(.027, .08), (.024, .22), (.034, .235), (.034, .26)], 8), COPPER, bevel=.004, xf=L, **M)
    for x in (-1, 0, 1): m.add(tube([(0, 0, .245), (x*.06, 0, .27), (x*.068, 0, .32), (x*.062, 0, .4 if x else .43)], [.021, .021, .02, .004], 5, 7), COPPER*1.1, bevel=.003, xf=L, **M)
    # arms
    def arm(s, el, h):
        sh, el, h = V((s*.225, 0, 1.46)), V(el), V(h); d = (h-el).normalized(); q = LR(s)
        m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q
        m.add(limb(sh, el, [(-.12, .07, .075), (.2, .086, .09), (1.05, .068, .07)], 8), TEAL*.95, bevel=.01, edge=.05)
        m.b = 'lowerarm_'+q
        m.add(limb(el, h, [(-.1, .066, .068), (.3, .074, .074), (.95, .052, .052)], 8), TEAL*.85, bevel=.008, edge=.05)
        for t in (.22, .43, .64): m.add(limb(el, h, [(t, .083-.018*t, .083-.018*t), (t+.035, .1-.022*t, .1-.022*t), (t+.115, .1-.022*t, .1-.022*t), (t+.15, .083-.018*t, .083-.018*t)], 10, 2), COPPER, bevel=.005, edge=.5, **M)
        m.b = 'hand_'+q; return h, d
    glove = LEATHER*.95
    h, d = arm(-1, (-.35, .03, 1.23), (-.42, -.2, 1.02)); fist(m, h, glove, .8, d)
    W = h+d*.05; h, d = arm(1, (.36, .03, 1.22), (.45, -.13, .98)); H = frame(h, h+d)
    m.add(box(.055, .11, .11, .95), glove, bevel=.014, xf=H@T(0, 0, .045))
    for i in range(4): y = -.042+.028*i; m.add(tube([(0, y, .09), (.004, y*1.15, .14), (-.012, y*1.25, .185-.012*abs(i-1.5))], [.0165, .0155, .011], 5, 4), glove*1.08, bevel=0, xf=H)
    m.add(tube([(0, -.045, .03), (-.012, -.085, .07), (-.02, -.092, .115)], [.021, .018, .012], 5, 4), glove*1.08, bevel=0, xf=H)
    # staff
    m.b = 'weapon'; m.j['weapon'] = W; X = T(W.x, W.y, 0); G = dict(grp='Weapon'); wood = hexc('5a3826')
    m.add(lathe([(.034, .1), (.031, .6), (.033, 1.2), (.035, 1.66)], 8), wood, bevel=.004, xf=X, **G)
    m.add(lathe([(.036, .02), (.052, .045), (.052, .12), (.038, .15)], 8), STEEL, bevel=.008, xf=X, **G, **M)
    for i in range(5): m.add(lathe([(.041, .88+.055*i), (.045, .9+.055*i), (.041, .93+.055*i)], 8), LEATHER*1.4, bevel=.004, xf=X, **G)
    m.add(lathe([(.04, 1.6), (.062, 1.64), (.062, 1.68), (.045, 1.7), (.075, 1.76), (.06, 1.79)], 8), COPPER, bevel=.008, xf=X, edge=.5, **G, **M)
    for i in range(3): m.add(tube([(.03, 0, 1.75), (.13, 0, 1.81), (.15, 0, 1.9), (.115, 0, 2.06)], [.034, .034, .03, .005], 5, 9), COPPER*1.08, bevel=.005, xf=X@R('Z', 120*i-90), **G, **M)
    m.add(crystal(.07, .27), glowc('4aa8e0', 'c4f0ff'), 'Glow', bevel=.006, xf=X@T(0, 0, 1.78), edge=0, **G)
    # head
    m.b = 'head'
    m.add(limb((0, .01, 1.52), (0, 0, 1.68), [(0, .062, .062), (1, .058, .058)], 8), skin*.85, bevel=0)
    m.add(body([(1.662, .036, .036, -.068), (1.684, .066, .07, -.046), (1.735, .106, .112, -.01), (1.79, .121, .123, 0), (1.9, .114, .12, 0)], 12, 2.05), skin, bevel=.006, edge=.02, smooth=True)
    m.add(hull([V(p) for p in ((-.008, -.118, 1.82), (.008, -.118, 1.82), (-.016, -.116, 1.765), (.016, -.116, 1.765), (0, -.146, 1.77), (0, -.13, 1.8), (0, -.114, 1.758))]), skin*1.08, bevel=.004, edge=.03)
    lip = hexc('a85a4c')
    m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.036, -.102, 1.722), (.012, -.127, 1.733), (.014, -.127, 1.711), (.0, -.1, 1.722))]), lip, bevel=.003, edge=.05)
    for s in (-1, 1):
        m.add(ball(.029, .013, .019, 2), hexc('f4eee0'), bevel=0, xf=T(s*.052, -.108, 1.808)@R('Z', s*20), grad=(1, 1)); m.add(ball(.0145, .008, .0175, 2), hexc('2f5f86'), bevel=0, xf=T(s*.05, -.1185, 1.808), grad=(1, 1))
        m.add(tube([(s*.022, -.118, 1.818), (s*.05, -.122, 1.829), (s*.088, -.1, 1.82)], [.004, .007, .005], 4, 5), hair, bevel=0)
        m.add(tube([(s*.02, -.123, 1.848), (s*.058, -.12, 1.865), (s*.096, -.092, 1.852)], [.0055, .0065, .002], 4, 6), hair, bevel=0)
        m.add(hull([V((s*x, y, z)) for x, y, z in ((.1, .0, 1.83), (.128, .01, 1.84), (.1, .03, 1.82), (.105, .01, 1.76), (.125, .02, 1.8))]), skin*.95, bevel=.004)
    for a, b in (((.05, 1.79), (.074, 1.765)), ((.074, 1.765), (.062, 1.748)), ((.062, 1.748), (.082, 1.72))): m.add(tube([(a[0], -.119+(a[0]-.05)*.62, a[1]-.008), (b[0], -.119+(b[0]-.05)*.62, b[1]-.008)], [.005, .004], 4, 2), hexc('a8382c'), bevel=0)
    # hair and circlet
    m.add(ball(.137, .15, .135, 2), hair*1.25, bevel=0, xf=T(0, .022, 1.9), grad=(.8, 1.15))
    m.add(hull([V((s*x, y, z)) for s in (-1, 1) for x, y, z in ((.13, .03, 1.88), (.132, .09, 1.76), (.1, .14, 1.68), (.045, .17, 1.655), (.07, .165, 1.8), (.1, .02, 1.7), (.05, .15, 1.92))]), hair*1.2, bevel=.012, edge=.1)
    for s in (-1, 1):
        for k in range(4): m.add(tube([(s*(.012+.026*k), -.115+.012*k, 1.925-.004*k), (s*(.03+.032*k), -.05+.01*k, 1.99-.02*k), (s*(.03+.032*k), .08, 1.99-.03*k), (s*(.012+.02*k), .17, 1.86-.03*k), (s*.01, .185, 1.7)], [.018, .034, .036, .03, .012], 5, 10, .7), hair*(1.3+.14*(k % 2)), bevel=.004, edge=.1)
        m.add(tube([(s*.07, -.112, 1.915), (s*.119, -.075, 1.87), (s*.136, -.035, 1.78), (s*.128, .02, 1.7), (s*.07, .12, 1.65)], [.016, .03, .034, .034, .02], 5, 10), hair*1.45, bevel=.005, edge=.1)
    m.add(body([(1.885, .154, .188, .035), (1.915, .153, .187, .035)], 12, 2.1), COPPER, bevel=.006, edge=.5, **M)
    m.add(hull([V(p) for p in ((-.017, -.146, 1.87), (.017, -.146, 1.87), (0, -.17, 1.88), (-.017, -.142, 1.96), (.017, -.142, 1.96), (0, -.165, 1.96), (0, -.146, 2.03))]), COPPER*1.12, bevel=.004, **M)
    # split, scorched cape
    m.b = GCAPE; burn = hexc('2a1710')
    def cp(u, v):
        x = (u-.5)*2; w = lerp(.215, .44, v**.85); sl = .06*max(0, v-.5)*(1 if x > 0 else -1)*(1-abs(x))
        return V((x*w+sl, lerp(.185, .37, v)-.17*x*x*(1-.3*v)+.022*sin(u*25)*v, lerp(1.53, .4, v)))
    cloth = lambda f: mix(TEAL, burn, (.6-f.calc_center_median().z)/.24)
    for k, (a, b) in enumerate(((0, .499), (.501, 1))):
        f = lambda u, v, a=a, b=b: cp(lerp(a, b, u), v)
        g = lambda u, v: f(u, v)+V((0, 0, (.055 if round(u*10) % 2 else -.02)*max(0, (v-.9)/.1)))
        m.add(sheet(g, 10, 12, .024), cloth, bevel=0, grad=(.65, 1.12), grp='Cape', jit=.03)
        for e, lo in (((0, .1), 0 if k == 0 else .5), ((.9, 1), .5 if k == 0 else 0)): m.add(sheet(lambda u, v: f(lerp(*e, u), min(.985, lerp(lo, 1, v))), 1, 6 if lo else 12, .05), GOLD, bevel=0, grp='Cape', **M)
    # braid over the cape
    B = [V((0, .175, 1.7)), V((0, .235, 1.56)), V((0, .275, 1.4)), V((0, .31, 1.23)), V((0, .335, 1.06)), V((0, .35, .92))]
    for i, (p, q) in enumerate(zip(B, B[1:])):
        r = .074-.007*i; end = i == len(B)-2
        m.add(limb(p, q, [(0, r*.55, r*.5), (.4, r, r*.85), (1, r*(.12 if end else .55), r*(.12 if end else .5))], 6, 2), hair*1.35, bevel=.008, edge=.1, grp='Cape')
        if i: m.add(limb(p, q, [(-.09, r*.72, r*.68), (.09, r*.72, r*.68)], 8, 2), COPPER, bevel=.006, edge=.5, grp='Cape', **M)
    return m.finish()

def crys(m, p, d, r, h, a, b): m.add(crystal(r, h), glowc(a, b), 'Glow', bevel=.008, xf=T(*p)@frame((0, 0, 0), d), edge=0, grad=(.8, 1.1))
def golem(boss=False):
    """walking boulders; the boss is the same skeleton, bigger, with molten cracks and horns"""
    m = Model('SM_'+('Boss' if boss else 'Golem'), 4.3 if boss else 2.35); g = random.Random(8 if boss else 5); RK = hexc('4d4a4c') if boss else hexc('6d6a63'); ga, gb = ('c23a02', 'ffb030') if boss else ('1c8f6a', '8af0b8')
    m.j.update(pelvis=(0, 0, .95), spine_01=(0, 0, 1.08), spine_02=(0, 0, 1.3), head=(0, -.18, 1.78))
    def rk(p, s, n=20, c=1, rot=0, mossy_=True):
        m.add(rock(g, *s, n, .95), lambda f: (MOSS*.8 if mossy_ and not boss and f.normal.z > .62 and g.random() < .7 else RK*(c+.16*f.normal.z)), xf=T(*p)@R('Z', rot), bevel=.022, edge=.12, grad=(.7, 1.1))
    m.b = 'pelvis'; rk((0, .02, .98), (.36, .30, .26), c=.85); m.b = 'spine_01'; rk((0, 0, 1.2), (.40, .32, .24), c=.8, mossy_=False)
    m.b = 'spine_02'; rk((0, .04, 1.55), (.62, .46, .42), 28); rk((-.25, .2, 1.82), (.34, .30, .24), rot=40); rk((.28, .22, 1.80), (.32, .30, .25), rot=80); rk((0, -.3, 1.45), (.34, .18, .28), c=1.08, mossy_=False)
    for i in range(7 if boss else 5): a = pi*(.15+.7*i/(6 if boss else 4)); crys(m, (cos(a)*.34, .34, 1.62+.22*sin(a)), (cos(a)*.6, .55, .75+.3*sin(a)), .07 if not boss else .085, g.uniform(.34, .55)*(1.35 if boss else 1), ga, gb)
    crys(m, (0, -.44, 1.44), (0, -1, .15), .10, .10, ga, gb)
    if boss:
        for i in range(9): a = g.uniform(-1, 1); m.add(tube([(a*.5, -.36+abs(a)*.18, 1.2+g.uniform(0, .5)), (a*.5+g.uniform(-.1, .1), -.42+abs(a)*.2, 1.32+g.uniform(0, .4))], [.018, .012], 4, 2), hexc('ff7a18'), 'Glow', bevel=0)
    m.b = 'head'; rk((0, -.32, 1.86), (.21, .22, .19), 18, 1.1); rk((0, -.42, 1.72), (.17, .14, .09), 12, .9, mossy_=False)
    for s_ in (-1, 1):
        m.b = 'head'
        m.add(ball(.042, .03, .032, 2), hexc('ffb84a' if boss else '9dffce'), 'Glow', bevel=0, xf=T(s_*.085, -.515, 1.89), grad=(1, 1), jit=0); m.add(hull([V((s_*x, y, z)) for x, y, z in ((.02, -.54, 1.93), (.19, -.45, 1.97), (.18, -.40, 2.0), (.02, -.45, 1.99), (.03, -.55, 1.96), (.17, -.48, 1.93))]), RK*.8, bevel=.008)
        if boss: m.add(tube([(s_*.16, -.28, 1.98), (s_*.42, -.30, 2.12), (s_*.56, -.46, 2.34), (s_*.46, -.66, 2.46)], [.085, .075, .05, .006], 7, 10), hexc('2f2a29'), bevel=.008)
        q = LR(s_); sh, el, h = V((s_*.66, .02, 1.66)), V((s_*.88, .02, 1.18)), V((s_*.84, -.14, .74)); m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h})
        m.b = lambda co, q=q: {'spine_02': .35, 'upperarm_'+q: .65}; rk((s_*.72, .03, 1.72), (.30, .28, .26), 20, 1.05, s_*30)
        m.b = 'upperarm_'+q; rk((s_*.80, .02, 1.40), (.19, .19, .27), 16, .9, mossy_=False); m.b = 'lowerarm_'+q; rk((s_*.88, -.03, 1.0), (.27, .26, .30), 20, 1.02, s_*20); m.b = 'hand_'+q; rk((s_*.85, -.16, .68), (.25, .24, .20), 18, 1.1, mossy_=False)
        for i in range(3): rk((s_*(.72+i*.12), -.34, .60), (.075, .10, .085), 10, 1.05, mossy_=False)
        m.j.update({'thigh_'+q: (s_*.26, 0, .92), 'calf_'+q: (s_*.31, -.02, .52), 'foot_'+q: (s_*.32, .01, .2)}); m.b = 'thigh_'+q; rk((s_*.29, 0, .74), (.21, .22, .26), 16, .9, mossy_=False); m.b = 'calf_'+q; rk((s_*.32, 0, .40), (.23, .24, .24), 16, 1.0, mossy_=False); m.b = 'foot_'+q; rk((s_*.33, -.08, .1), (.25, .33, .15), 18, .95, mossy_=False)
    return m.finish()
def sprout():
    """small angry stump"""
    m = Model('SM_Sprout', 1.35); g = random.Random(2); B2 = hexc('5e4630')
    m.j.update(pelvis=(0, 0, .28), spine_01=(0, 0, .42), spine_02=(0, 0, .58), head=(0, 0, .78), hat=(0, .03, 1.02), foot_l=(.14, -.02, .1), foot_r=(-.14, -.02, .1)); trunk = knots([(.92, 'head'), (.66, 'spine_02'), (.46, 'spine_01'), (.32, 'pelvis')])
    m.b = trunk
    for i in range(9): a = 2*pi*i/9; w = pi/9*1.1; m.add(loft([[V((r*cos(a+q*w), r*sin(a+q*w)*.92, z)) for r, q in ((r0*.5, -1), (r0*.95, -.95), (r0*1.06, 0), (r0*.95, .95), (r0*.5, 1))] for z, r0 in ((.2, .27), (.45, .245), (.75, .27), (1.02+.05*sin(i*2.4), .24))]), B2*g.uniform(.85, 1.1), bevel=.012, grad=(.7, 1.1))
    m.b = 'head'
    for s_ in (-1, 1): m.add(ball(.055, .03, .045, 2), hexc('ffd24a'), 'Glow', bevel=0, xf=T(s_*.095, -.248, .84)@R('Y', s_*-18), grad=(1, 1), jit=0); m.add(hull([V((s_*x, y, z)) for x, y, z in ((.01, -.29, .88), (.19, -.24, .96), (.2, -.2, .93), (.01, -.24, .91), (.03, -.3, .86), (.18, -.25, .91))]), B2*.6, bevel=.006)
    m.add(plate([(-.13, .05), (-.08, -.01), (-.04, .03), (0, -.03), (.04, .03), (.08, -.01), (.13, .05), (.07, -.06), (0, -.085), (-.07, -.06)], .03), hexc('1a100a'), bevel=0, xf=T(0, -.245, .70))
    m.b = knots([(1.25, 'hat'), (1.0, 'head')])
    for i in range(22): a = i*2.4; r = .05+.19*(i/22)**.5; m.add(leaf(.36, .17, .02, .3), mix(hexc('5d7a26'), hexc('8a5a1c'), g.random()*.7), bevel=.004, xf=T(cos(a)*r, sin(a)*r, 1.06)@R('Z', math.degrees(a)+90)@R('X', -118+50*i/22), jit=.1)
    for s_ in (-1, 1):
        q = LR(s_); sh, el, h = V((s_*.24, 0, .62)), V((s_*.44, .02, .50)), V((s_*.50, -.2, .42)); m.j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: h}); m.b = 'upperarm_'+q; m.add(tube([tuple(sh-V((s_*.08, 0, -.02))), tuple(sh.lerp(el, .5)+V((0, 0, .02))), tuple(el)], [.075, .06, .055], 7, 6), B2, bevel=.006); m.b = 'lowerarm_'+q; m.add(tube([tuple(el), tuple(el.lerp(h, .5)), tuple(h)], [.058, .062, .07], 7, 6), B2*.95, bevel=.006); m.b = 'hand_'+q
        for i in range(4): m.add(tube([tuple(h), tuple(h+V((s_*(-.06+i*.045), -.10, .03-.02*i))), tuple(h+V((s_*(-.05+i*.055), -.21, -.03)))], [.04, .03, .004], 5, 5), B2*.8, bevel=0)
        m.b = 'foot_'+q; m.add(tube([(s_*.13, 0, .3), (s_*.15, -.01, .14), (s_*.16, -.03, .04)], [.10, .095, .11], 8, 5), B2*.85, bevel=.008)
        for i in range(4): a = -pi/2+(i-1.5)*.6; m.add(tube([(s_*.16, -.03, .07), (s_*.16+cos(a)*.12, -.03+sin(a)*.12, .05), (s_*.16+cos(a)*.24, -.03+sin(a)*.24, .005)], [.055, .045, .008], 5, 4), B2*.8, bevel=0)
    return m.finish()

KINDS = ('Sword', 'Mage', 'Shield', 'Archer', 'Banner')
if __name__ == '__main__':
    reset(); sheet_render([[creep(k) for k in KINDS]], ART+'/Source/_creeps.png', 1600)
    reset(); sheet_render([[captain()], [hunter()]], ART+'/Source/_heroes.png', 1600)
