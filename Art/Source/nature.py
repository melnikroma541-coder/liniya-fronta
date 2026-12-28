"""Realistic vegetation and rocks: Art/Nature/*.fbx + leaf card atlas"""
from lib import *
import numpy as np
from mathutils import Euler
NAT = ART+'/Nature'
def img_mat(name, col=None, nrm=None, alpha=False):
    m = bpy.data.materials.new(name); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; p = next(x for x in n if x.type == 'BSDF_PRINCIPLED'); p.inputs['Roughness'].default_value = .75
    if col:
        t = n.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(col, check_existing=True); l.new(t.outputs[0], p.inputs['Base Color'])
        if alpha: l.new(t.outputs[1], p.inputs['Alpha'])
    return m
def leaf_cards():
    """render bunches of the photographed leaves into a 2x2 atlas: colour+alpha, and view-space normals"""
    reset(); sc = bpy.context.scene; tw = []
    for i in range(1, 6):
        bpy.ops.import_scene.fbx(filepath=f'{NAT}/Leaf_Twig_0{i}.fbx')
        for x in [x for x in bpy.data.objects if x.name.startswith('UCX')]: bpy.data.objects.remove(x)   # collision hulls
        o = [x for x in bpy.context.selected_objects if x.type == 'MESH'][0]
        me = o.data; me.transform(o.matrix_world); o.matrix_world = Matrix(); zs = [v.co for v in me.vertices]; ax = max(range(3), key=lambda a: max(v[a] for v in zs)-min(v[a] for v in zs)); s = 1/(max(v[ax] for v in zs)-min(v[ax] for v in zs)); me.transform(Matrix.Scale(s, 4))
        if ax == 2: pass
        elif ax == 0: me.transform(R('Y', -90))
        else: me.transform(R('X', 90))
        me.materials.clear(); me.materials.append(img_mat('lf', f'{NAT}/T_LeafTree_01_Foliage_CA.png', alpha=True)); me.polygons.foreach_set('material_index', [0]*len(me.polygons)); o.hide_render = True; tw.append(o)
    g = random.Random(3); obs = []
    for q in range(4):
        cx, cy = (q % 2)*2-1, (q//2)*2-1
        for i in range(24):
            a = radians(g.uniform(-80, 80)); L = g.uniform(.6, .95); o = bpy.data.objects.new('t', tw[g.randrange(5)].data); sc.collection.objects.link(o); r0 = g.uniform(0, .62)
            o.matrix_world = Matrix.Translation((cx+math.sin(a)*r0, g.uniform(-.25, .25), cy-.82+math.cos(a)*r0*1.1))@R('Y', math.degrees(a)+g.uniform(-14, 14))@R('X', g.uniform(-28, 28))@R('Z', g.uniform(0, 360))@S(L*.78); obs.append(o)
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = 4; co = bpy.data.objects.new('c', c); sc.collection.objects.link(co); co.location = (0, -20, 0); co.rotation_euler = (pi/2, 0, 0); sc.camera = co
    scene_setup(2048, 2048, 48); sc.render.film_transparent = True; sc.render.image_settings.color_mode = 'RGBA'
    for x in [x for x in bpy.data.objects if x.type == 'LIGHT']: x.data.energy *= .35
    next(n for n in sc.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[1].default_value = 1.15
    sc.render.filepath = ART+'/Textures/Tile/Leaves_C.png'; bpy.ops.render.render(write_still=True)
    m = bpy.data.materials.new('nrm'); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; ge = n.new('ShaderNodeNewGeometry'); mp = n.new('ShaderNodeVectorMath'); mp.operation = 'MULTIPLY_ADD'; mp.inputs[1].default_value = (.5, 0, 0); mp.inputs[2].default_value = (.5, .5, .5)
    sx = n.new('ShaderNodeSeparateXYZ'); cb = n.new('ShaderNodeCombineXYZ'); l.new(ge.outputs['Normal'], sx.inputs[0])
    def ma(o_, k): q = n.new('ShaderNodeMath'); q.operation = 'MULTIPLY_ADD'; q.inputs[1].default_value = k; q.inputs[2].default_value = .5; l.new(o_, q.inputs[0]); return q.outputs[0]
    l.new(ma(sx.outputs[0], .5), cb.inputs[0]); l.new(ma(sx.outputs[2], -.5), cb.inputs[1]); l.new(ma(sx.outputs[1], -.5), cb.inputs[2])   # faces the camera at -Y
    e = n.new('ShaderNodeEmission'); l.new(cb.outputs[0], e.inputs[0]); t = n.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(f'{NAT}/T_LeafTree_01_Foliage_CA.png', check_existing=True); tr = n.new('ShaderNodeBsdfTransparent'); mx = n.new('ShaderNodeMixShader'); l.new(t.outputs[1], mx.inputs[0]); l.new(tr.outputs[0], mx.inputs[1]); l.new(e.outputs[0], mx.inputs[2]); l.new(mx.outputs[0], next(x for x in n if x.type == 'OUTPUT_MATERIAL').inputs[0])
    for o in tw: o.data.materials[0] = m
    sc.view_settings.view_transform = 'Raw'; sc.cycles.use_denoising = False; sc.render.filepath = ART+'/Textures/Tile/Leaves_N.png'; bpy.ops.render.render(write_still=True)

class Build:
    """mesh with UVs, wind weight in vertex colour R and optional custom normals"""
    def __init__(s): s.v, s.f, s.uv, s.m, s.w, s.n = [], [], [], [], [], []
    def tube(s, pts, rad, n=8, seg=None, mat=0, lobes=0, tile=1.0, w0=0, w1=0):
        seg = seg or len(pts)*2; P = spline(pts, seg); k0 = len(s.v); d = 0; u = None; circ = max(1, round(2*pi*max(rad)/tile*1.0))
        for i, p in enumerate(P):
            t = (P[min(i+1, seg)]-P[max(i-1, 0)]).normalized(); u = (V((1, 0, 0)) if abs(t.x) < .8 else V((0, 1, 0))) if u is None else u; u = (u-t*u.dot(t)).normalized(); b = t.cross(u)
            f = i/seg*(len(rad)-1); k = min(int(f), len(rad)-2); r = lerp(rad[k], rad[k+1], f-k); d += (p-P[max(i-1, 0)]).length
            for j in range(n+1):
                a = 2*pi*j/n; q = r*(1+lobes*math.sin(a*5+i*.35)*(1-i/seg)); s.v.append(p+(u*cos(a)+b*sin(a))*q); s.n.append((u*cos(a)+b*sin(a))); s.w.append(lerp(w0, w1, i/seg)); s.uv.append((j/n*circ, d/tile/2))
        for i in range(seg):
            for j in range(n): a = k0+i*(n+1)+j; s.f.append((a, a+1, a+n+2, a+n+1)); s.m.append(mat)
    def card(s, base, up, side, L, W, q, mat, cen, w, bend=.16, rows=2):
        """leaf card; normals point away from the crown centre for soft shading"""
        up, side = up.normalized(), side.normalized(); out = up.cross(side); k0 = len(s.v); u0, v0 = (q % 2)*.5, (q//2)*.5
        for i in range(rows+1):
            t = i/rows; p = base+up*L*t+out*(bend*L*(t*t))-V((0, 0, .10*L*t*t))
            for j in range(3): x = j-1; c = p+side*W/2*x-out*abs(x)*W*.10; s.v.append(c); s.uv.append((u0+.5*(j/2), v0+.5*t)); s.n.append(((c-cen).normalized()*.8+V((0, 0, .45))).normalized()); s.w.append(w*(.4+.6*t))
        for i in range(rows):
            for j in range(2): a = k0+i*3+j; s.f.append((a, a+1, a+4, a+3)); s.m.append(mat)
    def make(s, name, mats):
        me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in s.v], [], s.f); uv = me.uv_layers.new(name='UV'); col = me.color_attributes.new('Wind', 'BYTE_COLOR', 'CORNER')
        for l in me.loops: uv.data[l.index].uv = s.uv[l.vertex_index]; w = s.w[l.vertex_index]; col.data[l.index].color_srgb = (w, w, w, 1)
        for m in mats: me.materials.append(m)
        me.polygons.foreach_set('material_index', s.m); me.polygons.foreach_set('use_smooth', [True]*len(me.polygons)); me.normals_split_custom_set_from_vertices([tuple(n) for n in s.n]); me.update()
        o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); me.calc_loop_triangles(); print('NATURE', name, len(me.loop_triangles), 'tris', [round(x, 2) for x in o.dimensions]); return o
def mats(): return [img_mat('Bark', f'{NAT}/T_Bark_01_C.png'), img_mat('Leaves', ART+'/Textures/Tile/Leaves_C.png', alpha=True)]
def tree(name, seed, H, spread, cards, trunk=.3):
    g = random.Random(seed); b = Build(); lean = V((g.uniform(-.5, .5), g.uniform(-.5, .5), 0)); fork = H*g.uniform(.34, .42); top = V((lean.x, lean.y, H*.72)); crown = V((lean.x*.8, lean.y*.8, H*.66))
    b.tube([(0, 0, -.25), (0, 0, .15), (lean.x*.1, lean.y*.1, fork*.5), (lean.x*.4, lean.y*.4, fork), tuple(top)], [trunk*1.55, trunk*1.12, trunk*.86, trunk*.7, trunk*.16], 12, 14, lobes=.09, tile=.9, w1=.25)
    for i in range(7):
        a = 2*pi*i/7+g.uniform(-.3, .3); L = trunk*g.uniform(3, 4.6); b.tube([(cos(a)*trunk*.55, sin(a)*trunk*.55, trunk*1.5), (cos(a)*trunk*1.5, sin(a)*trunk*1.5, trunk*.42), (cos(a+.15)*L, sin(a+.15)*L, -.12)], [trunk*.36, trunk*.3, trunk*.07], 7, 6, tile=.9)
    ends = []
    for i in range(9):
        a = i*2.399+g.uniform(-.3, .3); z = lerp(fork*.92, H*.68, (i/8)**.9); t = (z-fork)/(H*.72-fork); p0 = V((lean.x*lerp(.4, 1, max(0, t)), lean.y*lerp(.4, 1, max(0, t)), z)); R_ = spread*lerp(1, .45, max(0, t))*g.uniform(.75, 1.05); rise = H*g.uniform(.1, .2)
        p1 = p0+V((cos(a)*R_*.5, sin(a)*R_*.5, rise*.5)); p2 = p0+V((cos(a+.2)*R_, sin(a+.2)*R_, rise)); r = trunk*lerp(.42, .2, max(0, t)); b.tube([tuple(p0), tuple(p1), tuple(p2)], [r, r*.6, r*.12], 7, 6, tile=.9, w0=.2, w1=.6); ends += [p1, p1.lerp(p2, .5), p2, p2]
        for k in range(2): s_ = p0.lerp(p2, g.uniform(.45, .7)); e = s_+V((g.uniform(-1, 1), g.uniform(-1, 1), g.uniform(.2, .8)))*spread*.33; b.tube([tuple(s_), tuple(s_.lerp(e, .5)+V((0, 0, .05))), tuple(e)], [r*.4, r*.25, r*.06], 5, 4, tile=.9, w0=.4, w1=.7); ends.append(e)
    ends += [top, top+V((0, 0, H*.1))]
    for i in range(cards):
        e = ends[i % len(ends)]; d = V((g.gauss(0, 1), g.gauss(0, 1), g.gauss(.15, .8))).normalized(); out = (e-crown); out = out.normalized() if out.length > .01 else V((0, 0, 1)); up = (d*.75+out*.8+V((0, 0, .15))).normalized(); side = up.cross(V((g.gauss(0, 1), g.gauss(0, 1), g.gauss(0, 1)))); L = spread*g.uniform(.42, .62); b.card(e-up*L*.22+d*spread*.1, up, side, L, L*1.05, g.randrange(4), 1, crown-V((0, 0, H*.1)), g.uniform(.6, 1))
    return b.make(name, mats())
def bush(name, seed, H, W, cards):
    g = random.Random(seed); b = Build(); c = V((0, 0, H*.25))
    for i in range(6): a = 2*pi*i/6; b.tube([(0, 0, -.05), (cos(a)*W*.15, sin(a)*W*.15, H*.3), (cos(a)*W*.35, sin(a)*W*.35, H*.6)], [.03, .02, .008], 5, 4, tile=.5, w1=.5)
    for i in range(cards):
        a = i*2.399; t = (i+.5)/cards; ph = math.acos(1-t*1.02) if t < .98 else 1.5; o = V((cos(a)*math.sin(ph)*W*.5, sin(a)*math.sin(ph)*W*.5, H*.8*cos(ph))); up = (o.normalized()+V((g.gauss(0, .3), g.gauss(0, .3), .4))).normalized(); L = H*g.uniform(.5, .72); b.card(o*.55, up, up.cross(V((g.gauss(0, 1), g.gauss(0, 1), g.gauss(0, 1)))), L, L, g.randrange(4), 1, c, g.uniform(.5, .9))
    return b.make(name, mats())
def grass(name, seed, n, H, R_, wide=.011):
    """blades with a bend; the wind weight and the UV height run from root to tip"""
    g = random.Random(seed); b = Build()
    for i in range(n):
        a = g.uniform(0, 2*pi); r = R_*math.sqrt(g.random()); p = V((cos(a)*r, sin(a)*r, 0)); h = H*g.uniform(.55, 1.1)*(1-.35*r/R_); d = V((cos(a+g.uniform(-1, 1)), sin(a+g.uniform(-1, 1)), 0)); s_ = V((-d.y, d.x, 0)); w = wide*g.uniform(.7, 1.3); bn = h*g.uniform(.25, .75); k = len(b.v); tone = g.random()
        for t, ww in ((0, 1), (.45, .85), (.8, .5)):
            q = p+V((0, 0, h*t))+d*bn*t*t
            for x in (-1, 1): b.v.append(q+s_*w*ww*x); b.uv.append((tone, t)); b.w.append(t); b.n.append((V((0, 0, 1))+d*.35+s_*x*.25).normalized())
        b.v.append(p+V((0, 0, h*.97))+d*bn); b.uv.append((tone, 1)); b.w.append(1); b.n.append(V((0, 0, 1))); b.f += [(k, k+1, k+3, k+2), (k+2, k+3, k+5, k+4), (k+4, k+5, k+6)]; b.m += [0, 0, 0]
    return b.make(name, [bpy.data.materials.new('Grass')])
def flower(name, seed):
    g = random.Random(seed); b = Build()
    for i in range(5):
        a = g.uniform(0, 6.28); r = g.uniform(0, .16); p = V((cos(a)*r, sin(a)*r, 0)); h = g.uniform(.2, .34); b.tube([tuple(p), tuple(p+V((.02, 0, h)))], [.004, .003], 3, 1, w1=1); c = p+V((.02, 0, h))
        for k in range(6): t = 2*pi*k/6; d = V((cos(t), sin(t), .25)); s_ = V((-d.y, d.x, 0)); j = len(b.v); b.v += [c, c+d*.028+s_*.013, c+d*.05, c+d*.028-s_*.013]; b.uv += [(0, .2), (0, .8), (0, 1), (0, .8)]; b.w += [1]*4; b.n += [V((0, 0, 1))]*4; b.f.append((j, j+1, j+2, j+3)); b.m.append(1)
    return b.make(name, [bpy.data.materials.new('Grass'), bpy.data.materials.new('Petal')])
def stone(name, seed, size, tris, sub=6, strata=0, chop=9):
    """weathered rock: a chopped ball, displaced at several scales, then decimated"""
    g = random.Random(seed); bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1); off = V((g.uniform(0, 99), g.uniform(0, 99), g.uniform(0, 99))); cuts = []
    for _ in range(chop): d = V((g.gauss(0, 1), g.gauss(0, 1), g.gauss(0, .8))).normalized(); cuts.append((d, g.uniform(.55, .85)))
    for v in bm.verts:
        p = v.co.normalized(); r = 1.0
        for d, k in cuts:
            q = p.dot(d)
            if q > 1e-3: r = min(r, k/q)
        r += .07*noise.noise(p*1.6+off)+.045*(.5-abs(noise.noise(p*4+off)))+.022*noise.noise(p*10+off)+.01*noise.noise(p*24+off); c = p*r
        c = V((c.x*size[0], c.y*size[1], c.z*size[2]))
        if strata: k = 1+strata*(noise.noise(V((c.x*.25, c.y*.25, c.z*3.2))+off)); c.x *= k; c.y *= k
        v.co = c
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); d = o.modifiers.new('d', 'DECIMATE'); d.ratio = tris/len(me.polygons)
    for x in bpy.data.objects: x.select_set(False)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.modifier_apply(modifier='d'); me.polygons.foreach_set('use_smooth', [True]*len(me.polygons)); me.set_sharp_from_angle(angle=radians(38)); me.materials.append(bpy.data.materials.get('Rock') or bpy.data.materials.new('Rock')); return o
def join(name, obs, lift=0):
    for x in bpy.data.objects: x.select_set(x in obs)
    bpy.context.view_layer.objects.active = obs[0]; bpy.ops.object.join(); o = obs[0]; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); o.name = o.data.name = name; o.data.uv_layers.new(name='UV'); print('NATURE', name, len(o.data.polygons), 'tris', [round(x, 2) for x in o.dimensions]); return o
def cliff(name, seed):
    g = random.Random(seed); L = []
    for i, (x, w, h) in enumerate(((-2.3, 1.5, 3.9), (-.6, 1.7, 4.9), (1.2, 1.6, 4.3), (2.6, 1.3, 3.4))):
        o = stone('s', seed*10+i, (w*1.05, g.uniform(1.2, 1.6), h*1.0), 1700, strata=.16, chop=16); o.location = (x, g.uniform(-.25, .35), -h*.12); o.rotation_euler = (0, 0, g.uniform(0, 6)); L.append(o)
    for i in range(6): s_ = g.uniform(.35, .85); o = stone('s', seed*10+20+i, (s_*1.2, s_, s_*.8), 260, 4, chop=8); o.location = (g.uniform(-3, 3), g.choice((-1, 1))*g.uniform(1.2, 1.8), s_*.25); L.append(o)
    return join(name, L)
def stump():
    g = random.Random(2); b = Build(); b.tube([(0, 0, -.1), (0, 0, .12), (0, 0, .35), (.01, 0, .56)], [.46, .38, .31, .29], 16, 8, lobes=.12, tile=.9)
    for i in range(7): a = 2*pi*i/7+g.uniform(-.2, .2); L = g.uniform(.7, 1.0); b.tube([(cos(a)*.18, sin(a)*.18, .36), (cos(a)*.46, sin(a)*.46, .13), (cos(a+.2)*L, sin(a+.2)*L, -.05)], [.13, .11, .03], 7, 6, tile=.9)
    k = len(b.v); b.v.append(V((.01, 0, .575))); b.uv.append((0, 0)); b.w.append(0); b.n.append(V((0, 0, 1)))
    for i in range(20): a = 2*pi*i/20; q = .285*(1+.08*math.sin(a*5)); b.v.append(V((.01+cos(a)*q, sin(a)*q, .555))); b.uv.append((q, 0)); b.w.append(0); b.n.append(V((0, 0, 1)))
    for i in range(20): b.f.append((k, k+1+i, k+1+(i+1) % 20)); b.m.append(1)
    return b.make('SM_Stump', [img_mat('Bark', f'{NAT}/T_Bark_01_C.png'), bpy.data.materials.new('Wood')])
def out(o):
    for q in bpy.data.objects: q.select_set(q is o)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=f'{NAT}/{o.name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_triangles=True, path_mode='STRIP', bake_anim=False, colors_type='LINEAR')
def ground():
    """the whole terrain, from Tools/map_layout.py"""
    z = np.load(NAT+'/height.npy'); m = z.shape[0]; ax = np.linspace(-82, 82, m); X, Y = np.meshgrid(ax, ax); me = bpy.data.meshes.new('SM_Ground')
    v = np.stack((X, -Y, z/100), -1).reshape(-1, 3); i = np.arange(m*m).reshape(m, m); f = np.stack((i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:]), -1).reshape(-1, 4)   # Unreal's Y runs opposite to Blender's
    me.from_pydata(v.tolist(), [], f.tolist()); me.polygons.foreach_set('use_smooth', [True]*len(me.polygons)); uv = me.uv_layers.new(name='UV'); li = np.empty(len(me.loops), 'i'); me.loops.foreach_get('vertex_index', li); uv.data.foreach_set('uv', np.stack((X.ravel()/164+.5, .5-Y.ravel()/164), -1)[li].astype('f').ravel()); me.materials.append(bpy.data.materials.new('Ground')); me.update()
    o = bpy.data.objects.new('SM_Ground', me); bpy.context.scene.collection.objects.link(o); assert me.polygons[0].normal.z > 0; print('NATURE ground', len(me.polygons)*2, 'tris'); return o
if os.environ.get('ONLY') == 'ground': reset(); out(ground()); raise SystemExit
if __name__ == '__main__':
    leaf_cards(); reset()
    L = [tree('SM_TreeA', 1, 7.6, 2.5, 190), tree('SM_TreeB', 5, 8.8, 2.8, 220, .34), tree('SM_TreeC', 9, 6.2, 2.2, 160, .24), bush('SM_BushA', 3, 1.3, 1.7, 34), bush('SM_BushB', 8, .85, 1.3, 26),
         grass('SM_GrassA', 1, 26, .30, .24), grass('SM_GrassB', 2, 20, .42, .2), grass('SM_GrassC', 3, 30, .17, .26, .009), flower('SM_Flower', 4), stump(),
         join('SM_Rock', [stone('r', 4, (.8, .62, .55), 1100)]), join('SM_RockB', [stone('r', 6, (.55, .7, .4), 800)]), join('SM_Pebble', [stone('r', 8, (.12, .1, .07), 60, 3)]), cliff('SM_CliffA', 3), cliff('SM_CliffB', 7)]
    for o in L: out(o)
    for o in L: o.hide_render = True
    sc = bpy.context.scene; rk = bpy.data.materials['Rock']; rk.use_nodes = True; next(n for n in rk.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.2, .19, .17, 1)
    sheet_render([[L[0], L[1], L[2], L[3], L[4]], [L[13], L[14], L[10], L[11], L[9]]], ART+'/../Saved/nature.png', 1800); sheet_render([[L[5], L[6], L[7], L[8]]], ART+'/../Saved/grass.png', 1200)
