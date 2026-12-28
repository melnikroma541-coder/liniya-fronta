"""Shared modelling helpers. Units: metres, Z up, models face -Y."""
import bpy, bmesh, math, random, os
from math import sin, cos, pi, radians
from mathutils import Vector as V, Matrix, noise
from mathutils.bvhtree import BVHTree

ART = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MATS = ['Paint', 'Metal', 'Glow']

def hexc(h):
    f = lambda c: c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4
    return V([f(int(h[i:i+2], 16)/255) for i in (0, 2, 4)])
def mix(a, b, t): return a.lerp(b, max(0, min(1, t)))
def lerp(a, b, t): return a+(b-a)*t
def T(x=0, y=0, z=0): return Matrix.Translation((x, y, z))
def R(ax, deg): return Matrix.Rotation(radians(deg), 4, ax)
def S(x, y=None, z=None):
    return Matrix.Diagonal((x, x if y is None else y, x if z is None else z, 1))

STEEL, DARK, GOLD = hexc('727785'), hexc('4a4e5c'), hexc('b08a45')
TEAL, STONE, BONE = hexc('155f5a'), hexc('a3948a'), hexc('dcc8a0')
LEATHER, BARK, ROCK = hexc('573726'), hexc('74452c'), hexc('686b76')
MOSS, CYAN, IVORY = hexc('6f8c1a'), hexc('19d8ee'), hexc('efe3cb')

RIG = {}  # name -> (joints in modelling units, scale, floor)

def kind_of(c, mat):
    """surface class for the detail textures: metal, cloth, leather/wood, stone/bone, or plain skin/leaf"""
    if mat != 'Paint': return 'metal' if mat == 'Metal' else 'plain'
    r, g, b = c; lum = r*.3+g*.6+b*.1; sat = (max(c)-min(c))/max(max(c), 1e-5)
    if sat < .5 and lum > .02: return 'stone'
    if g > r*1.2: return 'cloth'
    if r > g > b and lum < .16: return 'leather'
    return 'plain'
KIND = {'metal': (0, 0, 1), 'cloth': (1, 0, 0), 'leather': (0, 1, 0), 'stone': (1, 1, 0), 'plain': (0, 0, 0)}   # RGB of the mask texture

class Model:
    def __init__(s, name, height=None):
        s.name, s.height, s.groups, s.names = name, height, bmesh.new(), []
        s.col = s.groups.loops.layers.float_color.new('Col'); s.groups.loops.layers.float_color.new('Mask')
        s.gid = s.groups.faces.layers.int.new('grp')
        s.seg = 1   # bevel segments: 2 gives rounder edges
        s.b, s.bones, s.j = None, [], {}  # current bone (name or f(co)->weights), bone names, joints
    def add(s, bm, color, mat='Paint', bevel=.012, edge=.22, xf=None, grad=(.78, 1.1), smooth=False, jit=.05, grp='Body', ang=22, b=None, kind=None):
        """color: Vector or f(face)->Vector. edge: how much bevels are lightened."""
        if grp not in s.names: s.names.append(grp)
        if xf is not None: bm.transform(xf)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.normal_update()
        mark = bm.faces.layers.int.new('bev')
        if bevel:
            es = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > radians(ang)]
            if es:
                for f in bmesh.ops.bevel(bm, geom=es, offset=bevel, offset_type='OFFSET', segments=s.seg, profile=.5, affect='EDGES', clamp_overlap=True)['faces']:
                    f[mark] = 1
        bm.normal_update()
        msk = bm.loops.layers.float_color.new('Mask'); col, gid = bm.loops.layers.float_color.new('Col'), bm.faces.layers.int.new('grp')
        zs = [v.co.z for v in bm.verts]; lo, hi = min(zs), max(zs)
        warm = V((1, .86, .66))
        for f in bm.faces:
            c = color(f) if callable(color) else color
            kd = kind or kind_of(c, mat); c = c*(1+random.uniform(-jit, jit)*(1 if kd == 'stone' else .25))
            if mat != 'Glow': g_ = c.x*.3+c.y*.6+c.z*.1; c = mix(V((g_, g_, g_)), c, .84)*.93
            if f[mark]: c = mix(c*1.04, warm, edge*(.08 if kd == 'metal' else .02))   # real wear comes from the material, broken up by noise
            f.material_index, f.smooth, f[gid] = MATS.index(mat), smooth, s.names.index(grp)
            for l in f.loops:
                k = lerp(grad[0], grad[1], (l.vert.co.z-lo)/max(hi-lo, 1e-6))
                l[col] = (*[min(1, max(0, x*k)) for x in c], 1); l[msk] = (*KIND[kd], 1)
        b = b or s.b
        if b:
            dl = bm.verts.layers.deform.verify()
            for v in bm.verts:
                for n, w in (b(v.co) if callable(b) else {b: 1}).items():
                    if w > .004:
                        if n not in s.bones: s.bones.append(n)
                        v[dl][s.bones.index(n)] = w
        me = bpy.data.meshes.new('t'); bm.to_mesh(me); bm.free()
        s.groups.from_mesh(me); bpy.data.meshes.remove(me)
    def finish(s):
        bm = s.groups
        zs = [v.co.z for v in bm.verts]; lo = min(zs)
        k = s.height/(max(zs)-lo) if s.height else 1
        for v in bm.verts: v.co = (v.co-V((0, 0, lo)))*k
        me = bpy.data.meshes.new(s.name); bm.to_mesh(me); bm.free()
        for m in MATS: me.materials.append(material(m))
        o = bpy.data.objects.new(s.name, me); bpy.context.scene.collection.objects.link(o)
        # rounded look: smooth shading, bevels carry the highlight
        me.polygons.foreach_set('use_smooth', [True]*len(me.polygons)); me.set_sharp_from_angle(angle=radians(52))
        w = o.modifiers.new('wn', 'WEIGHTED_NORMAL'); w.keep_sharp = True; w.weight = 80
        for x in bpy.data.objects: x.select_set(False)
        bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.modifier_apply(modifier='wn')
        o['parts'] = s.names
        for n in s.bones: o.vertex_groups.new(name=n)
        RIG[s.name] = (s.j, k, lo)
        me.calc_loop_triangles(); print('MODEL', s.name, 'tris', len(me.loop_triangles), 'size', [round(x, 2) for x in o.dimensions])
        return o

def material(kind):
    """vertex colour plus what makes a surface look used: creases, fading, worn edges, scratches, patina, dirt. Also builds a height for the normal bake"""
    m = bpy.data.materials.get('src_'+kind)
    if m: return m
    m = bpy.data.materials.new('src_'+kind); m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    p = next(x for x in n if x.type == 'BSDF_PRINCIPLED')
    a = n.new('ShaderNodeVertexColor'); a.layer_name = 'Col'; out = a.outputs['Color']
    if kind != 'Glow':
        def put(sock, v):
            if hasattr(v, 'links') or hasattr(v, 'is_linked'): l.new(v, sock)
            else: sock.default_value = v
        def op(o, *v):
            q = n.new('ShaderNodeMath'); q.operation = o
            for s, x in zip(q.inputs, v): put(s, x)
            return q.outputs[0]
        mul, add, sub = (lambda *v: op('MULTIPLY', *v)), (lambda *v: op('ADD', *v)), (lambda *v: op('SUBTRACT', *v))
        def rng(x, a0, a1, b0=0, b1=1):
            if a0 > a1: a0, a1, b0, b1 = a1, a0, b1, b0   # the node does not take a falling range
            q = n.new('ShaderNodeMapRange'); q.interpolation_type = 'SMOOTHSTEP'
            for s, v in zip(q.inputs, (x, a0, a1, b0, b1)): put(s, v)
            return q.outputs[0]
        def blend(f, c0, c1, how='MIX'):
            q = n.new('ShaderNodeMix'); q.data_type = 'RGBA'; q.blend_type = how; put(q.inputs[0], f); put(q.inputs[6], c0); put(q.inputs[7], c1); return q.outputs[2]
        geo = n.new('ShaderNodeNewGeometry'); pos = n.new('ShaderNodeTexCoord').outputs['Object']
        def nz(scale, detail=4, rough=.55, stretch=(1, 1, 1), dist=0):
            v = n.new('ShaderNodeVectorMath'); v.operation = 'MULTIPLY'; l.new(pos, v.inputs[0]); v.inputs[1].default_value = stretch
            q = n.new('ShaderNodeTexNoise'); l.new(v.outputs[0], q.inputs['Vector'])
            for k, x in (('Scale', scale), ('Detail', detail), ('Roughness', rough), ('Distortion', dist)): q.inputs[k].default_value = x
            return q.outputs[0]
        def crack(scale):
            q = n.new('ShaderNodeTexVoronoi'); q.feature = 'DISTANCE_TO_EDGE'; q.inputs['Scale'].default_value = scale
            w = n.new('ShaderNodeVectorMath'); w.operation = 'ADD'; l.new(pos, w.inputs[0]); s = n.new('ShaderNodeVectorMath'); s.operation = 'SCALE'; s.inputs['Scale'].default_value = .06; t = n.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = 9; l.new(pos, t.inputs['Vector']); l.new(t.outputs[1], s.inputs[0]); l.new(s.outputs[0], w.inputs[1]); l.new(w.outputs[0], q.inputs['Vector']); return q.outputs['Distance']
        k = n.new('ShaderNodeVertexColor'); k.layer_name = 'Mask'; sp = n.new('ShaderNodeSeparateColor'); l.new(k.outputs['Color'], sp.inputs[0])
        stone = op('MINIMUM', sp.outputs[0], sp.outputs[1]); cloth = sub(sp.outputs[0], stone); hide = sub(sp.outputs[1], stone); metal = sp.outputs[2]
        plain = sub(1, op('MINIMUM', 1, add(add(sp.outputs[0], sp.outputs[1]), metal)))
        # how close a sharp edge is: the bevelled normal leaves the true one
        bv = n.new('ShaderNodeBevel'); bv.samples = 8; bv.inputs['Radius'].default_value = .014; dt = n.new('ShaderNodeVectorMath'); dt.operation = 'DOT_PRODUCT'; l.new(bv.outputs[0], dt.inputs[0]); l.new(geo.outputs['True Normal'], dt.inputs[1]); edge = rng(dt.outputs['Value'], .995, .9)
        ao = n.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .22; ao.samples = 12; cav = rng(ao.outputs['AO'], .35, .95, 1, 0)
        big, mid, fine = nz(3.2, 3), nz(13, 5, .6), nz(60, 6, .7)
        fold = nz(7, 2, .4, (1.7, 1.7, .32), .8); streak = nz(26, 4, .6, (1.6, 1.6, .16)); scr = nz(48, 3, .5, (.16, 1.3, 1.1), .3); scr2 = nz(52, 3, .5, (1.3, .9, .14), .4); cr, cr2 = crack(17), crack(42); val = n.new('ShaderNodeSeparateColor'); val.mode = 'HSV'; l.new(out, val.inputs[0]); lit = rng(val.outputs[2], .12, .4)
        worn = mul(edge, rng(mid, .42, .62)); soot = mul(cav, rng(mid, .25, .7, .55, 1))
        scratch = op('MAXIMUM', rng(scr, .66, .71), rng(scr2, .67, .72))
        hsv = lambda c, s, v: (lambda q: (put(q.inputs['Color'], c), put(q.inputs['Saturation'], s), put(q.inputs['Value'], v), q.outputs[0])[3])(n.new('ShaderNodeHueSaturation'))
        c = hsv(out, .97, 1.22)
        c = blend(mul(cloth, rng(fold, .36, .66, .55, 0)), c, hsv(c, 1.05, .42)); c = blend(mul(cloth, rng(streak, .5, .74, 0, .5)), c, hsv(c, .6, 1.6)); c = blend(mul(cloth, mul(worn, .6)), c, hsv(c, .45, 1.9))
        c = blend(mul(hide, mul(rng(cr2, .0, .07, .5, 0), rng(mid, .4, .65))), c, hsv(c, 1, .5)); c = blend(mul(hide, rng(mid, .45, .75, 0, .55)), c, hsv(c, .8, 1.7)); c = blend(mul(hide, mul(worn, .8)), c, hsv(c, .6, 2.3))
        c = blend(mul(metal, .4), c, hsv(c, .95, .6)); c = blend(mul(metal, rng(big, .45, .7, 0, .5)), c, hsv(c, .8, .5)); c = blend(mul(metal, mul(rng(mid, .56, .68), mul(add(cav, .25), .8))), c, (.075, .034, .014, 1)); c = blend(mul(metal, mul(scratch, .55)), c, hsv(c, .6, 2.2)); c = blend(mul(metal, worn), c, hsv(c, .55, 2.9))
        c = blend(mul(mul(plain, lit), rng(big, .42, .68, 0, .3)), c, (.42, .12, .07, 1), 'SOFT_LIGHT'); c = blend(mul(plain, rng(mid, .4, .7, 0, .22)), c, hsv(c, 1.1, .7))
        c = blend(mul(stone, mul(rng(cr, .0, .04, .34, 0), rng(big, .48, .62))), c, hsv(c, 1, .5)); c = blend(mul(stone, rng(mid, .4, .72, 0, .45)), c, hsv(c, .9, .55)); c = blend(mul(stone, mul(worn, .6)), c, hsv(c, .8, 1.6))
        c = blend(mul(soot, sub(.62, mul(plain, .3))), c, hsv(c, .9, .22))
        z = n.new('ShaderNodeSeparateXYZ'); l.new(pos, z.inputs[0]); mud = mul(rng(add(z.outputs[2], mul(mid, .34)), .4, .12), .5); c = blend(mud, c, (.052, .036, .022, 1))
        sc = n.new('ShaderNodeVectorMath'); sc.operation = 'SCALE'; l.new(c, sc.inputs[0]); l.new(rng(fine, .25, .75, .84, 1.16), sc.inputs['Scale']); out = sc.outputs[0]
        # heights in metres
        hgt = mul(cloth, add(mul(fold, .034), mul(streak, .004)))
        hgt = add(hgt, mul(hide, add(mul(rng(cr2, 0, .08, -.0022, 0), rng(mid, .4, .65)), add(mul(mid, .008), mul(fine, .0012)))))
        hgt = add(hgt, mul(metal, sub(mul(mid, .006), add(mul(scratch, .0012), mul(worn, .0025)))))
        hgt = add(hgt, mul(stone, add(rng(cr, 0, .05, -.006, 0), mul(mid, .014)))); hgt = add(hgt, mul(plain, add(mul(mid, .0035), mul(fine, .0007))))
        bp = n.new('ShaderNodeBump'); bp.inputs['Distance'].default_value = 1; l.new(hgt, bp.inputs['Height']); l.new(bv.outputs[0], bp.inputs['Normal']); l.new(bp.outputs[0], p.inputs['Normal'])
    m['out_node'] = out.node.name; m['out_sock'] = out.identifier
    l.new(out, p.inputs['Base Color'])
    setup(p, kind)
    if kind == 'Glow': l.new(out, p.inputs['Emission Color'])
    return m
def setup(p, kind):
    p.inputs['Roughness'].default_value = {'Paint': .85, 'Metal': .45, 'Glow': .3}[kind]
    p.inputs['Metallic'].default_value = .35 if kind == 'Metal' else 0
    p.inputs['Emission Strength'].default_value = .75 if kind == 'Glow' else 0

# ---------- shapes (each returns a closed bmesh) ----------
def loft(rings):
    bm = bmesh.new(); vs = [[bm.verts.new(p) for p in r] for r in rings]; n = len(rings[0])
    for a, b in zip(vs, vs[1:]):
        for i in range(n): bm.faces.new((a[i], a[(i+1) % n], b[(i+1) % n], b[i]))
    bm.faces.new(vs[0][::-1]); bm.faces.new(vs[-1])
    return bm
def ring(c, rx, ry, n=10, pw=2, ph=0):
    out = []
    for i in range(n):
        a = ph+2*pi*i/n; x, y = cos(a), sin(a); e = 2/pw
        out.append(V(c)+V((math.copysign(abs(x)**e, x)*rx, math.copysign(abs(y)**e, y)*ry, 0)))
    return out
def body(st, n=10, pw=2.4, ph=None):
    """st: (z, rx, ry[, y offset[, x offset]])"""
    ph = pi/n if ph is None else ph
    return loft([ring((s[4] if len(s) > 4 else 0, s[3] if len(s) > 3 else 0, s[0]), s[1], s[2], n, pw, ph) for s in st])
def frame(p0, p1):
    z = (V(p1)-V(p0)).normalized(); ref = V((0, 1, 0)) if abs(z.y) < .9 else V((0, 0, 1))
    x = ref.cross(z).normalized(); y = z.cross(x)
    m = Matrix((x, y, z)).transposed().to_4x4(); m.translation = V(p0); return m
def limb(p0, p1, st, n=8, pw=2.3):
    """st: (t 0..1, rx, ry)"""
    L = (V(p1)-V(p0)).length; bm = body([(t*L, a, b) for t, a, b in st], n, pw); bm.transform(frame(p0, p1)); return bm
def lathe(prof, n=16, ph=None):
    ph = pi/n if ph is None else ph
    return loft([ring((0, 0, z), max(r, .001), max(r, .001), n, 2, ph) for r, z in prof])
def hoop(prof, n=24, a0=0, a1=2*pi):
    """closed profile [(r,z)] revolved"""
    bm = bmesh.new(); full = abs(a1-a0-2*pi) < 1e-5; m = n if full else n+1
    vs = [[bm.verts.new((r*cos(a0+(a1-a0)*i/n), r*sin(a0+(a1-a0)*i/n), z)) for r, z in prof] for i in range(m)]; k = len(prof)
    for i in range(n):
        a, b = vs[i], vs[(i+1) % m]
        for j in range(k): bm.faces.new((a[j], a[(j+1) % k], b[(j+1) % k], b[j]))
    if not full: bm.faces.new(vs[0]); bm.faces.new(vs[-1])
    return bm
def block(r0, r1, z0, z1, a, w, t0=0, t1=0, n=2):
    """curved stone block centred on angle a (deg), width w (deg); t = radius shift at top"""
    return hoop([(r0, z0), (r1, z0), (r1+t1, z1), (r0+t0, z1)], n, radians(a-w/2), radians(a+w/2))
def box(x, y, z, top=1, topy=None):
    ty = top if topy is None else topy
    return loft([[V((sx*x/2*k, sy*y/2*q, h)) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for h, k, q in ((-z/2, 1, 1), (z/2, top, ty))])
def hull(pts):
    bm = bmesh.new()
    for p in pts: bm.verts.new(p)
    r = bmesh.ops.convex_hull(bm, input=bm.verts)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bmesh.ops.dissolve_limit(bm, angle_limit=radians(4), verts=bm.verts, edges=bm.edges)
    return bm
def rock(rng, sx, sy, sz, n=22, flat=.12):
    pts = []
    for i in range(n):
        z = 1-2*(i+.5)/n; a = i*2.39996+rng.uniform(-.4, .4); r = math.sqrt(1-z*z); k = rng.uniform(.85, 1.1)
        pts.append(V((r*cos(a)*k*sx, r*sin(a)*k*sy, max(z*k, -flat)*sz)))
    return hull(pts)
def ball(sx, sy=None, sz=None, sub=2):
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1); bm.transform(S(sx, sy or sx, sz or sx)); return bm
def spline(pts, n):
    P = [V(p) for p in pts]; P = [P[0]*2-P[1]]+P+[P[-1]*2-P[-2]]; out = []; m = len(P)-3
    for i in range(n+1):
        t = i/n*m; k = min(int(t), m-1); t -= k; a, b, c, d = P[k:k+4]
        out.append(.5*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return out
def tube(pts, rad, n=6, seg=None, flat=1, up=(0, 0, 1), ph=0):
    """swept tube; rad list is interpolated; flat squashes along the 'up' side"""
    seg = seg or (len(pts)-1)*2; P = spline(pts, seg); rs = []
    for i, p in enumerate(P):
        t = (P[min(i+1, seg)]-P[max(i-1, 0)]).normalized()
        if i == 0:
            u = V(up)-t*V(up).dot(t)
            if u.length < .05: u = V((0, 1, 0))-t*t.y
        else: u = u-t*u.dot(t)
        u.normalize(); w = t.cross(u); f = i/seg*(len(rad)-1); k = min(int(f), len(rad)-2); r = lerp(rad[k], rad[k+1], f-k)
        rs.append([p+w*cos(ph+2*pi*j/n)*r+u*sin(ph+2*pi*j/n)*r*flat for j in range(n)])
    return loft(rs)
def mirror(half):
    """half outline bottom->top with x>=0, first/last on axis"""
    return list(half)+[(-x, z) for x, z in reversed(half) if x > 1e-6]
def plate(outline, d, fold=0, curve=0):
    """2D outline (x,z) extruded to thickness d, front at y=-d; fold bends back from the centre line"""
    bm = bmesh.new(); a = [bm.verts.new((x, 0, z)) for x, z in outline]; b = [bm.verts.new((x, -d, z)) for x, z in outline]; n = len(a)
    bm.faces.new(a); bm.faces.new(b[::-1])
    for i in range(n): bm.faces.new((a[i], b[i], b[(i+1) % n], a[(i+1) % n]))
    if fold:
        bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], plane_co=(0, 0, 0), plane_no=(1, 0, 0))
        for v in bm.verts: v.co.y += abs(v.co.x)*fold
    return bm
def sheet(f, nu, nv, th=.02):
    """f(u,v)->point, u,v in 0..1"""
    P = [[V(f(i/nu, j/nv)) for i in range(nu+1)] for j in range(nv+1)]; bm = bmesh.new(); A, B = [], []
    for j in range(nv+1):
        ra, rb = [], []
        for i in range(nu+1):
            du = P[j][min(i+1, nu)]-P[j][max(i-1, 0)]; dv = P[min(j+1, nv)][i]-P[max(j-1, 0)][i]; no = du.cross(dv)
            no = no.normalized() if no.length > 1e-9 else V((0, 0, 1))
            ra.append(bm.verts.new(P[j][i]+no*th/2)); rb.append(bm.verts.new(P[j][i]-no*th/2))
        A.append(ra); B.append(rb)
    q = lambda *v: bm.faces.new(v)
    for j in range(nv):
        for i in range(nu): q(A[j][i], A[j][i+1], A[j+1][i+1], A[j+1][i]); q(B[j][i], B[j+1][i], B[j+1][i+1], B[j][i+1])
        for i in (0, nu): q(A[j][i], A[j+1][i], B[j+1][i], B[j][i])
    for i in range(nu):
        for j in (0, nv): q(A[j][i], B[j][i], B[j][i+1], A[j][i+1])
    return bm
def leaf(L, W, th=.03, bend=.2):
    """pointed leaf along -Z from origin, facing -Y, ridge in the middle; bend pushes the tip forward"""
    st = [(0, .3), (.3, .95), (.55, 1), (.8, .55), (1, .02)]
    return loft([[V((-W/2*w, 0, -L*t))+V((0, -bend*L*t*t, 0)), V((0, -th-bend*L*t*t, -L*t)), V((W/2*w, -bend*L*t*t, -L*t)), V((0, th*.5-bend*L*t*t, -L*t))] for t, w in st])
def drape(bvh, c, d, r, rng, th=.05, spokes=26, rings=7, up=None):
    """moss patch projected onto a surface along d with a jagged rim"""
    d = V(d).normalized(); fr = frame((0, 0, 0), d).to_3x3(); top = []; c = V(c); base = bvh.ray_cast(c, d)[0]
    if base is None: raise ValueError('moss misses surface')
    for k in range(1, rings+1): top.append([])
    for i in range(spokes):
        a = 2*pi*i/spokes; R_ = r*(rng.uniform(.95, 1.12) if i % 3 else rng.uniform(.72, .85))*(1+.18*sin(2*a+r*40)); last = base
        for k in range(1, rings+1):
            q = c+fr@V((cos(a), sin(a), 0))*R_*k/rings; h = bvh.ray_cast(q, d)[0]
            if h is not None and (h-last).length < r*.55: last = h
            top[k-1].append(last-d*th*(1.0 if k < rings-1 else .75 if k < rings else .15))
    bm = bmesh.new(); tv = [[bm.verts.new(p) for p in x] for x in top]; ct = bm.verts.new(base-d*th*1.2); cb = bm.verts.new(base+d*th)
    for i in range(spokes):
        j = (i+1) % spokes; bm.faces.new((ct, tv[0][i], tv[0][j])); bm.faces.new((cb, tv[-1][j], tv[-1][i]))
        for a, b in zip(tv, tv[1:]): bm.faces.new((a[i], b[i], b[j], a[j]))
    return bm

EMBLEM = mirror([(0, -1), (.2, -.45), (.2, -.2), (.6, -.08), (.72, .7), (.46, .6), (.42, .24), (.2, .2), (.2, .62), (0, .62)])
ROOK = mirror([(0, -.7), (.46, -.7), (.32, -.48), (.3, .08), (.5, .2), (.5, .7), (.27, .7), (.27, .45), (.13, .45), (.13, .7), (0, .7)])

def knots(ks, axis=2):
    """weights blended linearly between (position, bone) stops, positions descending"""
    def f(co):
        z = co[axis]
        if z >= ks[0][0]: return {ks[0][1]: 1}
        for (a, m), (b, n) in zip(ks, ks[1:]):
            if z >= b:
                t = (a-z)/(a-b); return {m: 1-t, n: t} if m != n else {m: 1}
        return {ks[-1][1]: 1}
    return f
def skirt(top, length, amt=.6):
    def f(co):
        t = max(0, min(1, (top-co.z)/length))*amt; l = max(0, min(1, .5+co.x/.3)); return {'pelvis': 1-t, 'thigh_l': t*l, 'thigh_r': t*(1-l)}
    return f
def LR(s): return 'l' if s > 0 else 'r'

# ---------- preview ----------
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True); random.seed(7)
def scene_setup(w, h, samples=24):
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = samples; sc.cycles.use_denoising = True
    pr = bpy.context.preferences.addons['cycles'].preferences
    for t in ('OPTIX', 'CUDA', 'HIP', 'ONEAPI'):
        try: pr.compute_device_type = t; pr.get_devices()
        except Exception: continue
        ds = [d for d in pr.devices if d.type == t]
        if ds:
            for d in ds: d.use = True
            sc.cycles.device = 'GPU'; print('GPU', t); break
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.view_settings.view_transform = 'Standard'
    wd = sc.world or bpy.data.worlds.new('W'); sc.world = wd; wd.use_nodes = True
    next(n for n in wd.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.76, .71, .69, 1)
    next(n for n in wd.node_tree.nodes if n.type == 'BACKGROUND').inputs[1].default_value = .75
    for e, rot in ((2.6, (48, 0, -35)), (.7, (60, 0, 60))):
        L = bpy.data.lights.new('sun', 'SUN'); L.energy = e; L.angle = .15; o = bpy.data.objects.new('sun', L); o.rotation_euler = [radians(a) for a in rot]; sc.collection.objects.link(o)
def sheet_render(rows, path, w=1800, views=((0, 0), (90, 0), (180, 0), (-28, 38))):
    """rows: list of lists of objects. One object in a row -> 4 views, else line-up."""
    sc = bpy.context.scene; z = 0; mw = 0; insts = []
    for row in rows:
        items = [(o, a, t) for o in row for a, t in (views if len(row) == 1 else ((0, 0),))]
        x = 0; H = 0
        for o, a, t in items:
            m = R('X', t)@R('Z', a); cs = [m@V(c) for c in o.bound_box]
            x0, x1 = min(c.x for c in cs), max(c.x for c in cs); z0, z1 = min(c.z for c in cs), max(c.z for c in cs)
            i = bpy.data.objects.new('i', o.data); sc.collection.objects.link(i); insts.append((i, x-x0, z, z0, m)); x += (x1-x0)*1.0+.12*(z1-z0); H = max(H, z1-z0)
        for k in range(len(insts)-len(items), len(insts)):
            i, px, pz, z0, m = insts[k]; i.matrix_world = T(px, 0, z-H-z0)@m
        z -= H*1.1; mw = max(mw, x)
        o.hide_render = True
        for q in row: q.hide_render = True
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.clip_end = 500; co = bpy.data.objects.new('c', c); sc.collection.objects.link(co); sc.camera = co
    h = int(w*(-z)*1.04/(mw*1.03)); c.ortho_scale = max(mw*1.03, -z*1.04); co.location = (mw/2, -100, z/2+.01*-z); co.rotation_euler = (pi/2, 0, 0)
    scene_setup(w, h); sc.render.filepath = path; bpy.ops.render.render(write_still=True)
    for i, *_ in insts: bpy.data.objects.remove(i)
