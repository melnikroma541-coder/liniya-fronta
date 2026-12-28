"""Small things that lie on the ground: ward, trap, flower, owl, rune -> Art/FBX/SM_*.fbx with baked textures (bash run.sh things.py)"""
from heroes import *
from export import bake, fbx, REN
def ward():
    m = Model('SM_Ward'); m.seg = 2; m.add(tube([(0, 0, 0), (.02, 0, .4), (-.01, 0, .8), (.0, 0, 1.0)], [.05, .042, .04, .036], 7, 10), BARK*.8, bevel=0, kind='leather'); m.add(tube([(0, 0, .9), (.12, 0, .98), (.24, 0, .96)], [.034, .03, .024], 6, 6), BARK, bevel=0, kind='leather'); rope(m, [(cos(t)*.045, sin(t)*.045, .86+.006*t) for t in [k*.8 for k in range(20)]], .012, seg=50)
    L = T(.24, 0, .6); m.add(tube([(0, 0, .36), (0, 0, .3)], [.01, .01], 5, 1), IRON, bevel=0, xf=L, **MT); m.add(lathe([(.02, .31), (.05, .28), (.11, .22), (.1, .2)], 6), IRON, bevel=.006, xf=L, **MT); m.add(lathe([(.07, .02), (.085, .2)], 6), glowc('e07a0c', 'ffe08a'), 'Glow', bevel=0, xf=L, edge=0); m.add(lathe([(.06, -.03), (.1, 0), (.095, .03)], 6), IRON, bevel=.006, xf=L, **MT)
    for i in range(6): a = 2*pi*(i+.5)/6; m.add(limb((cos(a)*.078, sin(a)*.078, .02), (cos(a)*.092, sin(a)*.092, .21), [(0, .009, .009), (1, .009, .009)], 4), IRON*.9, bevel=0, xf=L, **MT)
    return m.finish()
def trap_():
    m = Model('SM_Trap'); m.seg = 2; trap(m, T(0, 0, .06)@R('X', -78), 3.2, c=IRON*1.3); m.add(lathe([(.14, .05), (.15, .07), (.12, .085)], 12), IRON*1.1, bevel=.005, **MT); m.add(box(.62, .07, .035), IRON*.9, bevel=.008, xf=T(0, 0, .03), **MT); return m.finish()
def flower_():
    m = Model('SM_Flower'); m.seg = 2; g = random.Random(3); m.add(tube([(0, 0, 0), (.03, 0, .15), (0, 0, .32)], [.03, .024, .02], 6, 6), hexc('4c7a22'), bevel=0)
    for i in range(7): m.add(leaf(.42, .2, .016, .25), hexc('4f8a24')*g.uniform(.8, 1.2), bevel=.004, xf=R('Z', 51*i)@T(0, -.03, .06)@R('X', -100), kind='plain')
    for r, n, L, t in ((0, 6, .36, 118), (30, 6, .28, 140)):
        for i in range(n): m.add(leaf(L, .17, .014, -.25), lambda f: mix(hexc('d0487c'), hexc('f3b0c6'), f.calc_center_median().xy.length*2.4), bevel=.004, xf=T(0, 0, .32)@R('Z', 60*i+r)@R('X', -t), kind='plain')
    m.add(ball(.05, sub=2), glowc('f0a020', 'ffe9a0'), 'Glow', bevel=0, xf=T(0, 0, .37)); return m.finish()
def owl():
    m = Model('SM_Owl'); m.seg = 2; g = random.Random(4); DK, CR = hexc('4a3426'), hexc('cdb58a'); m.add(ball(.2, .19, .26, 2), DK, bevel=0, xf=T(0, 0, .27), kind='cloth'); m.add(ball(.19, .17, .15, 2), DK*1.1, bevel=0, xf=T(0, -.02, .56), kind='cloth')
    rows(m, ((.24, .19, 7, 60, .16, .1, 8, 0), (.34, .18, 6, 55, .15, .1, 10, 0), (.43, .16, 5, 50, .13, .1, 12, 0)), lambda t, q: CR*lerp(.8, 1.1, q), g, None, .014, .05, 1, 1, 0, 'Body', kind='cloth')
    for s in (-1, 1):
        rows(m, ((.22, .2, 4, 30, .26, .11, 2, s*95), (.34, .2, 4, 30, .24, .12, 5, s*95), (.44, .17, 4, 34, .2, .12, 9, s*95)), lambda t, q: mix(DK, hexc('6b4c34'), q), g, None, .016, .05, 1, 1, 0, 'Body', kind='cloth'); m.add(ball(.075, .03, .075, 2), CR, bevel=0, xf=T(s*.075, -.17, .58), kind='plain'); m.add(ball(.045, .02, .045, 2), hexc('ffc02a'), 'Glow', bevel=0, xf=T(s*.075, -.2, .58)); m.add(ball(.02, .01, .022, 1), hexc('100c0a'), bevel=0, xf=T(s*.074, -.22, .58)); m.add(leaf(.16, .07, .016, -.2), DK*1.3, bevel=.003, xf=T(s*.1, -.05, .66)@R('Y', s*30)@R('X', 165), kind='cloth')
        for i in (-1, 0, 1): m.add(ball(.022, .045, .02, 1), hexc('8a6a3c'), bevel=0, xf=T(s*.08+i*.03, -.16, .02))
    m.add(tube([(0, -.19, .56), (0, -.24, .53), (0, -.235, .48)], [.022, .018, .002], 5, 4), hexc('2a211c'), bevel=0); return m.finish()
def rune():
    m = Model('SM_Rune'); m.seg = 2; g = random.Random(5); m.add(rock(g, .34, .34, .2, 20), hexc('5d5a55'), bevel=.02, xf=T(0, 0, .02), kind='stone'); m.add(rock(g, .24, .16, .62, 26, .6), hexc('77736a'), bevel=.02, xf=T(0, 0, .42), kind='stone')
    for s in (-1, 1): m.add(plate(mirror([(0, -.24), (.1, -.05), (.05, .02), (.12, .2), (0, .12)]), .03), hexc('dfe6ea'), 'Glow', bevel=.004, xf=T(0, 0, .52)@R('Z', 90-90*s)@T(0, -.13, 0), edge=0)
    return m.finish()
if __name__ == '__main__':
    done = []
    for f in (ward, trap_, flower_, owl, rune):
        reset(); scene_setup(64, 64); random.seed(7); o = f(); bake(o, 1024); [o.data.color_attributes.remove(o.data.color_attributes[c]) for c in ('Col', 'Mask')]; fbx(o); o.hide_render = False; sheet_render([[o]], f'{ART}/Source/_prev/{o.name}.png', 700, ((0, 0), (-30, 40)))
