from lib import *

def crystal(r, h, n=6): return lathe([(r*.45, 0), (r, h*.28), (r*.92, h*.6), (.01, h)], n)
def glowc(a='0586b4', b='38dcf0'):
    a, b = hexc(a), hexc(b); return lambda f: mix(a, b, .5+.5*f.normal.dot(V((-.4, -.5, .75))))
def rivet(m, xf, r=.035): m.add(lathe([(r, 0), (r*.8, r*.6), (r*.2, r*.8)], 8), STEEL*1.3, 'Metal', bevel=0, xf=xf)

def tower():
    m = Model('SM_Tower', 6.0); g = random.Random(2)
    def Rz(z): return lerp(1.52, 1.12, (z-.75)/2.75)
    m.add(lathe([(1.35, 0), (1.3, .75), (.98, 3.6), (1.3, 4.5)], 16), STONE*.45, bevel=0)
    # foundation, two courses
    for z0, z1, r, n in ((0, .42, 1.88, 12), (.42, .75, 1.68, 12)):
        for i in range(n): m.add(block(1.1, r, z0, z1, 360*i/n+15*(z0 > 0), 360/n-.8, 0, -.05), STONE, bevel=.03, jit=.08)
    rows = 7
    for k in range(rows):
        z0, z1 = .75+2.75*k/rows, .75+2.75*(k+1)/rows-.014
        for i in range(14):
            a = 360*(i+(k % 2)/2)/14; j = g.uniform(-.015, .02)
            m.add(block(.8, Rz(z0)+j, z0, z1, a, 360/14-.7, 0, Rz(z1)-Rz(z0)), STONE, bevel=.024, jit=.09, grad=(.86, 1.05), edge=.25)
    # flared crown
    for i in range(16):
        m.add(block(.8, 1.18, 3.5, 3.85, 22.5*i, 22, 0, .3), STONE*.9, bevel=.022, jit=.07)
        m.add(block(.95, 1.55, 3.86, 4.36, 22.5*i+11.25, 22, 0, .03), STONE, bevel=.028, jit=.07)
    m.add(hoop([(1.12, 3.4), (1.24, 3.4), (1.26, 3.5), (1.12, 3.5)], 24), GOLD, 'Metal', bevel=.01)
    m.add(lathe([(1.3, 4.2), (1.3, 4.3)], 16), hexc('4d6470'), bevel=0)
    m.add(hoop([(.72, 4.28), (.84, 4.28), (.84, 4.35), (.72, 4.35)], 20), GOLD*.8, 'Metal', bevel=.01)
    for i in range(8):
        a = 45*i
        m.add(block(1.2, 1.62, 4.36, 4.72, a, 25, .02, .02), STONE, bevel=.03)
        m.add(block(1.14, 1.68, 4.72, 4.92, a, 28, .05, -.05), GOLD, 'Metal', bevel=.03, edge=.5)
    # leaning buttresses
    for a in (45, 135, 225, 315):
        X = R('Z', a+90)
        st = [(.0, .34, .4, -1.78), (.75, .3, .34, -1.68), (.85, .2, .2, -1.6), (3.1, .17, .16, -1.2), (3.45, .2, .2, -1.24)]
        m.add(body([(z, w, d, y) for z, w, d, y in st], 4, 9, pi/4), DARK, bevel=.03, xf=X, edge=.25, grad=(.75, 1.15))
        for z, y, w in ((1.0, -1.6, .25), (3.18, -1.22, .25)):
            m.add(box(w*1.9, .46, .36, .94), DARK*1.25, bevel=.035, xf=X@T(0, y, z), edge=.35)
            m.add(box(.13, .05, .13), STEEL*1.4, 'Metal', bevel=.018, xf=X@T(0, y-.24, z)@R('Y', 45))
        m.add(box(1.0, .85, .46, .86), STONE*1.05, bevel=.045, xf=X@T(0, -1.84, .23))
    # banners
    for a in (0, 90, 180, 270):
        X = R('Z', a)@T(0, -1.2, 3.42)@R('X', -8.5)
        out = [(-.46, 0), (.46, 0), (.44, -1.35), (0, -1.85), (-.44, -1.35)]
        m.add(plate([(x*1.12, z*1.045+.0) for x, z in out], .1, .12), GOLD, 'Metal', bevel=.015, xf=X)
        m.add(plate([(x*.93, z*.96-.03) for x, z in out], .135, .12), TEAL, bevel=.012, xf=X, edge=.1, grad=(.7, 1.15))
        m.add(plate([(x*.3, z*.33) for x, z in EMBLEM], .035, .12), IVORY, bevel=.006, xf=X@T(0, -.13, -.85), edge=.1)
        m.add(box(1.12, .2, .13), GOLD, 'Metal', bevel=.025, xf=X@T(0, -.07, .02))
        m.add(box(.95, .32, .2, .92), GOLD, 'Metal', bevel=.03, xf=R('Z', a)@T(0, -1.86, .2))
    # crystal and its holder
    m.add(lathe([(.52, 4.28), (.5, 4.62), (.4, 4.66)], 12), DARK, bevel=.02)
    for i in range(8): m.add(block(.36, .6, 4.3, 4.8, 45*i+22, 30, .02, -.06), GOLD if i % 2 else DARK*1.2, 'Metal', bevel=.022)
    m.add(crystal(.44, 1.9), glowc(), 'Glow', bevel=.02, xf=T(0, 0, 4.6), edge=.0, jit=.12, grad=(.75, 1.15))
    for a in range(0, 360, 90): m.add(crystal(.13, .55), glowc(), 'Glow', bevel=.008, xf=R('Z', a+20)@T(.3, 0, 4.62)@R('Y', 18), edge=0)
    return m.finish()

def throne():
    m = Model('SM_Throne', 4.5); O = 22.5
    m.add(lathe([(2.6, 0), (2.5, .5), (1.2, .7), (1.2, 1.5)], 24), STONE*.5, bevel=0)
    for i in range(24):
        if i % 3 == 1: continue
        a = 15*i; m.add(block(1.9, 2.78, .0, .55, a, 14.6, 0, -.06), STONE, bevel=.03, jit=.07)
    for i in range(8):
        a = 45*i+15; m.add(block(1.9, 2.92, 0, .62, a, 14.8, 0, -.08), GOLD if i % 2 else GOLD*.92, 'Metal', bevel=.045, edge=.5)
    for z0, z1, r, n in ((.55, .8, 2.42, 20), (.8, 1.05, 2.05, 18), (1.05, 1.3, 1.7, 16), (1.3, 1.52, 1.38, 14)):
        for i in range(n): m.add(block(.8, r, z0, z1, 360*(i+.5)/n, 360/n-.7, 0, -.02), STONE*1.05, bevel=.024, jit=.08, edge=.3)
    # pool
    m.add(hoop([(.92, 1.5), (1.2, 1.5), (1.17, 1.66), (.95, 1.66)], 24), DARK, 'Metal', bevel=.02)
    m.add(hoop([(.86, 1.5), (.95, 1.5), (.95, 1.69), (.86, 1.69)], 24), GOLD, 'Metal', bevel=.012)
    m.add(lathe([(.88, 1.5), (.88, 1.58)], 24), hexc('0b7f9e'), 'Glow', bevel=0)
    for r in (.7, .42): m.add(hoop([(r-.05, 1.58), (r, 1.58), (r, 1.61), (r-.05, 1.61)], 24), CYAN, 'Glow', bevel=0)
    m.add(lathe([(.34, 1.58), (.16, 1.85), (.16, 2.3), (.3, 2.6)], 10), hexc('8df8ff'), 'Glow', bevel=0)
    # energy channels down the steps
    for a in (0, 90, 180, 270):
        X = R('Z', a)
        for r0, r1, z in ((1.2, 1.39, 1.525), (1.38, 1.71, 1.305), (1.7, 2.06, 1.055), (2.05, 2.44, .805)):
            m.add(box(.13, r1-r0+.05, .07), CYAN, 'Glow', bevel=0, xf=X@T(0, -(r0+r1)/2-.02, z))
            m.add(box(.13, .09, .27), CYAN, 'Glow', bevel=0, xf=X@T(0, -r1, z-.115))
        # front plaque
        out = [(-.5, 0), (.5, 0), (.44, .84), (-.44, .84)]
        m.add(plate([(x*1.18, z*1.08) for x, z in out], .5), GOLD, 'Metal', bevel=.03, xf=X@T(0, -2.5, 0), edge=.5)
        m.add(plate([(x*.92, z*.92+.07) for x, z in out], .55), TEAL, bevel=.02, xf=X@T(0, -2.5, 0), edge=.1)
        m.add(plate([(x*.24, z*.27) for x, z in EMBLEM], .04), IVORY, bevel=.005, xf=X@T(0, -3.04, .47), edge=.1)
    # leaning pylons
    for a in (45, 135, 225, 315):
        X = R('Z', a)
        st = [(.5, .5, .5, -2.3), (.95, .46, .45, -2.12), (2.15, .3, .27, -1.62)]
        m.add(body(st, 4, 9, pi/4), DARK, bevel=.035, xf=X, edge=.25)
        L = X@T(0, -2.2, 1.55)@R('X', -22.6)
        for s in (-1, 1):
            m.add(box(.07, .1, 1.5), GOLD, 'Metal', bevel=.012, xf=X@T(s*.25, -2.29, 1.5)@R('X', -23.5)@R('Y', -s*7))
            m.add(plate([(-.2, -.55), (.2, -.55), (.12, .5), (-.12, .5)], .05), TEAL, bevel=.012, xf=X@T(s*.37, -1.9, 1.45)@R('Y', -s*7.5)@R('Z', s*90)@T(0, 0, 0), edge=.1)
        m.add(plate([(-.2, -.6), (.2, -.6), (.13, .55), (-.13, .55)], .07), TEAL, bevel=.012, xf=X@T(0, -2.265, 1.5)@R('X', -23.5), edge=.1)
        m.add(box(.82, .8, .3, .8), GOLD, 'Metal', bevel=.05, xf=X@T(0, -1.62, 2.24)@R('X', -12), edge=.5)
        m.add(box(1.15, .95, .34, .9), GOLD, 'Metal', bevel=.05, xf=X@T(0, -2.32, .74), edge=.5)
    # orb: veins from cell noise
    c = V((0, 0, 3.15)); b = ball(.8, sub=4)
    deep, lite = hexc('08a3cf'), hexc('b5fbff')
    def veins(f):
        d = noise.voronoi(f.calc_center_median()*2.6)[0]; return mix(lite, deep, (d[1]-d[0])*3.2)
    m.add(b, veins, 'Glow', bevel=0, xf=T(*c), smooth=True, grad=(.9, 1.05), jit=.02)
    def band(r, w, t, rot, col, piv):
        X = T(*c)@rot
        m.add(hoop([(r, -w), (r+t, -w), (r+t, w), (r, w)], 40), col, 'Metal', bevel=.018, xf=X, edge=.45)
        m.add(hoop([(r+t-.01, -w*.45), (r+t+.022, -w*.45), (r+t+.022, w*.45), (r+t-.01, w*.45)], 40), DARK if col == GOLD else GOLD, 'Metal', bevel=0, xf=X)
        for k in range(12):
            for s in (-1, 1): rivet(m, X@R('Z', 30*k+15)@T(r+t, 0, s*w*.72)@R('Y', 90), .024)
        for p in piv:
            m.add(lathe([(.17, 0), (.17, .1), (.12, .15), (.05, .16)], 12), GOLD, 'Metal', bevel=.015, xf=X@R('Z', p)@T(r+t-.02, 0, 0)@R('Y', 90), edge=.5)
    band(1.0, .11, .1, R('Y', 14)@R('X', 12), DARK*1.3, (-100, 80))
    band(1.12, .11, .1, R('Y', -58)@R('X', 20), GOLD, (-100, 80))
    band(1.24, .11, .1, R('Z', 25)@R('X', 78), GOLD, (180, 0))
    return m.finish()

WOOD, ROPE = hexc('6a4a30'), hexc('9c8358')
def log(m, p0, p1, r, tip=0, c=WOOD, n=9):
    """a trunk with a cut end; tip>0 sharpens the far end"""
    st = [(0, r, r), (.5, r*.97, r*.97)]+([(1-tip, r*.93, r*.93), (1, .012, .012)] if tip else [(1, r*.92, r*.92)])
    m.add(limb(p0, p1, st, n, 2), c, bevel=.012, jit=.08, edge=.2)
    if not tip: d = (V(p1)-V(p0)).normalized(); m.add(limb(V(p1), V(p1)+d*.012, [(0, r*.8, r*.8), (1, r*.78, r*.78)], n, 2), hexc('b58a54'), bevel=0)
def rope(m, p, axis, r, w=.09):
    for k in range(3): m.add(hoop([(r, -w/6), (r+.03, -w/6), (r+.03, w/6), (r, w/6)], 12), ROPE*random.uniform(.85, 1.1), bevel=.008, xf=T(*p)@frame((0, 0, 0), axis)@T(0, 0, (k-1)*w/2.6))

def barricade():
    m = Model('SM_Barricade', 1.9); g = random.Random(4)
    for i in range(9):
        x = -1.45+i*.36; h = g.uniform(1.5, 1.95); log(m, (x, .1+g.uniform(-.04, .04), -.1), (x+g.uniform(-.06, .06), -.05, h), g.uniform(.13, .17), .2)
    for z in (.55, 1.15): log(m, (-1.7, .22, z), (1.7, .22, z+g.uniform(-.06, .06)), .09); [rope(m, (-1.45+i*.36, .13, z), (1, .2, 0), .14) for i in range(0, 9, 2)]
    for i in range(6):   # stakes pointing at the attacker
        x = -1.3+i*.52; log(m, (x, .35, .05), (x+g.uniform(-.1, .1), -1.05, g.uniform(.85, 1.1)), .075, .3)
    log(m, (-1.55, -.35, .42), (1.55, -.35, .42), .07)
    for i in range(11): x = -1.5+i*.3; m.add(ball(.24, .19, .13, 2), hexc('8a7a5c'), xf=T(x, -.12+g.uniform(-.06, .06), .11)@R('Z', g.uniform(-14, 14)), bevel=0)
    for i in range(6): x = -1.1+i*.44; m.add(ball(.23, .18, .12, 2), hexc('94835f'), xf=T(x, -.1, .31)@R('Z', g.uniform(-14, 14)), bevel=0)
    for s in (-1, 1):
        log(m, (s*1.72, .15, -.1), (s*1.72, .15, 1.75), .12); m.add(plate([(-.24, 0), (.24, 0), (.24, -.62), (0, -.82), (-.24, -.62)], .03, .1), TEAL, bevel=.006, xf=T(s*1.72, -.0, 1.62), edge=.05); m.add(plate([(x*.15, z*.17) for x, z in EMBLEM], .02), IVORY, bevel=.004, xf=T(s*1.72, -.035, 1.25)); m.add(lathe([(.15, 0), (.17, .06), (.05, .2)], 8), GOLD, 'Metal', bevel=.012, xf=T(s*1.72, .15, 1.72))
    return m.finish()
def logs():
    m = Model('SM_Logs'); g = random.Random(9)
    for i in range(13):
        a = g.uniform(0, 6.28); r = g.uniform(.2, 2.1); L = g.uniform(1.3, 2.5); t = g.uniform(0, 3.14); c = V((cos(a)*r, sin(a)*r*.9, 0)); d = V((cos(t), sin(t), g.uniform(-.08, .16)))*L/2; R_ = g.uniform(.12, .22); z = R_*.8+(i % 3)*.12; log(m, c-d+V((0, 0, z)), c+d+V((0, 0, z)), R_, c=BARK*g.uniform(.7, 1.1))
        if i % 2: e = c+d*g.uniform(-.3, .5)+V((0, 0, z)); log(m, e, e+V((g.uniform(-.3, .3), g.uniform(-.3, .3), g.uniform(.35, .65))), .05, .5, BARK)
    for i in range(14):   # sharpened stakes between the trunks
        a = 2*pi*i/14+g.uniform(-.15, .15); r = g.uniform(1.3, 2.3); p = V((cos(a)*r, sin(a)*r*.9, -.05)); log(m, p, p+V((cos(a)*.42, sin(a)*.42, .75)), .055, .35)
    for i in range(3): a = i*2.1+.4; m.add(lathe([(.24, 0), (.21, .2), (.2, .3)], 10), BARK, bevel=.02, xf=T(cos(a)*1.5, sin(a)*1.3, 0)); m.add(lathe([(.17, .3), (.17, .312)], 10), hexc('b58a54'), bevel=0, xf=T(cos(a)*1.5, sin(a)*1.3, 0))
    return m.finish()
def trail():
    m = Model('SM_Trail', 3.0); g = random.Random(3)
    for s in (-1, 1):
        m.add(tube([(s*1.15, .1, -.1), (s*1.2, .05, 1.0), (s*1.02, 0, 2.0), (s*.45, 0, 2.62), (-s*.25, .02, 2.78)], [.21, .17, .14, .11, .05], 8, 12), BARK, bevel=.012); m.add(tube([(s*1.35, -.1, -.1), (s*1.0, -.12, 1.1), (s*1.12, -.05, 2.1), (s*.6, .1, 2.5)], [.12, .1, .08, .03], 7, 9), BARK*.8, bevel=.01)
        for i in range(4): a = i*1.5+s; m.add(tube([(s*1.18, 0, .25), (s*1.18+cos(a)*.35, sin(a)*.35, .08), (s*1.18+cos(a)*.7, sin(a)*.65, -.06)], [.1, .08, .02], 6, 5), BARK, bevel=.01)
        m.add(tube([(s*.72, -.06, 2.42), (s*.72, -.06, 2.02)], [.012, .012], 4), ROPE, bevel=0); X = T(s*.72, -.06, 1.72); m.add(lathe([(.13, 0), (.15, .04), (.15, .07)], 6), GOLD, 'Metal', bevel=.01, xf=X); m.add(lathe([(.10, .06), (.12, .16), (.09, .28)], 6), CYAN, 'Glow', bevel=0, xf=X); m.add(lathe([(.15, .27), (.05, .38), (.02, .42)], 6), GOLD, 'Metal', bevel=.01, xf=X)
    for i in range(26): t = i/25; a = pi*t; x, z = -1.12*cos(a), 1.75+1.0*sin(a); m.add(leaf(.42, .24, .03, .25), mix(hexc('4c6b26'), hexc('26421c'), g.random()), bevel=.006, xf=T(x, g.uniform(-.22, .16), z+.08)@R('Y', g.uniform(-70, 70))@R('Z', g.uniform(-60, 60)), jit=.1)
    for i in range(9): m.add(rock(g, .26, .2, .09, 12), ROCK*.95, xf=T(g.uniform(-.75, .75), -.9+i*.24, .0)@R('Z', g.uniform(0, 360)), bevel=.012)
    m.add(plate([(-.3, -.32), (.3, -.32), (.36, .3), (0, .42), (-.36, .3)], .06), hexc('5b3f28'), bevel=.012, xf=T(0, -.08, 2.68)); m.add(plate([(x*.2, z*.22) for x, z in EMBLEM], .03), CYAN, 'Glow', bevel=0, xf=T(0, -.15, 2.7))
    return m.finish()
def spot():
    m = Model('SM_Spot', 1.7); log(m, (0, 0, -.1), (0, 0, 1.6), .06); log(m, (-.02, 0, 1.45), (.72, 0, 1.45), .035)
    m.add(sheet(lambda u, v: V((.08+u*.56, -.05*sin(u*6+v), 1.42-.62*v*(1-.22*(1-abs(2*u-1))*-1)))-V((0, .02, 0)), 8, 5, .015), TEAL, bevel=0); m.add(lathe([(.09, 0), (.1, .05), (.02, .17)], 8), GOLD, 'Metal', bevel=.008, xf=T(0, 0, 1.58))
    for i in range(10): a = 2*pi*i/10; m.add(rock(random.Random(i), .15, .12, .1, 12), ROCK, xf=T(cos(a)*.75, sin(a)*.75, .0)@R('Z', i*50), bevel=.01)
    for i in range(3): log(m, (-.42, -.25+i*.17, .09), (.42, -.2+i*.17, .09), .07)
    return m.finish()
def trophy():
    m = Model('SM_Trophy', .95)
    m.add(lathe([(.02, .1), (.20, .30), (.26, .62), (.23, .8), (.02, 1.02)], 8), glowc('c25a05', 'ffc545'), 'Glow', bevel=.02, edge=0)
    for i in range(4): m.add(tube([(.05, 0, .0), (.32, 0, .22), (.38, 0, .6), (.22, 0, .95), (.05, 0, 1.12)], [.045, .06, .055, .045, .02], 6, 12), GOLD, 'Metal', bevel=.01, xf=R('Z', 90*i), edge=.5)
    for z, r in ((.18, .29), (.62, .395)): m.add(hoop([(r, -.035), (r+.05, -.035), (r+.05, .035), (r, .035)], 24), GOLD, 'Metal', bevel=.01, xf=T(0, 0, z), edge=.5)
    m.add(lathe([(.16, -.1), (.2, 0), (.1, .06)], 8), STEEL, 'Metal', bevel=.012); return m.finish()

if __name__ == '__main__':
    reset(); sheet_render([[f()] for f in (tower, throne)], ART+'/Source/_build.png', 1500)
