"""Models used by the abilities -> Art/FBX/Fx/SM_<Name>.fbx: small hand-made parts here, sculpted ones from D:/AI/work (props). Front of a model looks along +X in the game.
bash run.sh fxparts.py ; env ONLY=Zap,Arrow  PROPS=Hook,Boulder"""
from heroes import *
import export, sculpt, chars
import numpy as np
export.OUT = ART+'/FBX/Fx'; os.makedirs(export.OUT, exist_ok=True); WORK = 'D:/AI/work/'
def one(n, bm, smooth=True):
    """one colour, given by the game"""
    me = bpy.data.meshes.new('SM_'+n); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); me.polygons.foreach_set('use_smooth', [smooth]*len(me.polygons)); me.materials.append(bpy.data.materials.new('M_Fx')); me.uv_layers.new(name='UVMap'); o = bpy.data.objects.new('SM_'+n, me); bpy.context.scene.collection.objects.link(o); return o
def merge(*L):
    out = bmesh.new()
    for bm in L: me = bpy.data.meshes.new('t'); bm.to_mesh(me); bm.free(); out.from_mesh(me); bpy.data.meshes.remove(me)
    return out
def mv(bm, m): bm.transform(m); return bm
def jag(L, w, g, n, r0, fork=3):
    """lightning along +Z from the origin, with side branches"""
    P = [(0, 0, 0)]+[(g.uniform(-w, w), g.uniform(-w, w), L*(i+g.uniform(-.25, .25))/n) for i in range(1, n)]+[(0, 0, L)]
    def poly(P, r0, r1):
        r = lambda i: r0+(r1-r0)*i/(len(P)-1); return merge(*[limb(P[i], P[i+1], [(-.03, r(i), r(i)), (1.03, r(i+1), r(i+1))], 5) for i in range(len(P)-1)])
    B = [poly(P, r0, r0*1.3)]
    for k in range(fork):
        i = g.randrange(2, n-1); q = V(P[i]); d = V((g.uniform(-1, 1), g.uniform(-1, 1), -g.uniform(.3, .9))).normalized()*L/n; Q = [tuple(q)]
        for j in range(3): q = q+d+V((g.uniform(-w, w), g.uniform(-w, w), 0))*.6; Q.append(tuple(q))
        B.append(poly(Q, r0*.6, r0*.12))
    return merge(*B)
g = random.Random(5)
FLAT = dict(
 Chip=lambda: one('Chip', rock(g, .5, .38, .3, 9, .1), False),
 Spark=lambda: one('Spark', hull([V(p) for p in ((.62, 0, 0), (-.62, 0, 0), (0, .1, 0), (0, -.1, 0), (0, 0, .1), (0, 0, -.1))]), False),
 Drop=lambda: one('Drop', lathe([(.001, .62), (.1, .34), (.24, .08), (.32, -.12), (.3, -.28), (.17, -.4), (.001, -.44)], 12)),
 Leaf=lambda: one('Leaf', mv(leaf(1.1, .52, .02, .22), T(0, 0, .55)), False),
 Petal=lambda: one('Petal', merge(*[mv(leaf(.62, .4, .02, -.35), R('Z', 72*i)@R('X', 62)) for i in range(5)], ball(.13, sub=1))),
 Plume=lambda: one('Plume', merge(mv(leaf(1.2, .3, .012, .1), T(0, 0, .6)), limb((0, 0, -.8), (0, 0, .6), [(0, .012, .012), (1, .02, .02)], 4)), False),
 Orb=lambda: one('Orb', merge(ball(.3, sub=2), *[limb((0, 0, 0), tuple(V((cos(2.4*i)*math.sqrt(1-z*z), sin(2.4*i)*math.sqrt(1-z*z), z))*.72), [(0, .13, .13), (1, .003, .003)], 5) for i, z in enumerate([1-2*(k+.5)/12 for k in range(12)])]), False),
 Zap=lambda: one('Zap', jag(8.4, .34, g, 11, .055, 5), False),
 Volt=lambda: one('Volt', mv(merge(jag(1.9, .13, g, 7, .05, 2), jag(1.9, .16, g, 8, .03, 2)), R('Y', 90)@T(0, 0, -.7)), False),
 Bird=lambda: one('Bird', merge(limb((-.4, 0, 0), (.42, 0, 0), [(0, .02, .1), (.5, .1, .1), (.85, .08, .08), (1, .005, .005)], 6), *[mv(plate([(-.16, 0), (.2, 0), (.06, .75), (-.12, .95)], .02), R('X', s*90)) for s in (-1, 1)]), False))
def crystal_():
    m = Model('SM_FxCrystal'); m.seg = 2; q = random.Random(2)
    for i in range(6): a = 1.05*i; m.add(crystal(.09+.05*(i == 0), .95 if i == 0 else q.uniform(.4, .7)), glowc('2f8fe0', 'd6f4ff'), 'Glow', bevel=.006, xf=T(*((0, 0, -.05) if i == 0 else (cos(a)*.13, sin(a)*.13, -.05)))@R('Z', math.degrees(a))@R('Y', 0 if i == 0 else q.uniform(18, 34)), edge=0)
    return m.finish()
def arrow_():
    m = Model('SM_FxArrow'); m.seg = 2; m.add(limb((-.5, 0, 0), (.36, 0, 0), [(0, .012, .012), (1, .012, .012)], 8), hexc('8a6440'), bevel=0, kind='leather'); m.add(limb((.3, 0, 0), (.56, 0, 0), [(0, .012, .014), (.18, .058, .016), (1, .002, .002)], 4), hexc('c2c8d2'), bevel=.003, edge=.5, **MT); m.add(limb((.26, 0, 0), (.33, 0, 0), [(0, .019, .019), (1, .017, .017)], 8), LEATHER*1.4, bevel=.002)
    for k in range(3): m.add(plate([(-.48, .012), (-.2, .012), (-.26, .07), (-.52, .075)], .006), hexc('d8c8a0') if k else hexc('b0402c'), bevel=0, xf=R('X', 120*k), kind='plain')
    return m.finish()
def sabre_(): m = Model('SM_FxSabre'); m.seg = 2; sabre(m, R('Y', 90)@T(0, 0, -.35), 'Body', hexc('27305f'), hexc('b0653a')); return m.finish()
def rope_():
    m = Model('SM_FxRope'); m.seg = 1
    for k in range(3): m.add(tube([(x/24, .016*cos(x*.9+k*2.09), .016*sin(x*.9+k*2.09)) for x in range(25)], [.016, .016], 5, 48), hexc('c0a070')*(1-.12*k), bevel=0, kind='cloth')
    return m.finish()
BAKED = dict(Crystal=crystal_, Arrow=arrow_, Sabre=sabre_, Rope=rope_)
# ---- whole objects made by hand, used until a sculpted one exists; front looks along -Y here
import things
def grab(make, part):
    """one part of an old model as a model of its own"""
    o = make(); k = list(o['parts']).index(part); bm = bmesh.new(); bm.from_mesh(o.data); l = bm.faces.layers.int['grp']; bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[l] != k], context='FACES'); bm.to_mesh(o.data); bm.free(); return o
def shield_(): o = grab(chars.captain, 'Shield'); o.data.transform(R('Y', 2)@R('Z', -20)); return o
def hammer_():
    o = grab(chars.captain, 'Weapon'); v = V((-.35, -.5, -.44)); o.data.transform(v.rotation_difference(V((0, 0, 1))).to_matrix().to_4x4()); return o
def banner_(): return grab(lambda: chars.creep('Banner'), 'Weapon')
def lantern_():
    m = Model('SM_L'); m.seg = 2; BR = hexc('a8782c'); m.add(lathe([(.02, 1.0), (.06, .96), (.24, .8), (.22, .76)], 8), BR, bevel=.01, **MT); m.add(lathe([(.17, .2), (.2, .76)], 8), glowc('f0a020', 'fff0b0'), 'Glow', bevel=0, edge=0); m.add(lathe([(.16, 0), (.25, .06), (.25, .14), (.18, .2)], 8), BR, bevel=.01, **MT); m.add(tube([(cos(t)*.09, 0, 1.08+sin(t)*.09) for t in [2*pi*i/12 for i in range(13)]], [.016, .016], 6, 24), BR*1.2, bevel=0, **MT)
    for i in range(8): a = 2*pi*(i+.5)/8; m.add(limb((cos(a)*.18, sin(a)*.18, .18), (cos(a)*.21, sin(a)*.21, .78), [(0, .016, .016), (1, .016, .016)], 6), BR*.9, bevel=.003, **MT)
    for s in (-1, 1):
        for i in range(4): m.add(leaf(.46-.06*i, .13, .014, .1), BR*(1.3-.1*i), bevel=.004, xf=T(s*.2, .02, .5-.05*i)@R('Y', -s*(118-18*i)), **MT)
    return m.finish()
def moon_():
    m = Model('SM_Mo'); m.seg = 2; q = random.Random(4); A = [radians(t) for t in range(-205, 26, 10)]; O = [(cos(t), sin(t)) for t in A]; I = [(cos(t)*.74, .2+sin(t)*.74) for t in reversed(A[1:-1])]
    m.add(plate(O+I, .26, .3), hexc('cfd2dc'), bevel=.03, kind='stone')
    for i in range(16): t = q.uniform(-2.9, -.25); r = q.uniform(.8, .92); m.add(ball(q.uniform(.03, .075), .05, None, 2), hexc('a4a8b8'), bevel=0, xf=T(cos(t)*r, -.14, sin(t)*r-.02), kind='stone')
    for i in range(9): t = -2.7+.27*i; m.add(plate([(0, -.05), (.03, 0), (0, .05), (-.03, 0)], .03), glowc('8a50ff', 'd8c0ff'), 'Glow', bevel=0, edge=0, xf=T(cos(t)*.87, -.145, sin(t)*.87)@R('Y', -math.degrees(t)))
    return m.finish()
def vines_():
    m = Model('SM_Vi'); m.seg = 2; q = random.Random(8); m.add(rock(q, .42, .42, .12, 26, .3), hexc('3a2c1c'), bevel=.02, kind='leather')
    for i in range(6):
        a = 2*pi*i/6+q.uniform(-.2, .2); h = q.uniform(.9, 1.35); r = q.uniform(.26, .34); P = [(cos(a)*.14, sin(a)*.14, 0), (cos(a)*r*1.3, sin(a)*r*1.3, h*.35), (cos(a)*r*1.35, sin(a)*r*1.35, h*.72), (cos(a)*r*.8, sin(a)*r*.8, h), (cos(a)*r*.3, sin(a)*r*.3, h*.92), (cos(a)*r*.35, sin(a)*r*.35, h*.8)]
        m.add(tube(P, [.085, .07, .055, .04, .024, .006], 8, 22), mix(hexc('2e3f1c'), hexc('4c3a22'), q.random()), bevel=0, smooth=True, kind='leather')
        for k in range(9): t = .15+k*.085; s_ = spline(P, 22)[min(21, int(t*22))]; m.add(ball(.026*(1.2-t), sub=1), glowc('6cc020', 'd8ff80') if k % 3 == 0 else hexc('8a9a4a'), 'Glow' if k % 3 == 0 else 'Paint', bevel=0, xf=T(*(V(s_)-V((cos(a), sin(a), 0))*.06*(1.1-t))))
        for k in range(3): m.add(leaf(.2, .09, .012, .3), hexc('4a6a22')*q.uniform(.8, 1.3), bevel=.003, xf=T(*spline(P, 22)[5+5*k])@R('Z', q.uniform(0, 360))@R('X', q.uniform(60, 130)), kind='plain')
    return m.finish()
def skull_():
    m = Model('SM_Sk'); m.seg = 2; B = hexc('cfc4a0'); q = random.Random(3); m.add(ball(.24, .25, .22, 3), B, bevel=0, smooth=True, xf=T(0, .05, .62), kind='stone'); m.add(limb((0, -.06, .6), (0, -.2, .1), [(0, .2, .17), (.35, .15, .13), (.75, .1, .1), (1, .085, .07)], 10), B*.95, bevel=.012, kind='stone'); m.add(limb((0, 0, .32), (0, -.1, .02), [(0, .12, .07), (1, .06, .05)], 8), B*.75, bevel=.01, kind='stone')
    for s in (-1, 1):
        m.add(ball(.068, .05, .06, 2), hexc('15120c'), bevel=0, xf=T(s*.115, -.17, .6)); m.add(ball(.038, .03, .036, 2), glowc('60e020', 'e0ffa0'), 'Glow', bevel=0, edge=0, xf=T(s*.115, -.205, .6)); m.add(tube([(s*.16, .04, .74), (s*.38, .08, .86), (s*.52, .02, 1.08), (s*.42, -.08, 1.3), (s*.3, -.12, 1.36)], [.07, .062, .048, .03, .004], 8, 18), hexc('5a4a38'), bevel=0, kind='leather'); m.add(ball(.02, .02, .03, 1), hexc('15120c'), bevel=0, xf=T(s*.03, -.29, .2)); m.add(box(.1, .06, .05), B, bevel=.015, xf=T(s*.115, -.19, .69)@R('Y', s*16), kind='stone')
        for i in range(4): m.add(ball(.016, .016, .035, 1), B*1.15, bevel=0, xf=T(s*(.075-.008*i), -.12-.035*i, .08-.004*i), kind='stone')
    for i in range(16): a = q.uniform(0, 6.3); m.add(leaf(.17, .09, .012, .3), hexc('5a7a24')*q.uniform(.7, 1.3), bevel=.003, xf=T(cos(a)*.19, .06+sin(a)*.18, .78)@R('Z', math.degrees(a)+90)@R('X', -40), kind='plain')
    for x, y, k in ((.05, .1, 1.7), (-.08, .05, 1.3)): shroom(m, T(x, y, .8), k, hexc('7ab02a'), True)
    return m.finish()
def shrooms_():
    m = Model('SM_Sh'); m.seg = 2; q = random.Random(6); m.add(rock(q, .42, .4, .1, 26, .3), hexc('33401c'), bevel=.02, kind='cloth')
    for i, (x, y, k) in enumerate(((0, 0, 6.2), (.2, -.12, 4.2), (-.22, -.06, 4.6), (.08, .22, 3.6), (-.12, .2, 3.0), (.3, .12, 2.6), (-.3, .14, 2.4), (-.05, -.26, 2.8))): shroom(m, T(x, y, .02)@R('X', q.uniform(-10, 10))@R('Y', q.uniform(-10, 10)), k, mix(hexc('5f9a1e'), hexc('a8c832'), q.random()), True)
    for i in range(9): a = q.uniform(0, 6.3); m.add(ball(q.uniform(.02, .045), sub=2), glowc('80d020', 'e8ffa0'), 'Glow', bevel=0, edge=0, xf=T(cos(a)*.36, sin(a)*.34, .1))
    return m.finish()
def sapling_():
    m = Model('SM_Sa'); m.seg = 2; q = random.Random(9); BK = hexc('5a4028')
    m.add(tube([(0, 0, -.02), (.08, 0, .35), (-.05, .04, .7), (.04, 0, 1.05), (0, 0, 1.4)], [.16, .11, .09, .08, .05], 9, 16), BK, bevel=0, kind='leather')
    for i in range(6): a = 1.05*i; m.add(tube([(0, 0, .1), (cos(a)*.18, sin(a)*.18, .06), (cos(a)*.36, sin(a)*.36, -.02)], [.07, .05, .012], 6, 6), BK*.9, bevel=0, kind='leather'); m.add(tube([(0, 0, .95+.08*(i % 3)), (cos(a)*.25, sin(a)*.25, 1.25), (cos(a)*.42, sin(a)*.42, 1.5)], [.05, .035, .012], 6, 6), BK, bevel=0, kind='leather')
    for i in range(230):
        z = 1-2*(i+.5)/230; a = i*2.39996; r = math.sqrt(1-z*z); p_ = V((cos(a)*r*.66, sin(a)*r*.66, 1.62+z*.52))*1; p_.x *= q.uniform(.75, 1.08); p_.y *= q.uniform(.75, 1.08); m.add(leaf(.26, .15, .012, .25), mix(hexc('3f7a1c'), hexc('9cd044'), q.random()*.6+.2*(z+1)), bevel=0, xf=T(*p_)@R('Z', math.degrees(a)+90)@R('X', -70+50*z), kind='plain')
    for i in range(18): a = q.uniform(0, 6.3); z = q.uniform(-.6, .95); r = math.sqrt(1-z*z); m.add(ball(.042, sub=2), glowc('d0e030', 'ffffb0'), 'Glow', bevel=0, edge=0, xf=T(cos(a)*r*.72, sin(a)*r*.72, 1.62+z*.56))
    return m.finish()
def bark_():
    m = Model('SM_Ba'); m.seg = 2; q = random.Random(2)
    for i in range(9):
        x = -.4+.1*i; a = x*1.1; m.add(limb((sin(a)*.62, .3-cos(a)*.5, .02+abs(x)*.35), (sin(a)*.62, .3-cos(a)*.5, 1.05-abs(x)*.4+q.uniform(-.06, .06)), [(0, .05, .04), (.3, .07, .05), (.7, .068, .055), (1, .035, .03)], 6), mix(hexc('6a4a2c'), hexc('4a3320'), q.random()), bevel=.01, kind='leather')
    for i in range(16): a = q.uniform(-.45, .45); m.add(leaf(.17, .1, .012, .3), hexc('5a9a2a')*q.uniform(.8, 1.3), bevel=.003, xf=T(sin(a)*.66, .24-cos(a)*.5, q.uniform(.2, .95))@R('Y', q.uniform(-70, 70))@R('X', 14), kind='plain')
    for x, z in ((-.15, .5), (.05, .72), (.15, .32)): m.add(plate([(0, -.12), (.018, 0), (0, .14), (-.018, 0)], .03), glowc('70e030', 'e0ffb0'), 'Glow', bevel=0, edge=0, xf=T(x, -.27, z))
    return m.finish()
def cloud_():
    m = Model('SM_Cl'); m.seg = 1; q = random.Random(12)
    for i in range(70): a = q.uniform(0, 6.3); r = q.random()**.55; z = q.uniform(-.12, .25)*(1.1-r); k = q.uniform(.2, .36)*(1.15-.55*r); m.add(ball(k, k, k*.78, 3), mix(hexc('2c3444'), hexc('76849a'), max(0, min(1, .45+z*1.6+q.uniform(-.15, .15)))), bevel=0, smooth=True, xf=T(cos(a)*r, sin(a)*r*.8, z), kind='plain')
    for i in range(7): a = q.uniform(0, 6.3); P = [(cos(a+k*.16)*(.35+.16*k), sin(a+k*.16)*(.3+.13*k), q.uniform(.3, .4)-.05*k+q.uniform(-.03, .03)) for k in range(5)]; m.add(tube(P, [.012, .02, .008], 4, 8), glowc('4090ff', 'd0ecff'), 'Glow', bevel=0, edge=0)
    return m.finish()
def feather_():
    m = Model('SM_Fe'); m.seg = 1; m.add(tube([(0, 0, 0), (.03, 0, .35), (.02, 0, .75), (-.05, 0, 1.08)], [.02, .017, .011, .003], 6, 14), hexc('d8c8a4'), bevel=0)
    for s in (-1, 1):
        for i in range(26): t = i/25; z = .22+.84*t; w = .19*math.sin(min(1, t*1.5+.25)*pi*.82)+.02; c = hexc('6a4a30') if (i//4) % 2 else hexc('d9c49a'); m.add(leaf(w*1.5, .06, .006, .15), c, bevel=0, xf=T(.03*(1-t*2.2) if t > .5 else .025, 0, z)@R('Y', -s*(142-10*t)), kind='plain')
    return m.finish()
def wolf_():
    """the pelt's head of the trapper"""
    with bpy.data.libraries.load(ART+'/Sculpt/Lovchiy.blend') as (a, b): b.objects = [x for x in a.objects]
    o = b.objects[0]; bpy.context.scene.collection.objects.link(o); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < .62 or (v.co.y > .16 and v.co.z < .72)], context='VERTS'); bm.to_mesh(o.data); bm.free(); return o
HAND = dict(Shield=shield_, Hammer=hammer_, Banner=banner_, Lantern=lantern_, Moon=moon_, Vines=vines_, Skull=skull_, Shrooms=shrooms_, Sapling=sapling_, Bark=bark_, Cloud=cloud_, Feather=feather_, Trap=things.trap_, Ward=things.ward, Owl=things.owl, Rune=things.rune, Bloom=things.flower_)
def hand(n):
    size, how = PROP[n]; o = HAND[n](); P = np.array([v.co for v in o.data.vertices]); o.data.transform(R('Z', 90)); P = np.array([v.co for v in o.data.vertices]); lo, hi = P.min(0), P.max(0); k = size/max(hi-lo); o.data.transform(S(k)@T(-(lo[0]+hi[0])/2, -(lo[1]+hi[1])/2, -((lo[2]+hi[2])/2 if how == 'c' else lo[2]))); o.name = o.data.name = 'SM_Fx'+n; return o
# sculpted: height or width in metres, "c" hangs by its centre, "g" stands on the ground
PROP = dict(Barrack=(3.7, 'g'), Hut=(3.7, 'g'), Fountain=(3.9, 'g'), Cart=(2.4, 'g'), Hook=(.85, 'c'), Boulder=(1.0, 'c'), Spikes=(1.15, 'g'), Roots=(1.15, 'g'), Flask=(.9, 'g'), Trap=(.95, 'g'), Bloom=(.85, 'g'), Owl=(1.0, 'g'), Wolf=(1.0, 'c'), Cloud=(4.0, 'c'), Skull=(.95, 'c'), Vines=(1.35, 'g'), Shrooms=(1.0, 'g'), Moon=(1.4, 'c'), Lantern=(.8, 'c'), Ward=(1.3, 'g'), Rune=(1.5, 'g'), Sapling=(2.8, 'g'), Bark=(.95, 'c'), Banner=(2.0, 'g'), Hammer=(1.25, 'c'), Shield=(1.15, 'c'), Feather=(1.05, 'g'))
GLOW = dict(Fountain='30e8d8', Cart='ffc040', Barrack='ffb040', Hut='ffb040', Boulder='ff9a20', Flask='b050ff', Bloom='ffc840', Wolf='80c0ff', Cloud='60b0ff', Skull='80ff30', Vines='80ff30', Moon='a070ff', Lantern='ffc040', Ward='ffb040', Rune='a0d8ff', Sapling='d0ff50', Bark='70ff50', Owl='ffb020')
def dress(o, src):
    """bake() reads a colour and a mask from the painted material"""
    me = o.data; me.uv_layers[0].name = 'src'; me.uv_layers.new(name='UVMap'); mt = me.materials[0]; nt = mt.node_tree; tx = [x for x in nt.nodes if x.type == 'TEX_IMAGE']; u = nt.nodes.new('ShaderNodeUVMap'); u.uv_map = 'src'
    for x in tx: nt.links.new(u.outputs[0], x.inputs[0])
    next(x for x in nt.nodes if x.type == 'NORMAL_MAP').uv_map = 'src'; bc = next(x for x in tx if x.outputs[0].links[0].to_socket.name == 'Base Color'); mt['out_node'], mt['out_sock'] = bc.name, bc.outputs[0].identifier; mt.name = 'src_'+src; return bc.image
def texels(o, im):
    me = o.data; w, h = im.size; px = np.empty(w*h*4, np.float32); im.pixels.foreach_get(px); px = px.reshape(h, w, 4); uv = np.empty(len(me.loops)*2); me.uv_layers['src'].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2); return px[(uv[:, 1]*h).astype(int).clip(0, h-1), (uv[:, 0]*w).astype(int).clip(0, w-1), :3]
def paintmask(o, c, glow=None):
    """surface class per corner from the painted colour; faces of the glow colour go to the glowing material"""
    r, g_, b = c.T; k = np.zeros((len(c), 4), np.float32); k[:, 3] = 1; grey = np.ptp(c, 1) < .07; leather = (r > g_) & (g_ > b) & (g_ < .36) & (r-b > .04); k[leather, 1] = .8; k[grey & (c.mean(1) < .62), 0] = .6; k[grey & (c.mean(1) < .62), 1] = .6
    for nm, d in (('Mask', k), ('Col', np.c_[c, np.ones(len(c))])): o.data.color_attributes.new(nm, 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', np.asarray(d, np.float32).ravel())
    if glow is None: return
    t = np.array([int(glow[i:i+2], 16)/255 for i in (0, 2, 4)]); n = len(o.data.polygons); st = np.empty(n, np.int32); o.data.polygons.foreach_get('loop_start', st); f = (c[st]+c[st+1]+c[st+2])/3; hue = lambda q: (q-q.min(-1, keepdims=True))/(np.ptp(q, -1)[..., None]+1e-4); near = (np.abs(hue(f)-hue(t)).max(1) < .3) & (np.ptp(f, 1) > .38) & (f.max(1) > .72); return near
def prop(n):
    size, how = PROP[n]; bpy.ops.wm.open_mainfile(filepath=WORK+f'm_{n}_painted.blend'); o = [x for x in bpy.data.objects if x.type == 'MESH'][0]
    for x in list(bpy.data.objects):
        if x is not o: bpy.data.objects.remove(x)
    if n == 'Hook': o.data.transform(R('X', 90))   # claws first: up becomes forward
    o.data.transform(R('Z', 90)); P = np.array([v.co for v in o.data.vertices]); lo, hi = P.min(0), P.max(0); k = size/max(hi-lo); o.data.transform(S(k)@T(-(lo[0]+hi[0])/2, -(lo[1]+hi[1])/2, -((lo[2]+hi[2])/2 if how == 'c' else lo[2]+.02/k)))
    c = texels(o, dress(o, n)); near = paintmask(o, c, GLOW.get(n))
    for _ in range(2): o.data.materials.append(o.data.materials[0].copy())   # bake() rewires every slot, a shared one would come out black
    l = o.data.uv_layers['UVMap']; o.data.uv_layers.active = l; l.active_render = True
    sculpt.unwrap(o, 0, lambda q: np.zeros(len(q), bool)); uvd = np.empty(len(o.data.loops)*2, np.float32); o.data.uv_layers['UVMap'].data.foreach_get('uv', uvd); print('lost corners', n, int(np.isnan(uvd).sum())); o.data.uv_layers['UVMap'].data.foreach_set('uv', np.nan_to_num(uvd)); o.name = o.data.name = 'SM_Fx'+n; o['parts'] = ['Body']
    # bake() numbers slots Paint, Metal, Glow; every slot here is the same painted material
    idx = np.zeros(len(o.data.polygons), np.int32)
    if near is not None: idx[near] = 2; print('GLOW', n, int(near.sum()))
    o.data.polygons.foreach_set('material_index', idx); return o
def wolfghost():
    o = wolf_(); o.data.transform(R('Z', 90)); P = np.array([v.co for v in o.data.vertices]); lo, hi = P.min(0), P.max(0); k = 1/max(hi-lo); o.data.transform(S(k)@T(*(-(lo+hi)/2))); o.data.materials.clear(); o.data.materials.append(bpy.data.materials.new('M_Fx')); o.data.polygons.foreach_set('material_index', [0]*len(o.data.polygons)); return o
def out(o, n):
    used = sorted({p.material_index for p in o.data.polygons}); ms = [o.data.materials[i] for i in used]; idx = [used.index(p.material_index) for p in o.data.polygons]; o.data.materials.clear()
    for m in ms: o.data.materials.append(m)
    o.data.polygons.foreach_set('material_index', idx); [o.data.color_attributes.remove(o.data.color_attributes[c]) for c in ('Col', 'Mask') if c in o.data.color_attributes]
    if 'src' in o.data.uv_layers: o.data.uv_layers.remove(o.data.uv_layers['src'])
    o.name = 'SM_'+n; export.fbx(o); o.hide_render = False; sheet_render([[o]], WORK+f'fx_{n}.png', 900, ((0, 0), (-30, 40))); print('FX', n, len(o.data.polygons), [round(x, 2) for x in o.dimensions])
if __name__ == '__main__':
    P = [x for x in os.environ.get('PROPS', '').split(',') if x]; only = [x for x in os.environ.get('ONLY', '').split(',') if x] or ([] if P or os.environ.get('HANDS') else [*FLAT, *BAKED])
    for n in only:
        reset(); scene_setup(64, 64); random.seed(7)
        if n in FLAT: out(FLAT[n](), n)
        else: o = BAKED[n](); export.bake(o, 512); out(o, n)
    for n in [x for x in os.environ.get('HANDS', '').split(',') if x]:
        reset(); random.seed(7)
        if n == 'Wolf': out(wolfghost(), n); continue
        scene_setup(64, 64); o = hand(n); export.bake(o, 1024); out(o, n)
    for n in P: reset(); o = prop(n); scene_setup(64, 64); export.bake(o, 1024); out(o, n)
