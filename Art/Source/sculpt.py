"""Heroes sculpted from a picture (Art/Sculpt/<Hero>.blend: A-pose, painted) -> the same kind of object the procedural heroes give:
arms bent into the rest pose the animations were written for, vertex groups, joints in RIG, own staff. Numbers are sculpt units (height -0.95..0.95) until up()."""
from chars import *
import numpy as np, json
K, FLOOR = 1.068, -.9515
def step(a, b, x): return np.clip((x-a)/(b-a), 0, 1)
def unit(v): return v/np.linalg.norm(v)
def turn(a, b): return np.array(V(a).rotation_difference(V(b)).to_matrix())

def staff_and_rod():
    """the parts that stay procedural: staff with its crystal, lightning rod of the shoulder"""
    m = Model('SM_Parts'); m.seg = 2; M = dict(mat='Metal'); wood = hexc('5a3826'); X = Matrix.Scale(1.08, 4); G = dict(grp='Weapon'); m.b = 'weapon'
    m.add(lathe([(.031, .1), (.029, .6), (.031, 1.2), (.034, 1.66)], 12), wood, bevel=.004, xf=X, **G)
    m.add(lathe([(.034, .0), (.05, .025), (.05, .12), (.036, .15)], 12), STEEL, bevel=.008, xf=X, **G, **M)
    for i in range(7): m.add(lathe([(.036, .86+.05*i), (.04, .88+.05*i), (.036, .905+.05*i)], 12), LEATHER*1.4, bevel=.004, xf=X, **G)
    m.add(lathe([(.04, 1.6), (.062, 1.64), (.062, 1.68), (.045, 1.7), (.075, 1.76), (.06, 1.79)], 14), COPPER, bevel=.008, xf=X, edge=.5, **G, **M)
    for i in range(3): m.add(tube([(.03, 0, 1.75), (.13, 0, 1.81), (.15, 0, 1.9), (.115, 0, 2.06)], [.034, .034, .03, .005], 8, 14), COPPER*1.08, bevel=.005, xf=X@R('Z', 120*i-90), **G, **M)
    m.add(crystal(.07, .27), glowc('4aa8e0', 'c4f0ff'), 'Glow', bevel=.006, xf=X@T(0, 0, 1.78), edge=0, **G)
    m.b = lambda co: {'spine_02': .75, 'upperarm_l': .25}; L = T(.197*K, -.048*K, (.64-FLOOR)*K)
    for z, r in ((0, .062), (.045, .052)): m.add(lathe([(r*.8, z), (r, z+.012), (r, z+.03), (r*.8, z+.042)], 14), COPPER, bevel=.005, xf=L, **M)
    m.add(lathe([(.027, .08), (.024, .18), (.034, .195), (.034, .22)], 12), COPPER, bevel=.004, xf=L, **M)
    for x in (-1, 0, 1): m.add(tube([(0, 0, .205), (x*.052, 0, .225), (x*.058, 0, .27), (x*.054, 0, .34 if x else .37)], [.019, .019, .017, .004], 8, 10), COPPER*1.1, bevel=.003, xf=L, **M)
    return m.finish()

def weights(P, braid):
    """bone -> weight per vertex, from where things are on the figure"""
    x, y, z = P.T; ax = abs(x); n = len(P); W = {}
    def put(b, w): W[b] = W.get(b, np.zeros(n))+w
    left = step(-.07, .07, x)
    free = np.ones(n); hd = np.maximum(step(.675, .715, z), step(.6, .68, z)*(np.hypot(x, y+.05) < .075))
    # arms: distance out of (p) and along (s) the line shoulder - wrist
    s, p = (ax-.173)*.518-(z-.517)*.855, (ax-.173)*.855+(z-.517)*.518
    arm = step(-.115, -.08, p)*step(-.03, .06, s)*(z < .56); arm = np.where(s < .2, step(-.075, -.03, p)*step(-.02, .07, s), arm)*np.where(s < .2, y < .055, 1.)
    padl, padr = (x > .08) & (s < .16) & ((p > .045) | (z > .5)) & (z > .4) & (z < .7), (x < -.08) & (s < .13) & ((p > .035) | (z > .53)) & (z > .4) & (z < .7)
    arm = np.where(padl, .25, np.where(padr, .4, arm))
    lo, ha = step(.195, .275, s)*~(padl | padr), step(.455, .485, s)
    for q, m_ in (('l', x > 0), ('r', x < 0)): put('upperarm_'+q, arm*(1-lo)*m_); put('lowerarm_'+q, arm*lo*(1-ha)*m_); put('hand_'+q, arm*lo*ha*m_)
    free = free*(1-arm)
    # legs: distance to the bent axis hip - knee - ankle
    lx = np.interp(-z, (0, .448, .82), (.075, .192, .23)); d = np.hypot(ax-lx, (y+.03)*.8)
    leg = np.where(z < -.66, 1., np.where(z < -.4, d < .09, (d < .085)*step(-.02, -.12, z)*1.))*(z < 0)
    cape = ((y > np.interp(-z, (-.45, -.05, .1, .3, .6), (.055, .05, .04, .015, -.01))) | ((d > .1) & (z < 0) & (z > -.72) & (y > np.interp(-z, (0, .2, .32, .45, .6), (.045, .018, -.008, -.02, -.03)))))*(z < .47)*(1-leg*(z < -.4)*(d < .09))*(arm < .3); cape = np.where((z > -.4) & (d < .085) & (y < .045), 0, cape); leg = leg*(1-cape)
    kn, an = step(-.41, -.49, z), step(-.79, -.85, z)
    for q, m_ in (('l', x > 0), ('r', x < 0)): put('thigh_'+q, free*leg*(1-kn)*m_); put('calf_'+q, free*leg*kn*(1-an)*m_); put('foot_'+q, free*leg*an*m_)
    free = free*(1-leg)
    def chain(knots, mask):   # falling z -> bone
        zs = [-k[0] for k in knots]
        for i, (_, b) in enumerate(knots): put(b, mask*np.interp(-z, zs, [1. if j == i else 0. for j in range(len(knots))]))
    chain([(.47, 'spine_02'), (.3, 'cape_01'), (-.08, 'cape_02'), (-.48, 'cape_03')], free*cape); free = free*(1-cape)
    sk = .62*step(.22, -.3, z)*free; put('thigh_l', sk*left); put('thigh_r', sk*(1-left)); put('head', free*hd)
    chain([(.42, 'spine_02'), (.28, 'spine_01'), (.14, 'pelvis')], (free-sk)*(1-hd))
    for b in list(W): W[b] = np.where(braid, 0, W[b])
    t = step(.55, .7, z)*braid; put('head', t); chain([(.5, 'spine_02'), (.3, 'cape_01'), (-.08, 'cape_02')], braid*(1-t))
    return W

def unwrap(o, own, big):
    """large charts for a sculpt: faces below `own` belong to the hand-made parts; big(centre) marks what deserves a double share"""
    me = o.data; n = len(me.polygons); N = np.empty(n*3); me.polygons.foreach_get('normal', N); N = N.reshape(-1, 3); C = np.empty(n*3); me.polygons.foreach_get('center', C); C = C.reshape(-1, 3)
    by = {}
    for p in me.polygons:
        for k in p.edge_keys: by.setdefault(k, []).append(p.index)
    E_ = np.array([(f[0], f[1]) for f in by.values() if len(f) == 2]); body = np.arange(n) >= own; S_ = N.copy()
    for _ in range(12): B = S_.copy(); np.add.at(B, E_[:, 0], S_[E_[:, 1]]); np.add.at(B, E_[:, 1], S_[E_[:, 0]]); S_ = B/(np.linalg.norm(B, axis=1, keepdims=True)+1e-9)
    ax = np.array([(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, .8), (0, 0, -.8)]); lab = (S_@ax.T).argmax(1)
    # one chart never runs over two parts of the body: long charts come out skewed
    part = [next((i for i, k in enumerate(('head', 'arm_l', 'hand_l', 'arm_r', 'hand_r', 'cape', 'thigh_l', 'calf_l', 'foot_l', 'thigh_r', 'calf_r', 'foot_r', 'pelvis')) if k in g.name), 13) for g in o.vertex_groups]; vp = np.array([part[max(v.groups, key=lambda g: g.weight).group] if v.groups else 13 for v in me.vertices]); lab = lab+6*vp[[p.vertices[0] for p in me.polygons]]
    nb = [[] for _ in range(n)]
    for i, k in E_: nb[i].append(k); nb[k].append(i)
    def comps():
        cid = np.full(n, -1); cs = []
        for i in range(n):
            if cid[i] >= 0: continue
            st, c = [i], [i]; cid[i] = len(cs)
            while st:
                for g in nb[st.pop()]:
                    if cid[g] < 0 and lab[g] == lab[i]: cid[g] = len(cs); st.append(g); c.append(g)
            cs.append(c)
        return cs
    for _ in range(6):   # small charts join the neighbour they share most edges with
        ch = 0
        for c in comps():
            if len(c) < 90 and body[c[0]]:
                t = [lab[g] for f in c for g in nb[f] if lab[g] != lab[c[0]]]
                if t: lab[c] = np.bincount(t).argmax(); ch += 1
        if not ch: break
    cs = [c for c in comps() if body[c[0]]]; print('CHARTS', len(cs), flush=True)
    seam = {k for k, f in by.items() if len(f) != 2 or lab[f[0]] != lab[f[1]]}
    for e in me.edges: e.use_seam = e.key in seam
    bpy.context.view_layer.objects.active = o; bpy.context.scene.tool_settings.use_uv_select_sync = False
    def on(sel): bpy.ops.object.mode_set(mode='OBJECT'); me.polygons.foreach_set('select', sel); me.update(); bpy.ops.object.mode_set(mode='EDIT'); bpy.context.tool_settings.mesh_select_mode = (False, False, True)
    on(~body); bpy.ops.uv.smart_project(angle_limit=radians(60), island_margin=.001); bpy.ops.object.mode_set(mode='OBJECT')
    X = np.empty(len(me.vertices)*3); me.vertices.foreach_get('co', X); X = X.reshape(-1, 3); U = me.uv_layers['UVMap'].data; far = 10
    for c in cs:   # every chart is laid flat along its mean normal; charts stand apart until they are packed
        m = N[c].sum(0); m = m/(np.linalg.norm(m)+1e-9); u = np.cross((0, 0, 1) if abs(m[2]) < .9 else (0, 1, 0), m); u /= np.linalg.norm(u); w = np.cross(m, u); far += 5
        for f in c:
            for l in me.polygons[f].loop_indices: q = X[me.loops[l].vertex_index]; U[l].uv = (far+q@u, q@w)
    on(np.ones(n, bool)); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
    U = np.empty(len(me.loops)*2); me.uv_layers['UVMap'].data.foreach_get('uv', U); U = U.reshape(-1, 2); st, ln = np.empty(n, np.int32), np.empty(n, np.int32); me.polygons.foreach_get('loop_start', st); me.polygons.foreach_get('loop_total', ln); lp = np.repeat(np.arange(n), ln); U[~body[lp]] *= .55
    for c in cs:
        if np.mean(big(C[c])) > .4: U[np.isin(lp, c)] *= 2.2
    me.uv_layers['UVMap'].data.foreach_set('uv', U.ravel()); on(np.ones(n, bool)); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, margin=.0015); bpy.ops.object.mode_set(mode='OBJECT'); o['uv_ready'] = True

def gromnitsa():
    """storm mage of the outpost; reference: Art/Concepts/Gromnitsa_hd_*.png"""
    parts = staff_and_rod(); parts.data.transform(Matrix.Translation((0, 0, RIG['SM_Parts'][2])))
    with bpy.data.libraries.load(ART+'/Sculpt/Gromnitsa.blend') as (a, b): b.objects = ['Gromnitsa', 'Braid']
    body, braid = b.objects; objs = [body, braid]
    for o in objs: bpy.context.scene.collection.objects.link(o)
    # the crooked rod of the sculpt goes
    bm = bmesh.new(); bm.from_mesh(body.data); bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.x > .128 and v.co.z > .652], context='VERTS'); bm.to_mesh(body.data); bm.free(); body.data.update()
    nb = len(body.data.vertices); P = np.array([v.co for o in objs for v in o.data.vertices]); isb = np.arange(len(P)) >= nb
    J = {'upperarm': (.173, -.055, .517), 'lowerarm': (.295, -.055, .3155), 'hand': (.417, -.105, .114)}
    W = weights(P, isb); names = list(W); A = np.stack([W[k] for k in names], 1)
    # the sculpt fused the cape with skirt and legs in places: cut them apart, or the cloth stretches between them
    cp = sum(W[k] for k in ('cape_01', 'cape_02', 'cape_03'))[:nb] > .5; low = P[:nb, 2] < .15; bm = bmesh.new(); bm.from_mesh(body.data); bm.verts.ensure_lookup_table(); cut = [f for f in bm.faces if len({bool(cp[v.index]) for v in f.verts}) == 2 and all(low[v.index] for v in f.verts)]; print('CUT', len(cut))
    bmesh.ops.delete(bm, geom=cut, context='FACES_ONLY'); seen = set()
    for f in list(bm.faces):   # scraps left by the cut
        if f in seen: continue
        st, isl = [f], {f}
        while st:
            for e in st.pop().edges:
                for g in e.link_faces:
                    if g not in isl: isl.add(g); st.append(g)
        seen |= isl
        if len(isl) < 250: [bm.faces.remove(g) for g in isl]
    [bm.edges.remove(e) for e in list(bm.edges) if not e.link_faces]; bm.to_mesh(body.data); bm.free(); assert len(body.data.vertices) == nb
    E_ = np.array([tuple(e.vertices) for e in body.data.edges]+[(e.vertices[0]+nb, e.vertices[1]+nb) for e in braid.data.edges]); deg = np.bincount(E_.ravel(), minlength=len(P))[:, None]
    for _ in range(7):   # seams between regions become soft
        B = np.zeros_like(A)
        for i, k in (E_.T, E_.T[::-1]): np.add.at(B, i, A[k])
        A = np.where(deg > 0, A*.4+B/np.maximum(deg, 1)*.6, A)
    A[A < .02] = 0; A /= A.sum(1, keepdims=True)
    # hands and elbows go where the old rest pose had them
    old = {'l': ((.225, 0, 1.46), (.36, .03, 1.22), (.45, -.13, .98)), 'r': ((-.225, 0, 1.46), (-.35, .03, 1.23), (-.42, -.2, 1.02))}; j = {}; Q = np.zeros_like(P); done = np.zeros(len(P))
    for q, sd in (('l', 1), ('r', -1)):
        sh, el, wr = (np.array(J[k])*(sd, 1, 1) for k in ('upperarm', 'lowerarm', 'hand')); s0, e0, h0 = map(np.array, old[q])
        R1, R2 = turn(el-sh, e0-s0), turn(wr-el, h0-e0); el2 = sh+R1@(el-sh); wr2 = el2+R2@(wr-el); H = R2; G = P
        if q == 'r':
            h = A[:, names.index('hand_r')] > .6; C = P[h]; f = unit(np.array((-.478, -.145, -.092))-wr); n = np.linalg.svd(C-C.mean(0), full_matrices=False)[2][2]; n = n if n@(.7, .7, 0) > 0 else -n; n = unit(n-f*(n@f))
            src = np.stack((f, n, np.cross(f, n)), 1); tf = unit(np.array((-.12, -1, -.12))); tn = unit(np.array((1, 0, 0))-tf*tf[0]); H = np.stack((tf, tn, np.cross(tf, tn)), 1)@src.T
            # fingers wrap around the staff
            c = (P-wr)@src; t0, r = .095, .058; g = h & (c[:, 0] > t0-.02); fit = np.polyfit(c[g, 0], c[g, 1], 2); base = np.polyval(fit, t0); t = np.maximum(c[:, 0]-t0, 0); m = np.clip(c[:, 1]-np.polyval(fit, c[:, 0]), -.03, .022); th = t/r
            c = np.where((t > 0)[:, None], np.stack((t0+(r-m)*np.sin(th), base+r-(r-m)*np.cos(th), c[:, 2]), 1), c); G = np.where(h[:, None], wr+c@src.T, P); j['weapon'] = wr2+H@(src@np.array((t0, base+r, 0)))
            print('GRIP', j['weapon'].round(3), 'palm', n.round(2), 'reach', round(float(t[h].max()), 3), 'fingers', int(g.sum()))
        for bn, R_, a, b_ in (('upperarm_', R1, sh, sh), ('lowerarm_', R2, el, el2), ('hand_', H, wr, wr2)): w = A[:, names.index(bn+q)]; Q += w[:, None]*((G-a)@R_.T+b_); done += w; j[bn+q] = b_
    Q += (1-done)[:, None]*P
    for sd, q in ((1, 'l'), (-1, 'r')): j.update({'thigh_'+q: (sd*.075, -.035, .01), 'calf_'+q: (sd*.192, -.04, -.448), 'foot_'+q: (sd*.23, -.02, -.825)})
    j.update(pelvis=(0, -.03, .08), spine_01=(0, -.03, .21), spine_02=(0, -.03, .36), head=(0, -.03, .64), cape_01=(0, .07, .47), cape_02=(0, .1, .1), cape_03=(0, .15, -.28))
    up = lambda p: (np.asarray(p, float)-(0, 0, FLOOR))*K
    Q = up(Q); j = {k: V(up(p)) for k, p in j.items()}
    for o, a, b_ in ((body, 0, nb), (braid, nb, len(P))):
        me = o.data; me.vertices.foreach_set('co', Q[a:b_].ravel()); me.uv_layers[0].name = 'src'; me.uv_layers.new(name='UVMap')
        mt = me.materials[0]; nt = mt.node_tree; tx = [x for x in nt.nodes if x.type == 'TEX_IMAGE']; uvn = nt.nodes.new('ShaderNodeUVMap'); uvn.uv_map = 'src'
        for x in tx: nt.links.new(uvn.outputs[0], x.inputs[0])
        next(x for x in nt.nodes if x.type == 'NORMAL_MAP').uv_map = 'src'
        bc = next(x for x in tx if x.outputs[0].links[0].to_socket.name == 'Base Color'); mt['out_node'], mt['out_sock'] = bc.name, bc.outputs[0].identifier; mt.name = 'src_'+o.name
        # surface classes for the detail maps, read from the painted colours
        w, h = bc.image.size; px = np.empty(w*h*4, np.float32); bc.image.pixels.foreach_get(px); px = px.reshape(h, w, 4); uv = np.empty(len(me.loops)*2); me.uv_layers['src'].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2)
        c = px[(uv[:, 1]*h).astype(int).clip(0, h-1), (uv[:, 0]*w).astype(int).clip(0, w-1), :3]; r, g, bl = c.T; vi = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', vi); X = P[a:b_][vi]; face = (X[:, 2] > .55) & (X[:, 1] < -.05) & (abs(X[:, 0]) < .1) & (X[:, 2] < .83)
        teal = np.minimum(g, bl) > r*1.12; plate_ = ((X[:, 2] > .3) & (X[:, 2] < .7) & (X[:, 1] < .06)) | (X[:, 2] < -.45)
        metal = ~face & (((r > .5) & (r-bl > .2) & (r > g*1.35)) | ((np.ptp(c, 1) < .07) & (g > .27) & plate_)); leather = ~teal & ~metal & ~face & (g < .33) & (r-bl > .035) & (o is body)
        k = np.zeros((len(c), 4), np.float32); k[:, 3] = 1; k[teal, 0] = 1; k[leather, 1] = .8; k[metal, 2] = .65
        for nm, d in (('Mask', k), ('Col', np.c_[c, np.ones(len(c))])): me.color_attributes.new(nm, 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', np.asarray(d, np.float32).ravel())
        for i, nme in enumerate(names):
            vg = o.vertex_groups.new(name=nme); wv = A[a:b_, i]
            for vv in np.nonzero(wv)[0]: vg.add([int(vv)], float(wv[vv]), 'REPLACE')
    gi = parts.vertex_groups['weapon'].index   # staff into the hand
    for v in parts.data.vertices:
        if any(g.group == gi for g in v.groups): v.co += V((j['weapon'].x, j['weapon'].y, 0))
    while parts.data.uv_layers: parts.data.uv_layers.remove(parts.data.uv_layers[0])
    parts.data.uv_layers.new(name='UVMap')
    own = len(parts.data.polygons)
    for x in bpy.data.objects: x.select_set(x in (parts, body, braid))
    bpy.context.view_layer.objects.active = parts; bpy.ops.object.join(); o = parts; o.name = o.data.name = 'SM_Gromnitsa'; l = o.data.uv_layers['UVMap']; o.data.uv_layers.active = l; l.active_render = True
    unwrap(o, own, lambda c: (c[:, 2] > 1.68) & (c[:, 2] < 1.93) & (abs(c[:, 0]) < .1) & (c[:, 1] < -.08))
    RIG[o.name] = (j, 1, 0); print('SCULPT', len(o.data.polygons), 'faces', [m.name for m in o.data.materials], [round(q, 2) for q in o.dimensions]); return o

# ---------------- everyone else: joints are marked on the front picture (pixels of 1024 x 1536) ----------------
def P_(sh, el, wr, tip, hip, knee, ankle, spine, H, cx=512, left=None, **k):
    """right side of the figure is on the left of the picture; left: own marks for the other arm. spine: pelvis, spine_01, spine_02, neck"""
    return dict(sh=sh, el=el, wr=wr, tip=tip, hip=hip, knee=knee, ankle=ankle, spine=spine, H=H, cx=cx, left=left, **k)
POSE = dict(
 Captain=P_((305, 480), (170, 655), (90, 785), (60, 950), (425, 880), (365, 1110), (320, 1390), (800, 700, 590, 370), 2.2, cape=1310, r=(.1, .11), leg=.12, beard=(530, 125), plume=185, tail=(.25, 1.05, .62), back=.4, grey='metal', hem=1000),
 Hunter=P_((320, 440), (198, 595), (113, 778), (95, 915), (430, 900), (365, 1130), (350, 1400), (760, 640, 520, 300), 2.0, cx=515, left=((705, 440), (832, 595), (912, 778), (945, 915)), cape=1290, r=(.085, .085), leg=.1, beard=(330, 80), hem=1030, leaf=True),
 Lovchiy=P_((336, 400), (216, 555), (165, 715), (112, 880), (430, 900), (360, 1120), (345, 1400), (780, 660, 530, 290), 2.1, cx=514, left=((694, 400), (822, 555), (875, 715), (912, 880)), cape=1240, r=(.09, .075), leg=.1, hem=1010),
 Lekar=P_((304, 400), (208, 545), (120, 705), (80, 895), (430, 1000), (350, 1230), (310, 1410), (780, 660, 520, 215), 1.9, r=(.1, .085), leg=.1, hem=1240, grey='metal'),
 Rubaka=P_((352, 352), (264, 504), (160, 696), (112, 848), (445, 830), (370, 1100), (320, 1370), (740, 620, 480, 255), 2.1, cx=515, left=((674, 352), (772, 504), (878, 696), (925, 848)), r=(.075, .075), leg=.15, hem=1120, plume=60),
 Top=P_((352, 368), (256, 576), (168, 752), (118, 912), (450, 900), (410, 1180), (345, 1430), (780, 670, 530, 290), 2.14, r=(.095, .1), leg=.07, hem=1410, cape=1380, hat=(262, 130, 390)),
 Valun=P_((256, 464), (192, 632), (130, 800), (90, 1060), (376, 856), (360, 1064), (320, 1240), (790, 720, 600, 420), 2.45, r=(.16, .15), leg=.17, stiff=True, beard=(560, 100), grey='stone', glow='ffa820', inner=((464, 180), (632, 192), (800, 226), (1000, 262)), headr=110, headtop=300, leaf=True),
 Nochnitsa=P_((368, 416), (280, 544), (190, 660), (120, 840), (440, 830), (380, 1090), (335, 1390), (700, 590, 480, 265), 2.11, cape=1240, r=(.065, .085), leg=.095, hem=870),
 Travnitsa=P_((320, 464), (224, 624), (136, 728), (72, 896), (440, 900), (405, 1150), (350, 1400), (760, 640, 520, 295), 1.73, r=(.11, .11), leg=.07, hem=1340, leaf=True),
 Creep=P_((264, 760), (192, 830), (125, 905), (48, 980), None, None, (330, 1270), (1000, 900, 790, 700), 1.17, r=(.09, .1), leg=.1, hem=1240, cape=1230, hat=(330, 0, 0), headr=999, glow='ffe628', stretch=1.75),
 Golem=P_((216, 408), (184, 608), (115, 800), (110, 1000), (410, 840), (352, 1040), (336, 1270), (770, 690, 560, 440), 2.35, r=(.16, .15), leg=.17, stiff=True, grey='stone', glow='40e0c8', inner=((408, 198), (600, 212), (750, 278), (900, 256), (1060, 252)), headr=70, headtop=300, headfront=-.12),
 Boss=P_((184, 408), (136, 600), (115, 784), (110, 1060), (392, 860), (336, 1070), (304, 1300), (790, 700, 560, 440), 4.3, r=(.16, .15), leg=.17, stiff=True, grey='stone', glow='ff8a10', inner=((408, 228), (600, 268), (750, 276), (1060, 262)), headr=330, headtop=440, headfront=-.03))
POSE['Sprout'] = P_((285, 690), (180, 775), (115, 825), (40, 945), None, None, (300, 1240), (1080, 950, 820, 690), 1.35, r=(.07, .07), leg=.1, hem=1120, hat=(385, 0, 0), headr=999, glow='ffd820', leaf=True)
POSE['Gromnitsa'] = None
def glowing(o, c, hexa):
    """faces painted in the bright colour that should shine"""
    t = np.array([int(hexa[i:i+2], 16)/255 for i in (0, 2, 4)]); st = np.empty(len(o.data.polygons), np.int32); o.data.polygons.foreach_get('loop_start', st); f = (c[st]+c[st+1]+c[st+2])/3; hue = lambda q: (q-q.min(-1, keepdims=True))/(np.ptp(q, -1)[..., None]+1e-4); return (np.abs(hue(f)-hue(t)).max(1) < .3) & (np.ptp(f, 1) > .42) & (f.max(1) > .7)
def dist(P, a, b):
    ab = b-a; t = np.clip((P-a)@ab/(ab@ab), 0, 1); return np.linalg.norm((P-a-t[:, None]*ab)*(1, .8, 1), axis=1), t
def grip_of(W, h, r=.17):
    """handle of the old weapon at a hand: a point on it and its direction towards the business end; None when the hand is empty"""
    if not len(W): return None
    N = W[np.linalg.norm(W-h, axis=1) < r]
    if len(N) < 12: return None
    if np.ptp(W[:, 2]) > 1.3 and abs(np.median(N[:, 0])-np.median(W[W[:, 2] < h[2]][:, 0])) < .1: return np.array((*((N.min(0)+N.max(0))/2)[:2], h[2])), np.array((0, 0, 1.))   # a staff
    c = (N.min(0)+N.max(0))/2; ax = np.linalg.svd(N-N.mean(0), full_matrices=False)[2][0]; ax = ax if ax@(W.mean(0)-c) > 0 else -ax; ax = ax*np.sign(ax[2]) if abs(ax[2]) > .7 else ax; c = c+ax*((h-c)@ax); return c, ax
def person(name, make, sculpt=None):
    """make: the old procedural model, it gives the rest pose of the arms and the weapon"""
    o_ = POSE[sculpt or name]; old = make(); full = 'SM_'+name; oj, ok_, olo = RIG[full]; oj = {k: (np.array(v, float)-(0, 0, olo))*ok_ for k, v in oj.items()}
    parts = list(old['parts']); keep = [parts.index(p) for p in ('Weapon', 'Shield', 'Arrow', 'Left') if p in parts]
    bm = bmesh.new(); bm.from_mesh(old.data); g = bm.faces.layers.int['grp']; bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[g] not in keep], context='FACES'); bm.to_mesh(old.data); bm.free(); old.name = 'parts'
    with bpy.data.libraries.load(ART+f'/Sculpt/{sculpt or name}.blend') as (a, b): b.objects = [x for x in a.objects]
    body = b.objects[0]; bpy.context.scene.collection.objects.link(body); me = body.data; P = np.array([v.co for v in me.vertices]); lo, up = P.min(0), P.max(0); K_ = o_['H']/(up[2]-lo[2])
    P = (P-(0, 0, lo[2]))*K_; lo, up = P.min(0), P.max(0)     # metres from here on, feet at zero
    x0, y0, x1, y1 = json.load(open(ART+'/Sculpt/boxes.json'))[sculpt or name]
    X = lambda px: lo[0]+(px-x0)/(x1-x0)*(up[0]-lo[0]); Z = lambda py: up[2]-(py-y0)/(y1-y0)*(up[2]-lo[2]); cx = X(o_['cx']); u = o_['H']/1.9   # u: sizes given for a figure 1.9 high
    x, y, z = (P-(cx, 0, 0)).T; n = len(P); ax = abs(x); side = {'r': [o_[k] for k in ('sh', 'el', 'wr', 'tip')]}; side['l'] = o_['left'] or [(2*o_['cx']-a, b_) for a, b_ in side['r']]
    capez = o_.get('cape'); rest_y = float(np.median(y[(z > Z(o_['spine'][1])) & (z < Z(o_['spine'][3])) & (ax < .1*u)])); mid = lambda q, r: (lambda s_: (s_.min()+s_.max())/2 if len(s_) else rest_y)(y[(np.hypot(P[:, 0]-X(q[0]), z-Z(q[1])) < r) & (y < .16*u)])
    W, j, arms = {}, {}, {}
    def put(b_, w): W[b_] = W.get(b_, np.zeros(n))+w
    free = np.ones(n); isarm = np.zeros(n); R0, R1 = (q*u for q in o_['r'])
    for q in 'lr':
        A_ = [np.array((X(a), mid((a, b_), .05*u), Z(b_))) for a, b_ in side[q]]; A_[0][1] = (A_[1][1]+rest_y)/2; sh, el, wr, tip = A_; arms[q] = A_; m_ = (x > 0) if q == 'l' else (x < 0)
        d0, t0 = dist(P, sh, el); d1, t1 = dist(P, el, wr); d2, t2 = dist(P, wr, tip); L0, L1 = np.linalg.norm(el-sh), np.linalg.norm(wr-el); d = np.minimum(np.minimum(d0*R1/R0, d1), d2*.8); dv = (el-sh)/L0; s = np.where(d0 <= np.minimum(d1, d2), (P-sh)@dv, np.where(d1 <= d2, L0+t1*L1, L0+L1+t2*.1))
        a = step(R1+.035*u, R1, d)*step(-.02*u, .07*u, s)*m_
        if 'inner' in o_: kx = (up[0]-lo[0])/(x1-x0); a = a*(ax > np.interp(-z, [-Z(q_[0]) for q_ in o_['inner']], [q_[1]*kx for q_ in o_['inner']]))
        near = np.linalg.norm(P-sh, axis=1); pad = (a < .5)*m_*(near < .3*u)*(ax > abs(sh[0]-cx)-.03*u)*(z > sh[2]-.16*u)*(y < sh[1]+.13*u)*(z < Z(o_['spine'][3])+.05*u); a = np.where(pad > 0, .35, a)
        lo_, ha = step(L0-.045*u, L0+.045*u, s)*(pad == 0), step(L0+L1-.02*u, L0+L1+.02*u, s)
        put('upperarm_'+q, a*(1-lo_)); put('lowerarm_'+q, a*lo_*(1-ha)); put('hand_'+q, a*lo_*ha); free -= a; isarm = np.maximum(isarm, a); j.update({'upperarm_'+q: sh, 'lowerarm_'+q: el, 'hand_'+q: wr})
    zp, z1, z2, zn = (Z(v) for v in o_['spine']); legs = o_['knee'] is not None; zh = Z(o_.get('hem', 0) or o_['hip'][1]+60) if legs or 'hem' in o_ else 0
    # head, hat, beard
    hr = o_.get('headr', 150)*(up[0]-lo[0])/(x1-x0); hd = step(zn-.02*u, zn+.035*u, z)*(ax < hr*1.05)
    if 'headfront' in o_: hd = np.maximum(hd*(y < o_['headfront']*u), (z > Z(o_['headtop']))*(ax < hr)*(y < o_['headfront']*u))
    if 'beard' in o_: bz, bw = Z(o_['beard'][0]), o_['beard'][1]*(up[0]-lo[0])/(x1-x0); fr = float(np.percentile(y[(z > z2) & (z < zn) & (ax < bw)], 30)); hd = np.maximum(hd, step(bz, zn, z)*(ax < bw)*step(fr+.03*u, fr, y)*(z < zn+.05*u))
    hd = hd*(isarm < .3); hat = np.zeros(n)
    if 'hat' in o_: h0, hx, h1 = o_['hat']; k = (up[0]-lo[0])/(x1-x0); hat = np.maximum(step(Z(h0)-.02*u, Z(h0)+.02*u, z), (z > Z(h1))*(ax > hx*k)*(isarm < .3)*(z > zn-.1*u) if hx else 0)
    if 'tail' in o_: t_ = (y > o_['tail'][0]*u+np.maximum(0, o_['tail'][1]*u-z)*.12)*(z > o_['tail'][2]*u)*(ax < .22*u); put('plume', free*t_); free = free*(1-t_)
    if 'plume' in o_: put('plume', free*step(Z(o_['plume'])-.02*u, Z(o_['plume'])+.03*u, z)); free = free*(1-step(Z(o_['plume'])-.02*u, Z(o_['plume'])+.03*u, z)); j['plume'] = np.array((cx, rest_y, Z(o_['plume'])))
    put('head', free*hd*(1-hat)); 
    if 'hat' in o_: put('hat', free*hat); j['hat'] = np.array((cx, rest_y, Z(h0)))
    free = free*(1-np.maximum(hd, hat))
    # legs and the cape behind them
    q = 'r'; anks = np.array((X(o_['ankle'][0]), 0, Z(o_['ankle'][1]))); ly = -.02*u
    if legs: hp, kn = (np.array((X(a), 0, Z(b_))) for a, b_ in (o_['hip'], o_['knee'])); lx = np.interp(-z, (-hp[2], -kn[2], -anks[2]), (cx-hp[0], cx-kn[0], cx-anks[0])); 
    else: hp = np.array((anks[0], 0, zp)); kn = None; lx = np.full(n, cx-anks[0])
    d = np.hypot(ax-lx, (y-ly)*.8); lr = o_['leg']*u; cape = np.zeros(n)
    if capez:
        by = float(np.percentile(y[(z > zp) & (z < z2) & (ax < .09*u)], 88)); back = np.interp(z, (Z(capez), hp[2], z2, zn), (o_.get('capey', .05)*u, by*o_.get('back', .5), by*.66, by*.75)); cape = (y > back)*(z < zn-.03*u)*(z > Z(capez)-.03*u)*(isarm < .3)*1.; cape = np.where((z < hp[2]) & (d < lr) & (y < .06*u), 0, cape)
    leg = np.where(z < zh-.03*u, 1., (d < lr)*step(hp[2]+.02*u, hp[2]-.08*u, z))*(1-cape)*(free > 0)*(z < hp[2]+.02*u); an = step(anks[2]+.03*u, anks[2]-.03*u, z)
    if legs: ks = step(kn[2]+.045*u, kn[2]-.045*u, z)
    for q, m_ in (('l', x > 0), ('r', x < 0)):
        sg = 1 if q == 'l' else -1
        if legs: put('thigh_'+q, free*leg*(1-ks)*m_); put('calf_'+q, free*leg*ks*(1-an)*m_); put('foot_'+q, free*leg*an*m_); j.update({'thigh_'+q: np.array((cx+sg*(cx-hp[0]), ly, hp[2])), 'calf_'+q: np.array((cx+sg*(cx-kn[0]), ly, kn[2]))})
        else: put('foot_'+q, free*leg*m_)
        j['foot_'+q] = np.array((cx+sg*(cx-anks[0]), 0, anks[2]))
    free = free*(1-leg)
    def chain(knots, mask):
        zs = [-k[0] for k in knots]
        for i, (_, b_) in enumerate(knots): put(b_, mask*np.interp(-z, zs, [1. if i == k else 0. for k in range(len(knots))]))
    if capez:
        c0, c3 = zn-.1*u, Z(capez); zz = [c0, c0+(c3-c0)*.12, c0+(c3-c0)*.45, c0+(c3-c0)*.8]; names_ = ['spine_02', 'cape_01', 'cape_02', 'cape_03']; k = 4 if 'cape_03' in oj else 3 if 'cape_02' in oj else 0
        if k: chain(list(zip(zz[:k], names_[:k])), free*cape); free = free*(1-cape)
        for i in range(1, k): zc = c0+(c3-c0)*(0, .02, .36, .7)[i]; sel = (cape > 0) & (abs(z-zc) < .06*u); j[names_[i]] = np.array((cx, float(np.median(y[sel])) if sel.any() else .15*u, zc))
    sk = np.zeros(n)
    if legs: sk = .62*step(zp+.04*u, zh, z)*free*(not o_.get('stiff')); left = step(-.07*u, .07*u, x); put('thigh_l', sk*left); put('thigh_r', sk*(1-left))
    chain([((z2+zn)/2-.02*u if not o_.get('stiff') else z2, 'spine_02'), ((z1+z2)/2, 'spine_01'), ((zp+z1)/2, 'pelvis')], free-sk)
    j.update(pelvis=np.array((cx, rest_y*.5, zp)), spine_01=np.array((cx, rest_y*.5, z1)), spine_02=np.array((cx, rest_y*.5, z2)), head=np.array((cx, rest_y*.5, zn)))
    # cloth cut apart from what it was fused with, and hands from the hips
    cp = (cape > .5) if capez and k else np.zeros(n, bool); am = isarm > .5; low, lowa = z < zp, z < (arms['r'][1][2]+arms['l'][1][2])/2
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); two = lambda f, q_: len({bool(q_[v.index]) for v in f.verts}) == 2
    cut = [f for f in bm.faces if (two(f, cp) and all(low[v.index] for v in f.verts)) or (two(f, am) and all(lowa[v.index] for v in f.verts))]; bmesh.ops.delete(bm, geom=cut, context='FACES_ONLY'); seen = set()
    for f in list(bm.faces):
        if f in seen: continue
        st, isl = [f], {f}
        while st:
            for e in st.pop().edges:
                for h_ in e.link_faces:
                    if h_ not in isl: isl.add(h_); st.append(h_)
        seen |= isl
        if len(isl) < 200: [bm.faces.remove(h_) for h_ in isl]
    [bm.edges.remove(e) for e in list(bm.edges) if not e.link_faces]; bm.to_mesh(me); bm.free(); print('CUT', len(cut)); assert len(me.vertices) == n
    names = [k for k in W if W[k].max() > .01]; A = np.stack([W[k] for k in names], 1); E_ = np.empty(len(me.edges)*2, np.int32); me.edges.foreach_get('vertices', E_); E_ = E_.reshape(-1, 2); deg = np.bincount(E_.ravel(), minlength=n)[:, None]
    for _ in range(3 if o_.get('stiff') else 7):
        B = np.zeros_like(A)
        for i, k in (E_.T, E_.T[::-1]): np.add.at(B, i, A[k])
        A = np.where(deg > 0, A*.4+B/np.maximum(deg, 1)*.6, A)
    A[A < .02] = 0; A[A.sum(1) < .01, names.index('spine_02')] = 1; A /= A.sum(1, keepdims=True)
    # arms into the old rest pose, hands around the handles
    gn = [g_.name for g_ in old.vertex_groups]; OV = np.array([v.co for v in old.data.vertices]).reshape(-1, 3); OB = [gn[max(v.groups, key=lambda g_: g_.weight).group] for v in old.data.vertices]; hold = np.array([b_ in ('weapon', 'hand_l', 'hand_r') for b_ in OB], bool); Q = P.copy(); shift = {}
    if not o_.get('stiff'):
        Q = np.zeros_like(P); done = np.zeros(n)
        for q in 'lr':
            sh, el, wr, tip = arms[q]; s0, e0, h0 = oj['upperarm_'+q], oj['lowerarm_'+q], oj['hand_'+q]; F1, F2 = turn(el-sh, e0-s0), turn(wr-el, h0-e0); st_ = o_.get('stretch', 1); el2 = sh+F1@(el-sh)*st_; wr2 = el2+F2@(wr-el)*st_; H_ = F2; G = P; gp = grip_of(OV[hold], h0) if hold.any() else None
            if gp is not None:
                gc, v_ = gp; hv = A[:, names.index('hand_'+q)] > .6; C = P[hv]; f = unit(tip-wr); inn = np.array((1, 1, 0) if q == 'r' else (-1, 1, 0))/2**.5; nn = np.linalg.svd(C-C.mean(0), full_matrices=False)[2][2]; nn = nn if nn@inn > 0 else -nn; nn = unit(nn-f*(nn@f))
                sg = 1 if q == 'r' else -1; src = np.stack((f, nn, np.cross(f, nn)*sg), 1); fw = unit(h0-e0); tf = unit(fw-v_*(fw@v_)); tn = np.cross(v_, tf)*sg; H_ = np.stack((tf, tn, np.cross(tf, tn)*sg), 1)@src.T
                c = (P-wr)@src; L = np.linalg.norm(tip-wr); t0, r = L*.44, .058*u*(L/(.23*u))**.5; g_ = hv & (c[:, 0] > t0-.02*u); fit = np.polyfit(c[g_, 0], c[g_, 1], 2); base = np.polyval(fit, t0); t = np.maximum(c[:, 0]-t0, 0); m = np.clip(c[:, 1]-np.polyval(fit, c[:, 0]), -.03*u, .022*u); th = t/r
                c = np.where((t > 0)[:, None], np.stack((t0+(r-m)*np.sin(th), base+r-(r-m)*np.cos(th), c[:, 2]), 1), c); G = np.where(hv[:, None], wr+c@src.T, P); shift[q] = wr2+H_@(src@np.array((t0, base+r, 0)))-gc; print('GRIP', name, q, shift[q].round(2), 'handle', v_.round(2))
            for bn, F_, a, b_ in (('upperarm_', F1, sh, sh), ('lowerarm_', F2, el, el2), ('hand_', H_, wr, wr2)): w = A[:, names.index(bn+q)]; ax_ = {'upperarm_': unit(el-sh), 'lowerarm_': unit(wr-el)}.get(bn); G_ = G-a if ax_ is None else (G-a)+((G-a)@ax_)[:, None]*ax_*(st_-1); Q += w[:, None]*(G_@F_.T+b_); done += w; j[bn+q] = b_
            shift.setdefault('hand_'+q, wr2-h0)
        Q += (1-done)[:, None]*P
    # surface classes, glow
    me.vertices.foreach_set('co', Q.ravel()); from fxparts import dress, texels; c = texels(body, dress(body, name)); r_, g_, b_ = c.T; tl = np.minimum(g_, b_) > r_*1.12; grey = np.ptp(c, 1) < .075; le = (r_ > g_) & (g_ > b_) & (g_ < .33) & (r_-b_ > .035); k = np.zeros((len(c), 4), np.float32); k[:, 3] = 1; k[le, 1] = .8; k[tl, :2] = (1, 0)
    if o_.get('grey') == 'stone': k[grey, 0] = .7; k[grey, 1] = .7
    if o_.get('grey') == 'metal': k[grey & (c.mean(1) > .2) & (c.mean(1) < .72)] = (0, 0, .6, 1)
    for nm, dd in (('Mask', k), ('Col', np.c_[c, np.ones(len(c))])): me.color_attributes.new(nm, 'FLOAT_COLOR', 'CORNER').data.foreach_set('color', np.asarray(dd, np.float32).ravel())
    gl = glowing(body, c, o_['glow']) if 'glow' in o_ else np.zeros(len(me.polygons), bool)
    for i, nme in enumerate(names):
        vg = body.vertex_groups.new(name=nme); wv = A[:, i]
        for vv in np.nonzero(wv)[0]: vg.add([int(vv)], float(wv[vv]), 'REPLACE')
    # weapon follows the hand that holds it; a staff keeps standing on the ground
    far = np.array({'Creep_Sword': (.02, -.13, -.13), 'Creep_Shield': (0, -.1, 0)}.get(name, (0, 0, 0))); shift = {k: v+(far if k in 'lr' else 0) for k, v in shift.items()}   # clear of the hood
    main = 'r' if 'r' in shift else 'l' if 'l' in shift else None; mv_ = lambda v: np.array((v[0], v[1], 0)) if len(OV) and np.ptp(OV[[b_ == 'weapon' for b_ in OB]][:, 2] if 'weapon' in OB else [0]) > 1.3 and name not in ('Hunter',) else v
    for v, b_ in zip(old.data.vertices, OB):
        q = b_[-1] if b_.startswith('hand') else 'l' if b_ == 'shield' else main; s_ = shift.get(q) if q in shift else shift.get('hand_'+(q or 'r'), np.zeros(3)); v.co += V(mv_(s_) if b_ == 'weapon' else s_)
    for b_ in ('weapon', 'shield', 'string', 'arrow', 'flag'):
        if b_ in oj: q = 'l' if b_ == 'shield' else main; s_ = shift.get(q) if q in shift else shift.get('hand_'+(q or 'r'), np.zeros(3)); j[b_] = oj[b_]+(mv_(s_) if b_ == 'weapon' else s_)
    if o_.get('stiff') and 'weapon' in oj: j['weapon'] = j['hand_r']
    while old.data.uv_layers: old.data.uv_layers.remove(old.data.uv_layers[0])
    old.data.uv_layers.new(name='UVMap'); own = len(old.data.polygons)
    for x_ in bpy.data.objects: x_.select_set(x_ in (old, body))
    bpy.context.view_layer.objects.active = old; bpy.ops.object.join(); o = old; o.name = o.data.name = full; l = o.data.uv_layers['UVMap']; o.data.uv_layers.active = l; l.active_render = True
    if gl.any(): mi = np.empty(len(o.data.polygons), np.int32); o.data.polygons.foreach_get('material_index', mi); o['glowfaces'] = (np.nonzero(gl)[0]+own).tolist(); print('GLOW', int(gl.sum()))
    fz = Z(o_['spine'][3]); unwrap(o, own, lambda c_: (c_[:, 2] > fz) & (c_[:, 2] < fz+.34*u) & (abs(c_[:, 0]-cx) < .11*u) & (c_[:, 1] < rest_y-.02*u) if not o_.get('stiff') else np.zeros(len(c_), bool))
    miss = {k for k in oj if k not in j}; assert not miss, miss
    RIG[full] = ({k: V(v)/ok_ for k, v in j.items() if k in oj}, ok_, 0)   # the animations speak in the units of the old model
    print('SCULPT', name, len(o.data.polygons), [round(q_, 2) for q_ in o.dimensions]); return o
