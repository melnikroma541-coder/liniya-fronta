from lib import *

def mossy(base, lim=.55, zmax=99, amt=1):
    return lambda f: MOSS if f.normal.z > lim and f.calc_center_median().z < zmax and noise.noise(f.calc_center_median()*4) > .0-amt*.1 else base

def tree():
    m = Model('SM_Tree', 4.0); g = random.Random(3)
    clumps = [(0, -.1, 3.5, .98), (.05, .7, 3.2, .8)]
    clumps += [(1.35*cos(a)*1.12, 1.25*sin(a), 2.45+.2*sin(i*2.3), .86+.08*cos(i*1.7)) for i, a in enumerate([2*pi*k/7+.2 for k in range(7)])]
    clumps += [(.85*cos(a), .75*sin(a), 3.05, .82) for a in (.5, 2.6, 4.6)]
    tips = clumps[2:9]
    for i in range(7):
        a = 2*pi*i/7+.1; tw = 1.0; P = []
        for r, z, da in ((1.3, .03, -.12), (.86, .17, -.05), (.5, .5, 0), (.31, .95, .25*tw), (.27, 1.3, .6*tw), (.45, 1.65, .85*tw)):
            P.append((r*cos(a+da)*g.uniform(.93, 1.07), r*sin(a+da), z))
        j = min(range(7), key=lambda k: (V(tips[k][:2])-V((cos(a+.9), sin(a+.9)))*1.3).length); t = tips[j]
        P.append((t[0]*.85, t[1]*.85, t[2]-.05))
        m.add(tube(P, [.05, .16, .25, .27, .24, .18, .1], 6, 14, ph=g.random()), mossy(BARK, .5, .5), bevel=.02, grad=(.8, 1.05), edge=.2, ang=30)
    m.add(tube([(0, 0, .1), (0, 0, 1.2), (.05, 0, 2.1), (0, -.05, 3.1)], [.4, .28, .2, .1], 8), BARK*.8, bevel=0)
    lo, mid, hi = hexc('1f5a24'), hexc('4d8f22'), hexc('a3cc33')
    for cx, cy, cz, r in clumps:
        m.add(ball(r*.82, r*.82, r*.62, 1), hexc('1b4a20'), xf=T(cx, cy, cz), bevel=0)
        shade = (cz-2.4)/1.1
        for th0, th1, n, w in ((1.4, 2.15, 8, .56), (.85, 1.68, 8, .56), (.3, 1.15, 6, .6), (0, .62, 4, .6)):
            off = g.random()*6
            for i in range(n):
                a = off+2*pi*i/n+g.uniform(-.1, .1)
                def P(th, da, k): return V((cx+r*k*sin(th)*cos(a+da), cy+r*k*sin(th)*sin(a+da), cz+r*.8*k*cos(th)))
                tm = lerp(th0, th1, .52); da = w*pi/n*1.7; tm2 = lerp(th0, th1, .85); k = g.uniform(.97, 1.05)
                pts = [P(max(th0, .02), 0, .95*k), P(tm, -da, .95*k), P(tm, da, .95*k), P(tm2, -da*.62, 1.0*k), P(tm2, da*.62, 1.0*k), P(th1, 0, 1.1*k), P(tm, 0, 1.08*k), P(tm, 0, .82*k)]
                t = 1-th1/2.05; c = mix(mix(lo, mid, t*2.2+shade*.25), hi, (t-.25)*1.35+shade*.12)
                m.add(hull(pts), c, bevel=0, grad=(.72, 1.25), jit=.1)
    return m.finish()

def stump():
    m = Model('SM_Stump', .6); g = random.Random(5); n = 9
    for i in range(n):
        a = 2*pi*i/n; w = pi/n*1.05; h = .53+.035*sin(a*2+1)+g.uniform(-.015, .015)
        rs = []
        for z, r0, r1 in ((0, .2, .47), (.12, .2, .41), (.3, .2, .345), (h, .24, .315)):
            rs.append([V((r*cos(a+q*w), r*sin(a+q*w), z)) for r, q in ((r0, -1), (r1*.95, -.96), (r1*1.05, 0), (r1*.95, .96), (r0, 1))])
        m.add(loft(rs), BARK, bevel=.012, grad=(.7, 1.12), edge=.3)
    for i in range(8):
        a = 2*pi*i/8+.25; L = g.uniform(.72, .86)
        P = [(.3*cos(a), .3*sin(a), .34), (.44*cos(a), .44*sin(a), .17), (.6*cos(a+.06), .6*sin(a+.06), .07), (L*cos(a+.1), L*sin(a+.1), .02)]
        m.add(tube(P, [.09, .125, .1, .035], 6, 6, ph=.5), mossy(BARK, .45, .16), bevel=.013, edge=.3, ang=30)
    for i, r in enumerate((.255, .205, .15, .095, .04)):
        m.add(lathe([(r, .3), (r, .515+.004*i)], 18), hexc('e3b464') if i % 2 == 0 else hexc('bb7f3a'), bevel=.004, grad=(1, 1), jit=.02)
    for a in (.7, 2.3, 4.4):
        m.add(box(.17, .008, .012), hexc('7d4b22'), xf=R('Z', math.degrees(a))@T(.15, 0, .532), bevel=0)
    return m.finish()

def boulder():
    m = Model('SM_Rock', .9); g = random.Random(11)
    A = [(-.68, -.38, 0), (-.72, .25, 0), (-.3, -.58, 0), (.45, -.5, 0), (.68, -.1, 0), (.55, .45, 0), (-.2, .55, 0), (-.62, -.3, .34), (-.6, .2, .4), (-.25, -.42, .6), (.2, -.34, .86), (.4, -.12, .86), (.36, .24, .82), (-.05, .28, .8), (-.1, -.2, .8), (.62, -.05, .42), (.5, .36, .42), (.36, -.44, .5)]
    B = [(.0, -.72, 0), (.6, -.66, 0), (.8, -.2, 0), (.76, .1, 0), (0, -.3, 0), (.08, -.66, .2), (.5, -.6, .27), (.74, -.2, .3), (.3, -.35, .32), (.6, .1, .3)]
    C = [(-.8, -.3, 0), (-.5, -.62, 0), (-.76, .1, 0), (-.3, -.4, 0), (-.72, -.26, .22), (-.5, -.52, .24), (-.55, 0, .3)]
    vs, fs = [], []
    for P in (A, B, C):
        b = hull([V(p) for p in P]); k = len(vs); b.verts.index_update(); vs += [v.co.copy() for v in b.verts]; fs += [[k+v.index for v in f.verts] for f in b.faces]
        m.add(b, lambda f: ROCK*(1+.22*f.normal.z-.12*f.normal.x), bevel=.009, grad=(.72, 1.1), edge=.35)
    bvh = BVHTree.FromPolygons(vs, fs)
    for c, d, r in (((.2, .0, 2), (0, 0, -1), .44), ((-1.6, -1.4, .5), (.75, .7, -.12), .24), ((1.8, -.6, .9), (-.9, .3, -.3), .2), ((.3, 2, 1.2), (0, -.9, -.4), .24)):
        m.add(drape(bvh, c, d, r, g, .03), MOSS, bevel=0, grad=(.72, 1.15), jit=.08)
    return m.finish()

def cliff():
    m = Model('SM_Cliff', 4.5); g = random.Random(4)
    def cap(x, y, z, rx, ry):
        n = 18; ph = g.random()
        def rg(k, zf): return [V((x+rx*k*w[i]*cos(ph+2*pi*i/n), y+ry*k*w[i]*sin(ph+2*pi*i/n), z+zf(i))) for i in range(n)]
        dr = [(-.13 if i % 2 else -g.uniform(.22, .7)) for i in range(n)]; w = [g.uniform(.9, 1.12) for _ in range(n)]
        m.add(loft([rg(1.0, lambda i: dr[i]), rg(1.08, lambda i: dr[i]*.5), rg(1.07, lambda i: .0), rg(.9, lambda i: .12), rg(.45, lambda i: .13+.05*(i%3))]), MOSS, bevel=.02, grad=(.6, 1.18), edge=.12, jit=.08, ang=35)
    def tuft(x, y, z, s=1):
        for i in range(8):
            a = 2*pi*i/8+g.random(); L = g.uniform(.2, .34)*s
            m.add(tube([(x, y, z-.03), (x+cos(a)*L*.4, y+sin(a)*L*.4, z+L*.6), (x+cos(a)*L*.95, y+sin(a)*L*.95, z+L*.75)], [.035*s, .04*s, .003], 3, 3), hexc('86a81f'), bevel=0, grad=(.7, 1.3))
    def col(x, y, h, r, capd=False, ry=None):
        n = g.choice((5, 6, 6, 7)); ph = g.random()*6; ry = ry or r; lx, ly = g.uniform(-.07, .07), g.uniform(-.05, .05)
        j = [g.uniform(.88, 1.12) for _ in range(n)]; tilt = [g.uniform(-.07, .07)*h**.5 for _ in range(n)]
        def rg(z, k, t=0): return [V((x+lx*z/2+r*k*j[i]*cos(ph+2*pi*i/n), y+ly*z/2+ry*k*j[i]*sin(ph+2*pi*i/n), z+tilt[i]*t)) for i in range(n)]
        m.add(loft([rg(0, 1.12), rg(h*.3, 1.13, .3), rg(h*.36, .99, .5), rg(h*.72, 1.03, .6), rg(h-.12, .95, 1), rg(h, .78, 1)]), lambda f: ROCK*(1+.18*f.normal.z-.12*f.normal.x), bevel=.017, grad=(.6, 1.12), edge=.2)
        if capd: cap(x+lx*h/2, y+ly*h/2, h, r*1.0, ry*1.0)
    top = [(-2.15, 0, 3.75, .55), (-1.35, -.12, 3.95, .55), (-.55, .05, 3.7, .5), (.25, -.1, 3.85, .6), (1.15, .08, 4.15, .56), (1.95, 0, 4.0, .5), (-1.75, .5, 3.7, .5), (-.9, .55, 3.85, .52), (0, .55, 3.75, .55), (.8, .6, 4.0, .5), (1.6, .55, 4.05, .5)]
    for x, y, h, r in top: col(x, y, h, r, True)
    for x, y in ((-1.6, .2), (.4, .3), (1.5, .3), (-.5, .3)): tuft(x, y, 4.05 if x < 1 else 4.25)
    for s, base in ((-1, -.65), (1, 1.05)):
        for x, h, r in ((-2.4, 2.1, .34), (-1.75, 3.1, .34), (-1.0, 2.2, .36), (-.4, 3.0, .32), (.35, 3.3, .42), (1.1, 1.7, .36), (1.65, 3.0, .34), (2.3, 2.3, .34)):
            col(x*s+g.uniform(-.1, .1), base+g.uniform(-.08, .08)*1, h, r)
    for x in (-2.65, 2.55): col(x, .25, 2.4, .36); col(x*1.07, -.1, 1.3, .3); col(x*1.07, .65, 1.4, .3)
    for i in range(30):
        a = 2*pi*i/30+g.uniform(-.06, .06); k = g.uniform(.94, 1.04); q = g.choice((.16, .22, .3, .4))
        x, y = 2.85*k*cos(a), .2+1.3*k*sin(a)
        b = rock(g, q*1.05, q*.95, q*1.15); m.add(b, lambda f: ROCK*(1+.25*f.normal.z), xf=T(x, y, .08)@R('Z', g.uniform(0, 360)), bevel=.018, grad=(.7, 1.15))
        if q > .28: m.add(ball(q*.72, q*.68, q*.2, 1), MOSS, xf=T(x, y+(.1 if y < 0 else -.1), q*1.05), bevel=0)
    m.add(loft([[V((3.0*k*(1+.06*sin(i*2.7))*cos(2*pi*i/36), .2+1.6*k*(1+.06*cos(i*3.1))*sin(2*pi*i/36), z)) for i in range(36)] for z, k in ((0, 1), (.06, .98), (.1, .9))]), MOSS*.85, bevel=0, jit=.1)
    for i in range(9): a = 2*pi*i/9+.3; tuft(2.85*cos(a), .2+1.45*sin(a), .08, .7)
    return m.finish()

if __name__ == '__main__':
    reset(); sheet_render([[f()] for f in (tree, stump, boulder, cliff)], ART+'/Source/_env.png', 1500)
