"""Skeleton + pose solver. Rotations are degrees about world axes (x: + leans forward / swings a hanging limb back,
y: + tilts to the character's left, z: + turns left), relative to the parent. Offsets are in modelling metres.
Channels: 'bone' euler, 'bone.p' offset, 'bone.s' scale, plus 'spin', 'spin.p' (whole body), 'nock', 'draw', 'cape'."""
from lib import *
import numpy as np
FPS = 30
PARENT = dict(pelvis='root', spine_01='pelvis', spine_02='spine_01', head='spine_02', plume='head', hat='head', cape_01='spine_02', cape_02='cape_01', cape_03='cape_02',
              shield='lowerarm_l', string='weapon', arrow='weapon', flag='weapon')
for q in 'lr': PARENT.update({'upperarm_'+q: 'spine_02', 'lowerarm_'+q: 'upperarm_'+q, 'hand_'+q: 'lowerarm_'+q, 'thigh_'+q: 'pelvis', 'calf_'+q: 'thigh_'+q, 'foot_'+q: 'calf_'+q})
ORDER = ['root', 'pelvis', 'spine_01', 'spine_02', 'head', 'plume', 'hat', 'cape_01', 'cape_02', 'cape_03'] + [b+q for q in ('_l', '_r') for b in ('upperarm', 'lowerarm', 'hand')] + ['weapon', 'shield', 'string', 'arrow', 'flag'] + [b+q for q in ('_l', '_r') for b in ('thigh', 'calf', 'foot')]

def euler(e): return R('Z', e[2])@R('Y', e[1])@R('X', e[0])
def about(p, m): return Matrix.Translation(p)@m@Matrix.Translation(-p)
def basis3(u, n):
    u = u.normalized(); n = (n-u*n.dot(u)).normalized(); return Matrix((u, n.cross(u), n)).transposed()

class Rig:
    def __init__(s, obj, weapon='spine_02', ik=(), grip={}):
        """ik: hands placed in chest space; grip: hand -> bone it is glued to"""
        j, k, lo = RIG[obj.name]; s.name = obj.name[3:]; s.k = k*100; s.ik, s.grip = set(ik), grip
        s.h = {n: (V(p)-V((0, 0, lo)))*s.k for n, p in j.items()}; s.h['root'] = V((0, 0, 0))
        s.par = {n: PARENT.get(n) for n in s.h}; s.par['weapon'] = weapon; s.biped = 'thigh_l' in s.h
        if not s.biped: s.par.update(foot_l='root', foot_r='root')
        s.names = [n for n in ORDER if n in s.h]
        missing = {g.name for g in obj.vertex_groups}-set(s.names); assert not missing, missing
        obj.data.transform(S(100)); s.mesh = obj; obj.name = 'SK_'+s.name; obj.data.name = obj.name
        ad = bpy.data.armatures.new('Armature_'+s.name); s.arm = bpy.data.objects.new('Armature_'+s.name, ad); bpy.context.scene.collection.objects.link(s.arm)
        for x in bpy.data.objects: x.select_set(False)
        bpy.context.view_layer.objects.active = s.arm; s.arm.select_set(True); bpy.ops.object.mode_set(mode='EDIT')
        kid = {'spine_01': 'spine_02', 'spine_02': 'head', 'pelvis': 'spine_01', 'cape_01': 'cape_02', 'cape_02': 'cape_03'}
        for q in 'lr': kid.update({'upperarm_'+q: 'lowerarm_'+q, 'lowerarm_'+q: 'hand_'+q, 'thigh_'+q: 'calf_'+q, 'calf_'+q: 'foot_'+q})
        for n in s.names:
            e = ad.edit_bones.new(n); e.head = s.h[n]; c = kid.get(n)
            e.tail = s.h[c] if c in s.h else s.h[n]+V((0, -14, 0) if n.startswith('foot') else (0, 0, -16) if 'cape' in n or 'hand' in n else (0, 0, 16))
            if s.par[n]: e.parent = ad.edit_bones[s.par[n]]
        bpy.ops.object.mode_set(mode='OBJECT')
        s.rest = {b.name: b.matrix_local.copy() for b in ad.bones}
        obj.parent = s.arm; md = obj.modifiers.new('Armature', 'ARMATURE'); md.object = s.arm
        for b in s.arm.pose.bones: b.rotation_mode = 'QUATERNION'
        s.acts, s.info = [], []
        # extreme points of every bone's geometry, used for floor contact
        nm = [g.name for g in obj.vertex_groups]; by = {}
        for v in obj.data.vertices: by.setdefault(nm[max(v.groups, key=lambda g: g.weight).group], []).append(v.co)
        dirs = np.array([(x, y, z) for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1) if x or y or z], float); s.ext = {}
        for n, ps in by.items():
            a = np.array(ps); s.ext[n] = [V(a[i]) for i in set((a@dirs.T).argmax(0))]
    def low(s, D, bones): return min(((D[b]@p).z for b in bones if b in s.ext for p in s.ext[b]), default=0)
    def floor(s, seq):
        """keep body, weapon and shield above the ground"""
        def smooth(c):
            c = np.array(c); p = np.pad(c, ((2, 2), (0, 0)), 'edge'); return sum(w*p[i:i+len(c)] for i, w in enumerate((.1, .2, .4, .2, .1)))*1.25
        def bump(P, ch, d): P[ch] = tuple(a+float(b) for a, b in zip(P.get(ch, (0, 0, 0)), d))
        for _ in range(4):
            c = [(0, 0, max(0, -2-s.low(s.solve(P), ('head', 'spine_01', 'spine_02', 'pelvis', 'thigh_l', 'thigh_r', 'calf_l', 'calf_r')))/s.k) if abs(P.get('spin', (0,))[0]) > 1 else (0, 0, 0) for P in seq]
            if max(x[2] for x in c) <= 0: break
            for P, d in zip(seq, smooth(c)): bump(P, 'spin.p', d)
        for b in ('weapon', 'shield'):
            if b not in s.h: continue
            fk = s.par[b][-2:]; arm = 'upperarm'+fk if b == 'shield' or (s.par[b].startswith('hand') and s.par[b] not in s.ik) else None
            ch = arm or (s.par[b] if s.par[b] in s.ik else b)+'.p'
            for _ in range(8):
                c = []
                for P in seq:
                    D = s.solve(P); need = max(0, -1-s.low(D, (b,)))
                    if not need: c.append((0, 0, 0)); continue
                    if arm:
                        best = max(((ax, sg) for ax in range(3) for sg in (-1, 1)), key=lambda q: s.low(s.solve({**P, arm: tuple(v+(5*q[1] if i == q[0] else 0) for i, v in enumerate(P.get(arm, (0, 0, 0))))}), (b,)))
                        c.append(tuple(min(12, need*.7)*best[1] if i == best[0] else 0 for i in range(3)))
                    else: c.append(tuple(D['spine_02'].to_3x3().inverted()@V((0, 0, need/s.k))))
                if not any(any(x) for x in c): break
                for P, d in zip(seq, smooth(c)): bump(P, ch, d)
    def solve(s, P):
        k, h, D = s.k, s.h, {}
        g = lambda c, d=(0, 0, 0): P.get(c, d)
        piv = h['pelvis']; spin = Matrix.Translation(V(g('spin.p'))*k)@about(piv, euler(g('spin')))
        along = (h['string']-h['weapon']).normalized() if 'string' in h else V((0, 0, 0))
        def local(n):
            m = Matrix.Translation(V(g(n+'.p'))*k)@about(h[n], euler(g(n))@S(max(g(n+'.s', (1,))[0], .001)))
            if n in ('string', 'arrow'): m = Matrix.Translation(along*g('draw', (0,))[0]*k)@m
            return m
        def ikk(up, lo, end, tgt, root, pole0, pole):
            u0, l0 = h[lo]-h[up], h[end]-h[lo]; a = root@h[up]; d = tgt-a; L1, L2 = u0.length, l0.length
            r = max(abs(L1-L2)*1.02, min(d.length, (L1+L2)*.999)); d = d.normalized()*r; e = a+d
            c = (L1*L1+r*r-L2*L2)/(2*L1*r); pp = (pole-d.normalized()*pole.dot(d.normalized())).normalized()
            kn = a+d.normalized()*L1*c+pp*L1*math.sqrt(max(0, 1-c*c)); n0 = (h[end]-h[up]).cross(pole0); n1 = d.cross(pole)
            for b, p0, p1, v0, v1 in ((up, h[up], a, u0, kn-a), (lo, h[lo], kn, l0, e-kn)):
                D[b] = Matrix.Translation(p1)@(basis3(v1, n1)@basis3(v0, n0).transposed()).to_4x4()@Matrix.Translation(-p0)
            return e
        def get(n):
            if n in D: return D[n]
            p = s.par[n]
            if n == 'root': D[n] = Matrix()
            elif n == 'pelvis': D[n] = spin@local(n)
            elif n.startswith('foot'):
                m = spin@local(n); m = Matrix.Translation((0, 0, max(0, -min((m@p).z for p in s.ext[n]))))@m
                if s.biped:
                    q = n[-1]; rot = get('pelvis').to_3x3(); sd = 1 if q == 'l' else -1
                    e = ikk('thigh_'+q, 'calf_'+q, n, m@h[n], get('pelvis'), V((sd*.15, -1, 0)), rot@V((sd*.15, -1, 0))); m = Matrix.Translation(e-m@h[n])@m
                D[n] = m
            elif n.startswith(('thigh', 'calf')): get('foot_'+n[-1])
            elif n[:-2] in ('upperarm', 'lowerarm', 'hand') and (('hand_'+n[-1]) in s.ik or ('hand_'+n[-1]) in s.grip):
                q = n[-1]; H = 'hand_'+q; C = get('spine_02'); sd = 1 if q == 'l' else -1
                if H in s.grip:
                    g_ = s.grip[H]; t, ro, _ = get(g_).decompose(); m = Matrix.Translation(get(g_)@h[g_])@ro.to_matrix().to_4x4()@Matrix.Translation(-h[g_])@local(H)  # no scale: the arrow shrinks, the hand must not
                else:
                    m = C@local(H); w = g('nock', (0,))[0]
                    if q == 'r' and w > 0:
                        t = get('arrow')@h['arrow']; m = Matrix.Translation((t-m@h[H])*w)@m
                pole = V((sd*.45, .7, -.55)); e = ikk('upperarm_'+q, 'lowerarm_'+q, H, m@h[H], C, pole, C.to_3x3()@pole)
                D[H] = m if H in s.grip else Matrix.Translation(e-m@h[H])@m
            else: D[n] = get(p)@local(n)
            return D[n]
        for n in s.names: get(n)
        return D
    def pose(s, P, frame=None, last={}):
        D = s.solve(P)
        for n in s.names:
            r = s.rest[n]; b = r.inverted()@(D[s.par[n]].inverted() if s.par[n] else Matrix())@D[n]@r
            l, q, c = b.decompose(); pb = s.arm.pose.bones[n]
            if n in last and last[n].dot(q) < 0: q.negate()
            last[n] = q; pb.location, pb.rotation_quaternion, pb.scale = l, q, c
            if frame is not None:
                for ch in ('location', 'rotation_quaternion', 'scale'): pb.keyframe_insert(ch, frame=frame)
        return D
    def action(s, name, length, keys, loop=False, hit=None, fn=None, speed=None, base={}):
        """keys: [(frame, channels over base)]; fn(phase 0..1) adds channels procedurally"""
        fs = [f for f, _ in keys]; chans = sorted({c for _, p in keys for c in p} | set(base)); seq = []
        dflt = lambda c: base.get(c, (1,) if c.endswith('.s') else (0,) if c in ('nock', 'draw', 'cape') else (0, 0, 0))
        cur = {c: pchip(fs, np.array([p.get(c, dflt(c)) for _, p in keys], float)) for c in chans}
        for f in range(length+1):
            P = {c: tuple(v(f)) for c, v in cur.items()}
            if fn:
                for c, v in fn(f/length).items(): P[c] = tuple(a+b for a, b in zip(P.get(c, dflt(c)), v))
            seq.append(P)
        s.floor(seq)
        if 'cape_01' in s.h: s.cloth(seq, loop)
        if loop: seq[-1] = dict(seq[0])
        a = bpy.data.actions.new(f'A_{s.name}_{name}'); a.use_fake_user = True; ad = s.arm.animation_data or s.arm.animation_data_create(); ad.action = a
        last, low = {}, 0
        for f, P in enumerate(seq):
            D = s.pose(P, f, last); low = min(low, min((D[n]@s.h[n]).z-s.h[n].z for n in ('foot_l', 'foot_r')))
        a['length'] = length; s.acts.append(a); s.info.append((a.name, length, round(length/FPS, 2), 'yes' if loop else 'no', hit or '', speed or ''))
        if low < -1.5 and name not in ('Death',) and not any('spin' in p for _, p in keys): print('WARN foot below floor', a.name, round(low, 1), 'cm')
    def cloth(s, seq, loop):
        """cape, hat and plume trail the chest"""
        st = []
        for P in seq:
            m = s.solve(P)['spine_02']; e = m.to_3x3(); up = e@V((0, 0, 1)); fw = e@V((0, -1, 0)); st.append((m@s.h['cape_01'], math.degrees(math.atan2(-up.y, max(up.z, .05))), fw.copy()))
        n = len(seq); lag = [0, 0, 0]; yl = 0; out = [None]*n
        for rnd in range(3 if loop else 1):
            for f in range(n):
                a, b = st[f-1 if f else (n-2 if loop else 0)], st[f]; d = b[0]-a[0]
                tgt = max(0, -b[1])*.35*(1 if b[1] > -50 else 0)+max(-4, min(26, d.dot(b[2])*2.2))+max(0, min(18, -d.z*1.6))
                yaw = math.degrees(math.atan2(a[2].x*b[2].y-a[2].y*b[2].x, a[2].x*b[2].x+a[2].y*b[2].y)) if abs(b[2].z) < .7 and abs(a[2].z) < .7 else 0
                for i in range(3): lag[i] += ((tgt if i == 0 else lag[i-1])-lag[i])*.4
                yl += (max(-22, min(22, -yaw*1.6))-yl)*.35; out[f] = (*lag, yl)
        for P, (a, b, c, y) in zip(seq, out):
            base = P.get('cape', (0,))[0]
            for nme, v in (('cape_01', a*.6+base), ('cape_02', b*.5+base*.35), ('cape_03', c*.5+base*.2)):
                o = P.get(nme, (0, 0, 0)); P[nme] = (o[0]+v, o[1], o[2]+y*.4)
            for nme in ('hat', 'plume'):
                o = P.get(nme, (0, 0, 0)); P[nme] = (o[0]-b*.5, o[1], o[2]+y*.7)

def pchip(x, y):
    """monotone cubic: smooth through keys without overshoot"""
    x = np.array(x, float); h = np.diff(x); d = np.diff(y, axis=0)/h[:, None]; m = np.zeros_like(y)
    for i in range(1, len(x)-1):
        a, b = d[i-1], d[i]; ok = a*b > 0; w1, w2 = 2*h[i]+h[i-1], h[i]+2*h[i-1]
        with np.errstate(all='ignore'): m[i] = np.where(ok, (w1+w2)/(w1/a+w2/b), 0)
    def f(t):
        i = min(max(int(np.searchsorted(x, t, 'right'))-1, 0), len(h)-1); u = (t-x[i])/h[i]
        return (2*u**3-3*u*u+1)*y[i]+(u**3-2*u*u+u)*h[i]*m[i]+(-2*u**3+3*u*u)*y[i+1]+(u**3-u*u)*h[i]*m[i+1]
    return f

def run_cycle(S_, H, stance=.4, drop=.04, bob=.03, lean=10, yaw=9, arms=None, w=0, cape=0, pitch=(-14, 38)):
    """in-place run; S_ half stride, H foot lift"""
    def fn(t):
        out = {'pelvis.p': (0, 0, -drop+bob*cos(4*pi*(t-.32))), 'pelvis': (lean*.4, 2.5*sin(2*pi*t), yaw*cos(2*pi*t)), 'spine_01': (lean*.3, 0, -yaw*.8*cos(2*pi*t)), 'spine_02': (lean*.3, 0, -yaw*1.0*cos(2*pi*t)), 'head': (-lean*.7, 0, yaw*.8*cos(2*pi*t)), 'cape': (cape+4*sin(4*pi*t),)}
        for q, ph, sd in (('l', 0, 1), ('r', .5, -1)):
            p = (t+ph) % 1
            if p < stance: u = p/stance; y, z, r = -S_+2*S_*u, 0, lerp(pitch[0], 0, min(1, u*3)) if u < .6 else lerp(0, pitch[1], (u-.6)/.4); z = max(0, sin(radians(max(r, 0))))*H*.55
            else:
                u = (p-stance)/(1-stance); e = u*u*(3-2*u); y = S_-2*S_*e; z0 = sin(radians(pitch[1]))*H*.55*(1-u); z = z0+H*sin(pi*u); r = lerp(pitch[1], pitch[0], e)+18*sin(pi*u)
            out['foot_'+q+'.p'] = (-sd*w, y, z); out['foot_'+q] = (r, 0, 0)
        if arms: out.update(arms(t))
        return out
    return fn

def walk_cycle(S_, H, ux, uy, lean, w=0, arms=None, **kw):
    """run_cycle travelling along (ux, uy) while the body keeps facing -Y"""
    base = run_cycle(S_, H, lean=0, w=w, **kw)
    def fn(t):
        o = base(t)
        for q in 'lr':
            x, y, z = o['foot_'+q+'.p']; r = o['foot_'+q][0]; o['foot_'+q+'.p'] = (x-y*ux, -y*uy, z*.8); o['foot_'+q] = (max(-10, r*(-uy if uy < 0 else -.35*uy)) if abs(uy) > .1 else 6*sin(2*pi*t), 0, 0)
        px, py, pz = o['pelvis'];  o['pelvis'] = (-uy*lean*.4, ux*lean*.4+py, pz*abs(uy)); o['spine_01'] = (-uy*lean*.3, ux*lean*.3, -pz*.8*abs(uy)); o['spine_02'] = (-uy*lean*.3, ux*lean*.3, -pz*abs(uy)); o['head'] = (uy*lean*.6, -ux*lean*.6, pz*.8*abs(uy))
        if arms: o.update(arms(t))
        return o
    return fn
def turn_cycle(rig, sd, amp=17, H=.09):
    """stepping on the spot; the game rotates the actor, planted feet counter-rotate. sd +1 = left"""
    k = rig.k
    def fn(t):
        o = {'pelvis.p': (0, 0, -.05+.012*cos(4*pi*t)), 'pelvis': (0, 0, sd*5), 'spine_01': (3, 0, sd*5), 'spine_02': (3, 0, sd*7), 'head': (0, 0, sd*14)}
        for q, ph in (('l', 0), ('r', .5)):
            p = (t+ph) % 1
            if p < .55: a, z = lerp(amp, -amp, p/.55), 0
            else: u = (p-.55)/.45; a, z = lerp(-amp, amp, u*u*(3-2*u)), H*sin(pi*u)
            a *= sd; h = rig.h['foot_'+q]/k; v = R('Z', a)@V((h.x, h.y, 0)); o['foot_'+q+'.p'] = (v.x-h.x, v.y-h.y, z); o['foot_'+q] = (0, 0, a)
        return o
    return fn
