from rig import *
import chars, heroes, sculpt

def dl(a, b): return {**a, **b}
def breathe(amp=1, hands=(), extra=None):
    def fn(t):
        s, c = sin(2*pi*t), sin(2*pi*t-.9)
        o = {'pelvis.p': (0, 0, .008*amp*(s-1)), 'spine_01': (1.2*amp*c, 0, 0), 'spine_02': (1.6*amp*c, 0, 0), 'head': (-2*amp*sin(2*pi*t-1.4), 0, 1.5*amp*s), 'cape': (2+2*s,), 'hat': (0, 4*c, 0), 'plume': (3*c, 0, 4*s)}
        for h in hands: o[h+'.p'] = (0, 0, .012*amp*c)
        if extra: o.update(extra(t))
        return o
    return fn

def directional(r, base, arms, back, side, w):
    """heroes only: walk backwards, sidestep and turn on the spot"""
    sp = lambda s, n: round(2*s*r.k/(.4*n/FPS)/100, 2)
    r.action('RunBack', 16, [(0, base), (16, base)], True, base=base, speed=sp(back, 16), fn=walk_cycle(back, .15, 0, 1, 8, w, arms, drop=.09, bob=.025, yaw=6))
    for n, x in (('RunLeft', 1), ('RunRight', -1)): r.action(n, 14, [(0, base), (14, base)], True, base=base, speed=sp(side, 14), fn=walk_cycle(side, .13, x, 0, 11, 0, arms, drop=.09, bob=.03, yaw=0))
    for n, x in (('TurnLeft', 1), ('TurnRight', -1)): r.action(n, 14, [(0, base), (14, base)], True, base=base, fn=turn_cycle(r, x))

# ---------------- creeps ----------------
def creep(kind, o):
    g = {'Sword': {'hand_l': 'weapon', 'hand_r': 'weapon'}, 'Mage': {'hand_r': 'weapon'}, 'Shield': {'hand_l': 'weapon'}, 'Archer': {'hand_l': 'weapon', 'hand_r': 'arrow'}, 'Banner': {'hand_l': 'weapon'}}[kind]
    r = Rig(o, ik=('hand_l', 'hand_r'), grip=g); free = [h for h in ('hand_l', 'hand_r') if h not in g]
    B = {}
    if kind == 'Archer': B = {'arrow.p': (.16, 0, 0), 'string.p': (-.3, 0, 0), 'pelvis': (0, 0, -12)}
    r.action('Idle', 48, [(0, {}), (48, {})], True, base=B, fn=breathe(1.6, free+['weapon'], lambda t: {'flag': (0, 0, 10*sin(2*pi*t))}))
    r.action('Run', 12, [(0, {}), (12, {})], True, base=dl(B, {'spine_01': (4, 0, 0)}), speed=round(.32*r.k/(.4*.4)/100, 2),
             fn=run_cycle(.16, .1, drop=.0, bob=.03, lean=12, yaw=11, cape=16, arms=lambda t: {'weapon.p': (0, 0, .015*sin(4*pi*t)), 'weapon': (4*sin(4*pi*t), 0, 0), 'flag': (0, 0, 22+9*sin(4*pi*t)), 'hat': (-10+8*sin(4*pi*t-1), 5*sin(2*pi*t), 0), **{h+'.p': (0, (-.09 if h[-1] == 'l' else .09)*cos(2*pi*t), .02) for h in free}}))
    st = {'foot_l.p': (.02, -.1, 0), 'foot_r.p': (-.02, .08, 0)}
    if kind == 'Sword':
        K = [(0, {}), (7, dl(st, {'spine_01': (-6, 0, 20), 'spine_02': (-8, 0, 26), 'head': (4, 0, -36), 'weapon': (-22, -38, 0), 'weapon.p': (.02, .02, .1), 'pelvis.p': (0, .05, -.01), 'foot_l.p': (.02, -.02, .05)})),
             (11, dl(st, {'spine_01': (12, 0, -20), 'spine_02': (12, 0, -26), 'head': (-14, 0, 40), 'weapon': (70, 0, 12), 'weapon.p': (0, -.04, .05), 'pelvis.p': (0, -.09, -.03)})),
             (15, dl(st, {'spine_01': (14, 0, -26), 'spine_02': (12, 0, -32), 'head': (-14, 0, 48), 'weapon': (84, 0, 2), 'weapon.p': (-.03, -.02, .03), 'pelvis.p': (0, -.09, -.03)})), (25, {})]; r.action('Attack', 25, K, hit=11, base=B)
    if kind == 'Mage':
        K = [(0, {}), (8, dl(st, {'spine_01': (-8, 0, -12), 'spine_02': (-8, 0, -14), 'head': (8, 0, 20), 'weapon': (-14, 0, 0), 'weapon.p': (0, .06, .12), 'hand_l.p': (-.1, .06, -.06), 'pelvis.p': (0, .05, 0)})),
             (12, dl(st, {'spine_01': (12, 0, 14), 'spine_02': (10, 0, 16), 'head': (-14, 0, -26), 'weapon': (38, 0, 0), 'weapon.p': (.04, -.1, .06), 'hand_l.p': (.06, .1, .02), 'pelvis.p': (0, -.08, -.02)})),
             (17, dl(st, {'spine_01': (10, 0, 12), 'spine_02': (9, 0, 14), 'head': (-12, 0, -22), 'weapon': (34, 0, 0), 'weapon.p': (.04, -.09, .06), 'hand_l.p': (.06, .1, .02), 'pelvis.p': (0, -.08, -.02)})), (28, {})]; r.action('Attack', 28, K, hit=12, base=B)
    if kind == 'Shield':
        K = [(0, {}), (6, dl(st, {'spine_01': (-6, 0, -14), 'spine_02': (-6, 0, -18), 'head': (6, 0, 28), 'weapon': (-6, 0, 0), 'weapon.p': (0, .03, 0), 'pelvis.p': (0, .07, -.01), 'hand_r.p': (0, .05, 0)})),
             (9, dl(st, {'spine_01': (12, 0, 14), 'spine_02': (10, 0, 14), 'head': (-12, 0, -24), 'weapon': (-8, 0, -14), 'weapon.p': (0, -.07, .06), 'pelvis.p': (0, -.14, -.02), 'hand_r.p': (0, .12, .02)})),
             (13, dl(st, {'spine_01': (10, 0, 12), 'spine_02': (9, 0, 12), 'head': (-10, 0, -20), 'weapon': (-6, 0, -12), 'weapon.p': (0, -.05, .05), 'pelvis.p': (0, -.12, -.02), 'hand_r.p': (0, .1, .02)})), (24, {})]; r.action('Attack', 24, K, hit=9, base=B)
    if kind == 'Archer':
        A = {'pelvis': (0, 0, -46), 'spine_01': (0, 0, -16), 'spine_02': (0, 0, -20), 'head': (0, 0, 72), 'foot_l': (0, 0, -28), 'foot_r': (0, 0, -50), 'foot_l.p': (-.04, -.12, 0), 'foot_r.p': (.05, .1, 0), 'weapon.p': (.05, .04, .04)}
        full = dl(A, {'arrow.p': (-.04, 0, 0), 'string.p': (-.5, 0, 0)}); rel = dl(A, {'arrow.p': (-.12, .02, 0), 'arrow.s': (.001,), 'string.p': (0, 0, 0)})
        K = [(0, {}), (5, dl(A, {'arrow.p': (.12, 0, 0), 'string.p': (-.34, 0, 0)})), (11, full), (12, full), (13, rel), (17, rel), (23, {'arrow.p': (.1, .3, .04), 'arrow.s': (.001,), 'string.p': (0, 0, 0), 'pelvis': (0, 0, -25)}), (27, {'arrow.p': (.36, 0, 0), 'string.p': (-.1, 0, 0)}), (32, {})]; r.action('Attack', 32, K, hit=13, base=B)
    if kind == 'Banner':
        K = [(0, {}), (7, dl(st, {'spine_01': (-8, 0, 10), 'spine_02': (-8, 0, 12), 'head': (8, 0, -18), 'weapon': (-16, 0, 0), 'weapon.p': (0, .08, .1), 'pelvis.p': (0, .06, 0), 'hand_r.p': (.06, 0, .06), 'flag': (0, 0, -14)})),
             (11, dl(st, {'spine_01': (14, 0, -12), 'spine_02': (12, 0, -14), 'head': (-16, 0, 22), 'weapon': (56, 0, 0), 'weapon.p': (0, -.08, .06), 'pelvis.p': (0, -.1, -.02), 'hand_r.p': (0, .1, 0), 'flag': (0, 0, 28)})),
             (16, dl(st, {'spine_01': (12, 0, -10), 'spine_02': (11, 0, -12), 'head': (-14, 0, 20), 'weapon': (50, 0, 0), 'weapon.p': (0, -.06, .06), 'pelvis.p': (0, -.1, -.02), 'hand_r.p': (0, .1, 0), 'flag': (0, 0, -10)})), (28, {})]; r.action('Attack', 28, K, hit=11, base=B)
    lie = {'spin': (-86, 0, 10), 'spin.p': (0, .12, -.06), 'head': (4, 0, 14), 'foot_l.p': (.04, 0, .02), 'foot_r.p': (-.05, .04, 0), 'weapon': (-14, 0, 0), 'weapon.p': (0, .06, .02)}
    if kind == 'Shield': lie['weapon'] = (0, 0, 0)
    r.action('Death', 30, [(0, {}), (5, {'spin': (12, 0, 6), 'spin.p': (0, -.03, 0), 'spine_02': (18, 0, 0), 'head': (22, 0, 0)}), (15, dl(lie, {'spin': (-88, 0, 10), 'head': (-10, 0, 0)})), (18, dl(lie, {'spin': (-78, 0, 10), 'spin.p': (0, .13, .0)})), (22, lie), (30, lie)], base=B)
    return r

# ---------------- Captain ----------------
def captain(o):
    r = Rig(o, weapon='hand_r')
    B = {'pelvis.p': (0, 0, -.035), 'foot_l.p': (.03, -.07, 0), 'foot_r.p': (-.03, .08, 0), 'foot_l': (0, 0, 6), 'foot_r': (0, 0, -10), 'spine_01': (3, 0, 0), 'upperarm_l': (-8, 0, 0), 'upperarm_r': (6, 6, 0), 'lowerarm_r': (-14, 0, 0)}
    N = lambda **k: dl(B, k)
    def add(d): return dl(B, d)
    r.action('Idle', 60, [(0, B), (60, B)], True, fn=breathe(1, (), lambda t: {'upperarm_r': (2*sin(2*pi*t), 1.5*sin(2*pi*t-.6), 0), 'upperarm_l': (1.5*sin(2*pi*t-.4), 0, 0), 'lowerarm_r': (-2*sin(2*pi*t-.8), 0, 0)}))
    RB = {'upperarm_l': (-12, 0, 0), 'upperarm_r': (4, 8, 0), 'lowerarm_r': (-30, 0, 0), 'lowerarm_l': (-8, 0, 0)}
    r.action('Run', 18, [(0, RB), (18, RB)], True, speed=round(2*.36*r.k/(.4*.6)/100, 2), fn=run_cycle(.36, .2, drop=.085, bob=.03, lean=16, yaw=9, w=.05, cape=12, arms=lambda t: {'upperarm_r': (-30*cos(2*pi*t), 0, 0), 'lowerarm_r': (-14*cos(2*pi*t), 0, 0), 'upperarm_l': (13*cos(2*pi*t), 0, 0), 'plume': (-12+6*sin(4*pi*t), 0, 0)}))
    ca = lambda t: {'upperarm_r': (-10*cos(2*pi*t), 0, 0), 'upperarm_l': (6*cos(2*pi*t), 0, 0), 'plume': (3*sin(4*pi*t), 0, 0)}
    directional(r, RB, ca, .28, .23, .05)
    step = {'foot_l.p': (.04, -.3, 0), 'foot_r.p': (-.05, .16, .03), 'foot_r': (22, 0, -20)}
    r.action('Attack', 30, [(0, B),
        (8, add({'pelvis': (0, 0, -14), 'pelvis.p': (0, .06, -.05), 'spine_01': (-6, 0, -12), 'spine_02': (-8, 0, -20), 'head': (8, 0, 40), 'upperarm_r': (-128, 14, 0), 'lowerarm_r': (-52, 0, 0), 'upperarm_l': (-22, 0, 0), 'foot_l.p': (.03, -.12, .06)})),
        (12, add(dl(step, {'pelvis': (4, 0, 12), 'pelvis.p': (0, -.14, -.12), 'spine_01': (14, 0, 12), 'spine_02': (16, 0, 18), 'head': (-22, 0, -36), 'upperarm_r': (-58, -6, 0), 'lowerarm_r': (-4, 0, 0), 'upperarm_l': (18, -8, 0)}))),
        (16, add(dl(step, {'pelvis': (4, 0, 16), 'pelvis.p': (0, -.15, -.14), 'spine_01': (16, 0, 14), 'spine_02': (18, 0, 24), 'head': (-24, 0, -44), 'upperarm_r': (-34, -10, 0), 'lowerarm_r': (-4, 0, 0), 'upperarm_l': (22, -8, 0)}))), (30, B)], hit=12)
    r.action('Ability1_ShieldBash', 26, [(0, B),
        (6, add({'pelvis': (0, 0, 16), 'pelvis.p': (0, .08, -.1), 'spine_01': (4, 0, 12), 'spine_02': (6, 0, 16), 'head': (-4, 0, -38), 'upperarm_l': (14, 0, 0), 'lowerarm_l': (-10, 0, 0), 'upperarm_r': (24, 10, 0), 'foot_l.p': (.03, -.08, .05)})),
        (10, add({'pelvis': (6, 0, -26), 'pelvis.p': (0, -.2, -.1), 'spine_01': (8, 0, -18), 'spine_02': (8, 0, -22), 'head': (-16, 0, 60), 'upperarm_l': (-52, 0, 0), 'lowerarm_l': (12, 0, 0), 'upperarm_r': (42, 14, 0), 'foot_l.p': (.04, -.36, 0), 'foot_r.p': (-.05, .12, .04), 'foot_r': (28, 0, -24)})),
        (15, add({'pelvis': (6, 0, -22), 'pelvis.p': (0, -.18, -.1), 'spine_01': (8, 0, -16), 'spine_02': (8, 0, -20), 'head': (-16, 0, 54), 'upperarm_l': (-46, 0, 0), 'lowerarm_l': (10, 0, 0), 'upperarm_r': (36, 14, 0), 'foot_l.p': (.04, -.36, 0), 'foot_r.p': (-.05, .12, .04), 'foot_r': (28, 0, -24)})), (26, B)], hit=10)
    slam = {'pelvis': (12, 0, 6), 'pelvis.p': (0, -.12, -.36), 'spine_01': (20, 0, 6), 'spine_02': (20, 0, 10), 'head': (-26, 0, -14), 'upperarm_r': (-66, -10, 0), 'lowerarm_r': (0, 0, 0), 'upperarm_l': (16, -20, 0), 'foot_l.p': (.08, -.34, 0), 'foot_r.p': (-.06, .24, .06), 'foot_r': (42, 0, -10)}
    r.action('Ability2_HammerSlam', 42, [(0, B), (7, add({'pelvis.p': (0, .03, -.24), 'spine_01': (14, 0, 0), 'spine_02': (12, 0, -10), 'head': (-14, 0, 8), 'upperarm_r': (34, 10, 0), 'upperarm_l': (18, -10, 0)})),
        (14, add({'pelvis.p': (0, -.08, .42), 'spine_01': (-12, 0, 0), 'spine_02': (-14, 0, -8), 'head': (14, 0, 6), 'upperarm_r': (-150, 8, 0), 'lowerarm_r': (-40, 0, 0), 'upperarm_l': (-30, -24, 0), 'foot_l.p': (.03, -.12, .5), 'foot_r.p': (-.03, .16, .42), 'foot_l': (24, 0, 0), 'foot_r': (46, 0, 0)})),
        (19, slam), (27, slam), (42, B)], hit=19)
    cry = {'pelvis.p': (0, .02, -.08), 'spine_01': (-9, 0, 0), 'spine_02': (-12, 0, -6), 'head': (-14, 0, 6), 'upperarm_r': (-158, 16, 0), 'lowerarm_r': (-14, 0, 0), 'upperarm_l': (-6, -40, 0), 'foot_l.p': (.1, -.1, 0), 'foot_r.p': (-.1, .1, 0)}
    shake = lambda t: {'head': (0, 0, 5*sin(2*pi*t*9)*(.32 < t < .75)), 'spine_02': (1.5*sin(2*pi*t*9)*(.32 < t < .75), 0, 0)}
    r.action('Ability3_WarCry', 42, [(0, B), (7, add({'pelvis.p': (0, 0, -.16), 'spine_01': (14, 0, 0), 'spine_02': (16, 0, 0), 'head': (12, 0, 0), 'upperarm_r': (-20, 0, 0), 'lowerarm_r': (-40, 0, 0), 'upperarm_l': (-20, 8, 0)})), (13, add(cry)), (31, add(cry)), (42, B)], hit=13, fn=shake)
    wh = {'pelvis.p': (0, 0, -.14), 'spine_01': (6, 0, -8), 'spine_02': (6, 0, -14), 'head': (-8, 0, 0), 'upperarm_r': (-14, 72, 0), 'lowerarm_r': (0, 24, 0), 'upperarm_l': (-14, -58, 0), 'foot_l.p': (.1, -.12, 0), 'foot_r.p': (-.1, .12, 0)}
    def hop(t):
        u = (t*48-9)/27; k = 1 if 0 < u < 1 else 0; return {'foot_l.p': (0, 0, .07*k*abs(sin(3*pi*u))), 'foot_r.p': (0, 0, .07*k*abs(cos(3*pi*u))*min(1, u*8, (1-u)*8) if k else 0)}
    r.action('Ultimate_Whirlwind', 48, [(0, B), (9, add(dl(wh, {'spin': (0, 0, -42), 'pelvis.p': (0, 0, -.2)}))), (36, add(dl(wh, {'spin': (0, 0, 1080)}))), (48, dl(B, {'spin': (0, 0, 1080)}))], hit=13, fn=hop)
    SB = dl(B, {'pelvis.p': (0, .02, -.1), 'spine_01': (12, 0, 0), 'spine_02': (14, 0, 0), 'head': (18, 0, 0), 'upperarm_r': (-16, 2, 0), 'lowerarm_r': (8, 0, 0), 'upperarm_l': (4, 0, 0), 'foot_l.p': (.08, -.06, 0), 'foot_r.p': (-.08, .06, 0)})
    r.action('Stun', 40, [(0, SB), (40, SB)], True, fn=lambda t: {'pelvis.p': (.03*sin(2*pi*t), .02*cos(2*pi*t), 0), 'spine_01': (2*cos(2*pi*t), 4*sin(2*pi*t), 0), 'head': (9*cos(2*pi*t-.6), 13*sin(2*pi*t-.6), 0), 'upperarm_r': (6*sin(2*pi*t-1), 3*cos(2*pi*t), 0), 'upperarm_l': (4*sin(2*pi*t-1.3), 0, 0)})
    kn = {'pelvis': (-4, 0, 0), 'pelvis.p': (0, -.02, -.42), 'spine_01': (14, 0, 0), 'spine_02': (18, 0, 6), 'head': (24, 0, 0), 'upperarm_r': (-14, 10, 0), 'lowerarm_r': (10, 0, 0), 'upperarm_l': (6, -4, 0), 'foot_l.p': (.04, .22, .06), 'foot_r.p': (-.04, .3, .06), 'foot_l': (62, 0, 0), 'foot_r': (62, 0, 0)}
    lie = {'spin': (-87, 0, 0), 'spin.p': (0, .3, -.66), 'spine_01': (2, 0, 0), 'head': (12, 0, 18), 'upperarm_r': (12, 44, 0), 'lowerarm_r': (20, 10, 0), 'upperarm_l': (0, -34, 0), 'foot_l.p': (.1, -.06, .06), 'foot_r.p': (-.06, 0, 0), 'foot_l': (10, 0, 16), 'foot_r': (14, 0, -22)}
    r.action('Death', 51, [(0, B), (6, add({'spine_01': (-10, 0, 8), 'spine_02': (-12, 0, 10), 'head': (-14, 0, 0), 'pelvis.p': (0, .08, -.06), 'upperarm_r': (20, 30, 0), 'upperarm_l': (10, -24, 0)})), (17, kn), (24, dl(kn, {'spine_02': (24, 0, 6), 'head': (30, 0, 0)})),
        (35, lie), (38, dl(lie, {'spin': (-82, 0, 0), 'spin.p': (0, .3, -.63)})), (42, lie), (51, lie)])
    return r

# ---------------- Hunter ----------------
def hunter(o):
    r = Rig(o, weapon='hand_l', ik=('hand_l', 'hand_r'))
    H = {'arrow.s': (.001,)}
    B = dl(H, {'pelvis.p': (0, 0, -.03), 'foot_l.p': (.03, -.08, 0), 'foot_r.p': (-.03, .08, 0), 'foot_l': (0, 0, 8), 'foot_r': (0, 0, -14), 'spine_01': (3, 0, 0), 'hand_r.p': (.0, .02, .02)})
    def add(d): return dl(B, d)
    r.action('Idle', 60, [(0, B), (60, B)], True, fn=breathe(1, ('hand_l', 'hand_r')))
    RB = dl(H, {'hand_l.p': (.02, .06, .08), 'hand_l': (24, 0, 0), 'hand_r.p': (.05, -.02, .12)})
    r.action('Run', 18, [(0, RB), (18, RB)], True, speed=round(2*.4*r.k/(.4*.6)/100, 2), fn=run_cycle(.4, .24, drop=.075, bob=.035, lean=20, yaw=11, w=.05, cape=12, arms=lambda t: {'hand_r.p': (0, -.24*cos(2*pi*t), .07*cos(2*pi*t)), 'hand_l.p': (0, .1*cos(2*pi*t), -.02*cos(2*pi*t))}))
    directional(r, dl(RB, {'hand_l': (8, 0, 0)}), lambda t: {'hand_r.p': (0, -.08*cos(2*pi*t), .02), 'hand_l.p': (0, .05*cos(2*pi*t), 0)}, .3, .21, .02)
    AIM = {'pelvis': (0, 0, -45), 'pelvis.p': (0, 0, -.07), 'spine_01': (0, 0, -20), 'spine_02': (0, 0, -23), 'head': (0, 0, 80), 'hand_l.p': (.33, .1, .45), 'hand_l': (0, -14, -8), 'foot_l.p': (-.08, -.24, 0), 'foot_l': (0, 0, -22), 'foot_r.p': (.06, .22, 0), 'foot_r': (0, 0, -66), 'hand_r.p': (.5, .02, .56), 'cape': (4,)}
    nk = lambda d, base=AIM: dl(base, {'nock': (1,), 'draw': (d,), 'arrow.s': (1,)})
    off = lambda base=AIM, y=0: dl(base, {'nock': (0,), 'draw': (0,), 'arrow.s': (.001,), 'hand_r.p': (.3-y, .08, .6)})
    quiv = {'hand_r.p': (.52, .3, .86)}
    half = add({'pelvis': (0, 0, -25), 'spine_02': (0, 0, -10), 'head': (0, 0, 32), 'hand_l.p': (.2, .06, .26), 'hand_l': (0, -8, -4)})
    r.action('Attack', 30, [(0, B), (5, dl(nk(.06), {'arrow.s': (.001,)})), (6, nk(.12)), (12, nk(.78)), (14, nk(.8)), (15, off()), (20, off()), (30, B)], hit=15)
    low = dl(AIM, {'pelvis.p': (0, .03, -.2), 'foot_l.p': (-.08, -.36, 0), 'foot_r.p': (.08, .34, 0)}); rec = dl(low, {'pelvis.p': (0, .12, -.18), 'spine_02': (0, -12, -23), 'head': (0, 6, 80)})
    r.action('Ability1_PowerShot', 48, [(0, B), (6, dl(half, quiv)), (11, dl(nk(.06, low), {'arrow.s': (.001,)})), (12, nk(.1, low)), (22, nk(.84, low)), (29, nk(.88, low)), (30, off(low)), (33, off(rec, .1)), (39, off(low)), (48, B)], hit=30, fn=lambda t: {'hand_l.p': (0, 0, .004*sin(t*48*2.6)*(22 < t*48 < 29.5))})
    up = dl(AIM, {'spine_01': (0, -16, -20), 'spine_02': (0, -26, -23), 'head': (0, 14, 80), 'pelvis.p': (0, .05, -.12)})
    r.action('Ability2_ArrowRain', 42, [(0, B), (6, dl(half, quiv)), (11, dl(nk(.06, up), {'arrow.s': (.001,)})), (12, nk(.12, up)), (20, nk(.8, up)), (23, nk(.82, up)), (24, off(up)), (31, off(up)), (42, B)], hit=24)
    tuck = {'spine_01': (28, 0, 0), 'spine_02': (30, 0, 0), 'head': (34, 0, 0), 'foot_l.p': (0, -.24, .42), 'foot_r.p': (0, -.2, .4), 'foot_l': (30, 0, 0), 'foot_r': (30, 0, 0), 'hand_l.p': (.02, 0, .12), 'hand_r.p': (.1, -.16, .2), 'hand_l': (0, 40, 0)}
    r.action('Ability3_DodgeRoll', 27, [(0, B), (4, add({'pelvis.p': (0, -.04, -.3), 'spine_01': (22, 0, 0), 'spine_02': (22, 0, 0), 'head': (-10, 0, 0), 'hand_r.p': (.05, -.2, .1), 'hand_l': (0, 30, 0)})),
        (9, add(dl(tuck, {'spin': (110, 0, 0), 'spin.p': (0, 0, -.38)}))), (14, add(dl(tuck, {'spin': (250, 0, 0), 'spin.p': (0, 0, -.42)}))), (19, add({'spin': (360, 0, 0), 'pelvis.p': (0, 0, -.32), 'spine_01': (18, 0, 0), 'spine_02': (14, 0, 0), 'head': (-20, 0, 0)})), (27, add({'spin': (360, 0, 0)}))])
    K = [(0, B), (5, dl(half, quiv)), (9, dl(nk(.05), {'arrow.s': (.001,)}))]
    for i, f in enumerate((10, 20, 30)):
        a = dl(AIM, {'spine_02': (0, 0, -23+(-14, 14, 0)[i]), 'head': (0, 0, 80-(-14, 14, 0)[i])}); K += [(f, nk(.12, a)), (f+5, nk(.8, a)), (f+6, off(a))]
        if i < 2: K += [(f+9, dl(nk(.04, a), {'arrow.s': (.001,)}))]
    r.action('Ultimate_TripleShot', 50, K+[(40, off()), (50, B)], hit='16 / 26 / 36')
    SB = dl(B, {'pelvis.p': (0, .02, -.09), 'spine_01': (14, 0, 0), 'spine_02': (15, 0, 0), 'head': (18, 0, 0), 'hand_r.p': (.05, -.06, -.05), 'hand_l.p': (-.02, .0, .06), 'foot_l.p': (.07, -.06, 0), 'foot_r.p': (-.07, .06, 0)})
    r.action('Stun', 40, [(0, SB), (40, SB)], True, fn=lambda t: {'pelvis.p': (.03*sin(2*pi*t), .02*cos(2*pi*t), 0), 'spine_01': (2*cos(2*pi*t), 4*sin(2*pi*t), 0), 'head': (9*cos(2*pi*t-.6), 13*sin(2*pi*t-.6), 0), 'hand_r.p': (.02*sin(2*pi*t-1), .03*cos(2*pi*t), 0)})
    kn = dl(H, {'pelvis': (-4, 0, 0), 'pelvis.p': (0, -.02, -.4), 'spine_01': (14, 0, 0), 'spine_02': (18, 0, -6), 'head': (24, 0, 0), 'hand_r.p': (.34, -.1, .1), 'hand_l.p': (.06, .02, .16), 'hand_l': (0, 50, 0), 'foot_l.p': (.04, .22, .06), 'foot_r.p': (-.04, .3, .06), 'foot_l': (62, 0, 0), 'foot_r': (62, 0, 0)})
    lie = dl(H, {'spin': (-87, 0, 0), 'spin.p': (0, .3, -.68), 'head': (12, 0, -18), 'hand_r.p': (-.2, .1, .2), 'hand_l.p': (.22, .12, .16), 'hand_l': (0, -30, 0), 'foot_l.p': (.1, -.06, .06), 'foot_r.p': (-.06, 0, 0), 'foot_l': (10, 0, 16), 'foot_r': (14, 0, -22)})
    r.action('Death', 48, [(0, B), (5, add({'spine_01': (-10, 0, -8), 'spine_02': (-12, 0, -10), 'head': (-14, 0, 0), 'pelvis.p': (0, .08, -.06), 'hand_r.p': (-.05, -.1, .2)})), (15, kn), (21, dl(kn, {'spine_02': (24, 0, -6), 'head': (30, 0, 0)})),
        (32, lie), (35, dl(lie, {'spin': (-82, 0, 0), 'spin.p': (0, .3, -.65)})), (39, lie), (48, lie)])
    return r

# ---------------- Gromnitsa ----------------
def gromnitsa(o):
    r = Rig(o, weapon='hand_r', ik=('hand_l', 'hand_r'))
    B = {'pelvis.p': (0, 0, -.03), 'foot_l.p': (.03, -.08, 0), 'foot_r.p': (-.03, .07, 0), 'foot_l': (0, 0, 8), 'foot_r': (0, 0, -14), 'spine_01': (2, 0, 0), 'hand_l.p': (-.01, -.03, .04), 'hand_r.p': (-.08, .03, .02), 'hand_r': (0, -7, 0)}
    def add(d): return dl(B, d)
    r.action('Idle', 60, [(0, B), (60, B)], True, fn=breathe(1, ('hand_l',), lambda t: {'hand_l': (4*sin(2*pi*t-.5), 0, 0), 'hand_r': (1.2*sin(2*pi*t), 0, 0)}))
    RB = {'hand_r.p': (-.07, .08, .12), 'hand_r': (26, -12, 0), 'hand_l.p': (-.04, .02, .12), 'hand_l': (-24, 0, 0)}
    r.action('Run', 18, [(0, RB), (18, RB)], True, speed=round(2*.38*r.k/(.4*.6)/100, 2), fn=run_cycle(.38, .22, drop=.075, bob=.033, lean=17, yaw=10, w=.04, cape=12, arms=lambda t: {'hand_l.p': (0, .22*cos(2*pi*t), -.05*cos(2*pi*t)), 'hand_r.p': (0, -.08*cos(2*pi*t), .02*cos(2*pi*t)), 'hand_r': (4*sin(4*pi*t), 0, 0)}))
    directional(r, dl(RB, {'hand_r': (8, -10, 0)}), lambda t: {'hand_l.p': (0, .07*cos(2*pi*t), .02), 'hand_r.p': (0, -.04*cos(2*pi*t), 0)}, .3, .21, .02)
    st = {'foot_l.p': (.04, -.26, 0), 'foot_r.p': (-.05, .16, .02), 'foot_r': (18, 0, -22)}
    back = add({'pelvis.p': (0, .06, -.05), 'pelvis': (0, 0, -10), 'spine_01': (-4, 0, -10), 'spine_02': (-6, 0, -16), 'head': (6, 0, 34), 'hand_r.p': (.0, .14, .26), 'hand_r': (-26, 0, 0), 'hand_l.p': (-.16, -.2, .3), 'hand_l': (-50, 0, 0)})
    jab = add(dl(st, {'pelvis.p': (0, -.12, -.09), 'pelvis': (4, 0, 10), 'spine_01': (10, 0, 12), 'spine_02': (10, 0, 18), 'head': (-16, 0, -38), 'hand_r.p': (.12, -.24, .3), 'hand_r': (38, 0, 0), 'hand_l.p': (.08, .16, .1)}))
    r.action('Attack', 30, [(0, B), (8, back), (13, jab), (17, dl(jab, {'hand_r': (32, 0, 0)})), (30, B)], hit=13)
    # Q: the free hand throws the spark
    pull = add({'pelvis.p': (0, .05, -.06), 'spine_01': (-4, 0, 12), 'spine_02': (-4, 0, 18), 'head': (4, 0, -28), 'hand_l.p': (-.02, .16, .32), 'hand_l': (-70, 0, 0), 'hand_r.p': (.04, -.06, .06)})
    throw = add(dl(st, {'pelvis.p': (0, -.12, -.08), 'spine_01': (8, 0, -12), 'spine_02': (8, 0, -18), 'head': (-14, 0, 30), 'hand_l.p': (-.26, -.36, .42), 'hand_l': (-62, 0, 0), 'hand_r.p': (-.02, .1, .1), 'hand_r': (-8, 0, 0)}))
    r.action('Ability1_Spark', 26, [(0, B), (6, pull), (10, throw), (15, throw), (26, B)], hit=10)
    # W: staff up, then its foot strikes the ground
    high = add({'pelvis.p': (0, .02, .02), 'spine_01': (-8, 0, 0), 'spine_02': (-10, 0, 0), 'head': (-6, 0, 0), 'hand_r.p': (.12, -.1, .62), 'hand_r': (-6, 0, 0), 'hand_l.p': (-.12, -.16, .6), 'hand_l': (-120, 0, 0), 'foot_l.p': (.05, -.12, .05)})
    slam = add(dl(st, {'pelvis.p': (0, -.08, -.2), 'pelvis': (6, 0, 0), 'spine_01': (14, 0, 0), 'spine_02': (12, 0, 0), 'head': (-22, 0, 0), 'hand_r.p': (.12, -.16, .12), 'hand_r': (-26, 0, 0), 'hand_l.p': (.12, .12, .16), 'hand_l': (-10, 30, 0)}))
    r.action('Ability2_Pillar', 38, [(0, B), (10, high), (12, high), (16, slam), (24, slam), (38, B)], hit=16)
    # E: folds up and bursts out on the other side
    fold = add({'pelvis.p': (0, 0, -.26), 'spine_01': (20, 0, 0), 'spine_02': (22, 0, 0), 'head': (16, 0, 0), 'hand_l.p': (-.24, -.12, .22), 'hand_l': (-60, 0, 0), 'hand_r.p': (.18, -.1, .16)})
    burst = add({'pelvis.p': (0, -.04, .02), 'spine_01': (-8, 0, 0), 'spine_02': (-10, 0, 0), 'head': (4, 0, 0), 'hand_l.p': (.14, .02, .34), 'hand_l': (-20, 60, 0), 'hand_r.p': (-.1, .02, .28), 'hand_r': (0, -22, 0), 'foot_l.p': (.08, -.16, 0), 'foot_r.p': (-.08, .14, 0)})
    r.action('Ability3_Blink', 20, [(0, B), (4, fold), (6, fold), (9, burst), (12, burst), (20, B)], hit=5)
    # R: calls the storm with both hands to the sky
    sky = add({'pelvis.p': (0, .02, -.04), 'spine_01': (-10, 0, 0), 'spine_02': (-12, 0, 0), 'head': (-14, 0, 0), 'hand_r.p': (.08, -.06, .74), 'hand_r': (0, -8, 0), 'hand_l.p': (.02, -.02, .76), 'hand_l': (-150, 0, 0), 'foot_l.p': (.1, -.12, 0), 'foot_r.p': (-.1, .1, 0)})
    r.action('Ultimate_Storm', 44, [(0, B), (8, fold), (16, sky), (30, sky), (44, B)], hit=16, fn=lambda t: {'hand_r': (0, 0, 4*sin(2*pi*t*7)*(.36 < t < .7)), 'head': (0, 0, 3*sin(2*pi*t*7)*(.36 < t < .7))})
    SB = add({'pelvis.p': (0, .02, -.09), 'spine_01': (13, 0, 0), 'spine_02': (14, 0, 0), 'head': (18, 0, 0), 'hand_r.p': (-.1, .06, .04), 'hand_r': (-8, -12, 0), 'hand_l.p': (-.03, -.02, -.02), 'foot_l.p': (.07, -.06, 0), 'foot_r.p': (-.07, .06, 0)})
    r.action('Stun', 40, [(0, SB), (40, SB)], True, fn=lambda t: {'pelvis.p': (.03*sin(2*pi*t), .02*cos(2*pi*t), 0), 'spine_01': (2*cos(2*pi*t), 4*sin(2*pi*t), 0), 'head': (9*cos(2*pi*t-.6), 13*sin(2*pi*t-.6), 0), 'hand_l.p': (.02*sin(2*pi*t-1), .03*cos(2*pi*t), 0)})
    kn = {'pelvis': (-4, 0, 0), 'pelvis.p': (0, -.02, -.38), 'spine_01': (14, 0, 0), 'spine_02': (18, 0, 6), 'head': (24, 0, 0), 'hand_l.p': (-.06, -.06, .06), 'hand_r.p': (0, -.04, .24), 'foot_l.p': (.04, .22, .06), 'foot_r.p': (-.04, .3, .06), 'foot_l': (62, 0, 0), 'foot_r': (62, 0, 0)}
    lie = {'spin': (-87, 0, 0), 'spin.p': (0, .3, -.7), 'head': (12, 0, 18), 'hand_l.p': (.16, .1, .2), 'hand_r.p': (-.16, .12, .1), 'hand_r': (0, -24, 0), 'foot_l.p': (.1, -.06, .06), 'foot_r.p': (-.06, 0, 0), 'foot_l': (10, 0, 16), 'foot_r': (14, 0, -22)}
    r.action('Death', 48, [(0, B), (5, add({'spine_01': (-10, 0, 8), 'spine_02': (-12, 0, 10), 'head': (-14, 0, 0), 'pelvis.p': (0, .08, -.06), 'hand_l.p': (.05, -.1, .2)})), (15, kn), (21, dl(kn, {'spine_02': (24, 0, 6), 'head': (30, 0, 0)})), (32, lie), (35, dl(lie, {'spin': (-82, 0, 0), 'spin.p': (0, .3, -.67)})), (39, lie), (48, lie)])
    return r

# ---------------- the other seven ----------------
def hero(o, seq, melee=False, two=False):
    """shared moves; seq names the pose of Q W E R: throw, slam, burst, sky, lunge, leap, flourish, dance"""
    r = Rig(o, weapon='hand_r', ik=('hand_l', 'hand_r')); long = o.name[3:] in ('Top', 'Travnitsa', 'Lekar')
    B = {'pelvis.p': (0, 0, -.03), 'foot_l.p': (.03, -.08, 0), 'foot_r.p': (-.03, .07, 0), 'foot_l': (0, 0, 8), 'foot_r': (0, 0, -14), 'spine_01': (2, 0, 0), 'hand_l.p': (0, -.03, .04), 'hand_r.p': (-.05, .02, .02)}
    if melee: B.update({'pelvis.p': (0, 0, -.06), 'foot_l.p': (.05, -.13, 0), 'foot_r.p': (-.05, .11, 0), 'spine_01': (6, 0, 0), 'hand_r.p': (0, -.02, .05), 'hand_l.p': (0, -.04, .06)})
    if o.name[3:] == 'Top': B.update({'spine_01': (8, 0, 0), 'spine_02': (9, 0, 0), 'head': (-10, 0, 0)})
    def add(d): return dl(B, d)
    r.action('Idle', 60, [(0, B), (60, B)], True, fn=breathe(1.2 if melee else 1, ('hand_l',)+(('hand_r',) if melee else ()), lambda t: {'hand_l': (4*sin(2*pi*t-.5), 0, 0), 'hand_r': (1.2*sin(2*pi*t), 0, 0)}))
    RB = {'hand_r.p': (-.05, .08, .12), 'hand_r': (24 if not melee else -20, -8, 0), 'hand_l.p': (-.03, .02, .12), 'hand_l': (-24, 0, 0)}
    S_, ln = (.42, 21) if melee else (.3, 13) if long else (.38, 17)
    r.action('Run', 18, [(0, RB), (18, RB)], True, speed=round(2*S_*r.k/(.4*.6)/100, 2), fn=run_cycle(S_, .24 if melee else .18, drop=.08, bob=.033, lean=ln, yaw=10, w=.04, cape=12, arms=lambda t: {'hand_l.p': (0, .2*cos(2*pi*t), -.05*cos(2*pi*t)), 'hand_r.p': (0, -(.18 if melee else .07)*cos(2*pi*t), .02*cos(2*pi*t)), 'hand_r': (4*sin(4*pi*t), 0, 0)}))
    directional(r, dl(RB, {'hand_r': (8, -8, 0)}), lambda t: {'hand_l.p': (0, .07*cos(2*pi*t), .02), 'hand_r.p': (0, -.04*cos(2*pi*t), 0)}, .28, .21, .02)
    st = {'foot_l.p': (.04, -.28, 0), 'foot_r.p': (-.05, .18, .02), 'foot_r': (18, 0, -22)}
    fold = add({'pelvis.p': (0, 0, -.24), 'spine_01': (18, 0, 0), 'spine_02': (20, 0, 0), 'head': (12, 0, 0), 'hand_l.p': (-.2, -.1, .2), 'hand_l': (-50, 0, 0), 'hand_r.p': (.14, -.1, .14)})
    if melee:
        wind = add({'pelvis.p': (0, .07, -.08), 'pelvis': (0, 0, -16), 'spine_01': (-2, 0, -14), 'spine_02': (-6, 0, -22), 'head': (4, 0, 46), 'hand_r.p': (-.02, .2, .5), 'hand_r': (-70, 0, 0), 'hand_l.p': (-.12, -.2, .18), 'hand_l': (-30, 0, 0)})
        cut = add(dl(st, {'pelvis.p': (0, -.16, -.13), 'pelvis': (6, 0, 16), 'spine_01': (12, 0, 16), 'spine_02': (14, 0, 24), 'head': (-20, 0, -48), 'hand_r.p': (.3, -.26, .16), 'hand_r': (52, 0, 34), 'hand_l.p': (.06, .2, .12), 'hand_l': (20 if not two else -60, 0, 0)}))
        K = [(0, B), (6, wind), (10, cut), (14, dl(cut, {'hand_r.p': (.34, -.2, .04)})), (26, B)]
        if two:
            cut2 = add(dl(st, {'pelvis.p': (0, -.18, -.13), 'pelvis': (6, 0, -12), 'spine_01': (12, 0, -14), 'spine_02': (12, 0, -20), 'head': (-20, 0, 40), 'hand_l.p': (-.3, -.26, .2), 'hand_l': (50, 0, -34), 'hand_r.p': (-.02, .14, .2), 'hand_r': (-30, 0, 0)})); K = [(0, B), (6, wind), (10, cut), (15, cut2), (18, cut2), (28, B)]
        r.action('Attack', K[-1][0], K, hit=10)
    else:
        back = add({'pelvis.p': (0, .06, -.05), 'pelvis': (0, 0, -10), 'spine_01': (-4, 0, -10), 'spine_02': (-6, 0, -16), 'head': (6, 0, 34), 'hand_r.p': (0, .14, .26), 'hand_r': (-26, 0, 0), 'hand_l.p': (-.14, -.18, .28), 'hand_l': (-50, 0, 0)})
        jab = add(dl(st, {'pelvis.p': (0, -.12, -.09), 'pelvis': (4, 0, 10), 'spine_01': (10, 0, 12), 'spine_02': (10, 0, 18), 'head': (-16, 0, -38), 'hand_r.p': (.1, -.22, .28), 'hand_r': (36, 0, 0), 'hand_l.p': (.06, .15, .1)}))
        r.action('Attack', 30, [(0, B), (8, back), (13, jab), (17, dl(jab, {'hand_r': (30, 0, 0)})), (30, B)], hit=13)
    pull = add({'pelvis.p': (0, .06, -.08), 'spine_01': (-4, 0, 14), 'spine_02': (-6, 0, 22), 'head': (4, 0, -34), 'hand_l.p': (-.02, .2, .4), 'hand_l': (-80, 0, 0), 'hand_r.p': (.02, -.08, .08)})
    throw = add(dl(st, {'pelvis.p': (0, -.13, -.09), 'spine_01': (9, 0, -14), 'spine_02': (9, 0, -22), 'head': (-14, 0, 36), 'hand_l.p': (-.24, -.34, .42), 'hand_l': (-62, 0, 0), 'hand_r.p': (-.04, .12, .1)}))
    high = add({'pelvis.p': (0, .02, .02), 'spine_01': (-8, 0, 0), 'spine_02': (-10, 0, 0), 'head': (-4, 0, 0), 'hand_r.p': (.12, -.08, .6), 'hand_r': (-6, 0, 0), 'hand_l.p': (-.1, -.14, .56), 'hand_l': (-115, 0, 0), 'foot_l.p': (.05, -.12, .05)})
    slam = add(dl(st, {'pelvis.p': (0, -.08, -.22), 'pelvis': (6, 0, 0), 'spine_01': (16, 0, 0), 'spine_02': (14, 0, 0), 'head': (-24, 0, 0), 'hand_r.p': (.12, -.14, .1), 'hand_r': (-26 if not melee else 30, 0, 0), 'hand_l.p': (-.02, -.12, -.02), 'hand_l': (-10, 20, 0)}))
    burst = add({'pelvis.p': (0, -.04, .01), 'spine_01': (-8, 0, 0), 'spine_02': (-10, 0, 0), 'head': (4, 0, 0), 'hand_l.p': (.12, .02, .34), 'hand_l': (-20, 60, 0), 'hand_r.p': (-.12, .02, .3), 'hand_r': (0, -30, 0), 'foot_l.p': (.08, -.16, 0), 'foot_r.p': (-.08, .14, 0)})
    sky = add({'pelvis.p': (0, .02, -.04), 'spine_01': (-10, 0, 0), 'spine_02': (-12, 0, 0), 'head': (-12, 0, 0), 'hand_r.p': (.08, -.06, .7), 'hand_r': (0 if not melee else -50, -8, 0), 'hand_l.p': (.02, -.02, .72), 'hand_l': (-150, 0, 0), 'foot_l.p': (.1, -.12, 0), 'foot_r.p': (-.1, .1, 0)})
    lunge = add({'pelvis': (14, 0, 0), 'pelvis.p': (0, -.22, -.2), 'spine_01': (14, 0, 0), 'spine_02': (12, 0, 0), 'head': (-30, 0, 0), 'hand_r.p': (.2, -.34, .32), 'hand_r': (56, 0, 20), 'hand_l.p': (-.16, -.34, .3), 'hand_l': (56, 0, -20), 'foot_l.p': (.04, -.46, 0), 'foot_r.p': (-.04, .34, .06), 'foot_r': (42, 0, -10)})
    air = add({'pelvis.p': (0, -.1, .5), 'spine_01': (14, 0, 0), 'spine_02': (10, 0, 0), 'head': (-16, 0, 0), 'hand_r.p': (-.14, .06, .5), 'hand_r': (-40, -40, 0), 'hand_l.p': (.14, .06, .5), 'hand_l': (-20, 80, 0), 'foot_l.p': (.03, .1, .62), 'foot_r.p': (-.03, .2, .52), 'foot_l': (40, 0, 0), 'foot_r': (52, 0, 0), 'cape': (28,)})
    buzz = lambda n: lambda t: {'hand_r': (0, 0, 4*sin(2*pi*t*n)*(.36 < t < .7)), 'head': (0, 0, 3*sin(2*pi*t*n)*(.36 < t < .7))}
    P = {'throw': (26, 10, [(6, pull), (10, throw), (15, throw)], None), 'slam': (36, 16, [(9, high), (11, high), (16, slam), (23, slam)], None), 'burst': (20, 5, [(4, fold), (6, fold), (9, burst), (13, burst)], None), 'sky': (42, 16, [(8, fold), (16, sky), (29, sky)], buzz(7)),
         'lunge': (22, 4, [(3, fold), (7, lunge), (12, lunge)], None), 'leap': (34, 17, [(5, fold), (11, air), (17, slam), (23, slam)], None), 'flourish': (22, 7, [(5, dl(fold, {'pelvis.p': (0, 0, -.1)})), (9, burst), (13, dl(burst, {'hand_r': (0, 300, 0), 'hand_l': (0, -300, 0)})), (16, dl(burst, {'hand_r': (0, 360, 0), 'hand_l': (0, -360, 0)})), (22, dl(B, {'hand_r': (0, 360, 0), 'hand_l': (0, -360, 0)}))], None),
         'dance': (36, 10, [(6, dl(fold, {'spin': (0, 0, -30)})), (22, dl(burst, {'spin': (0, 0, 720), 'pelvis.p': (0, 0, -.06)})), (27, dl(cut, {'spin': (0, 0, 720)}) if melee else sky), (36, dl(B, {'spin': (0, 0, 720)}))], None)}
    for nm, k in zip(('Ability1', 'Ability2', 'Ability3', 'Ultimate'), seq):
        n, h, K, fn = P[k]; r.action(nm, n, [(0, B)]+K+([(n, B)] if K[-1][0] < n else []), hit=h, fn=fn)
    SB = add({'pelvis.p': (0, .02, -.09), 'spine_01': (13, 0, 0), 'spine_02': (14, 0, 0), 'head': (18, 0, 0), 'hand_r.p': (-.08, .05, .04), 'hand_l.p': (-.03, -.02, -.02), 'foot_l.p': (.07, -.06, 0), 'foot_r.p': (-.07, .06, 0)})
    r.action('Stun', 40, [(0, SB), (40, SB)], True, fn=lambda t: {'pelvis.p': (.03*sin(2*pi*t), .02*cos(2*pi*t), 0), 'spine_01': (2*cos(2*pi*t), 4*sin(2*pi*t), 0), 'head': (9*cos(2*pi*t-.6), 13*sin(2*pi*t-.6), 0), 'hand_l.p': (.02*sin(2*pi*t-1), .03*cos(2*pi*t), 0)})
    kn = {'pelvis': (-4, 0, 0), 'pelvis.p': (0, -.02, -.38), 'spine_01': (14, 0, 0), 'spine_02': (18, 0, 6), 'head': (24, 0, 0), 'hand_l.p': (-.06, -.06, .06), 'hand_r.p': (0, -.04, .24), 'foot_l.p': (.04, .22, .06), 'foot_r.p': (-.04, .3, .06), 'foot_l': (62, 0, 0), 'foot_r': (62, 0, 0)}
    lie = {'spin': (-87, 0, 0), 'spin.p': (0, .3, -.68), 'head': (12, 0, 18), 'hand_l.p': (.14, .1, .2), 'hand_r.p': (-.14, .12, .1), 'hand_r': (0, -24, 0), 'foot_l.p': (.1, -.06, .06), 'foot_r.p': (-.06, 0, 0), 'foot_l': (10, 0, 16), 'foot_r': (14, 0, -22)}
    r.action('Death', 48, [(0, B), (5, add({'spine_01': (-10, 0, 8), 'spine_02': (-12, 0, 10), 'head': (-14, 0, 0), 'pelvis.p': (0, .08, -.06), 'hand_l.p': (.05, -.1, .2)})), (15, kn), (21, dl(kn, {'spine_02': (24, 0, 6), 'head': (30, 0, 0)})), (32, lie), (35, dl(lie, {'spin': (-82, 0, 0), 'spin.p': (0, .3, -.65)})), (39, lie), (48, lie)])
    return r
def valun(o):
    r = Rig(o, weapon='hand_r'); B = {'pelvis.p': (0, 0, -.04), 'foot_l.p': (.04, -.06, 0), 'foot_r.p': (-.04, .06, 0), 'spine_01': (4, 0, 0), 'upperarm_l': (-6, 0, 0), 'upperarm_r': (-6, 0, 0)}; add = lambda d: dl(B, d)
    r.action('Idle', 66, [(0, B), (66, B)], True, fn=lambda t: {'pelvis.p': (0, 0, .01*sin(2*pi*t)), 'spine_02': (2.2*sin(2*pi*t-.8), 0, 0), 'head': (0, 0, 6*sin(2*pi*t)), 'upperarm_l': (3*sin(2*pi*t-1), 0, 0), 'upperarm_r': (3*sin(2*pi*t-1.4), 0, 0)})
    sw = lambda k: lambda t: {'upperarm_r': (-k*cos(2*pi*t), 0, 0), 'upperarm_l': (k*cos(2*pi*t), 0, 0), 'pelvis': (0, 4*sin(2*pi*t), 0)}
    r.action('Run', 22, [(0, B), (22, B)], True, speed=round(2*.3*r.k/(.45*22/FPS)/100, 2), fn=run_cycle(.3, .14, stance=.45, drop=.04, bob=.035, lean=14, yaw=11, w=0, pitch=(-8, 18), arms=sw(28)))
    directional(r, B, sw(10), .2, .17, 0); st = {'foot_l.p': (.06, -.22, 0), 'foot_r.p': (-.06, .14, 0)}
    up = add({'pelvis.p': (0, .04, 0), 'spine_01': (-10, 0, 0), 'spine_02': (-14, 0, 0), 'head': (10, 0, 0), 'upperarm_l': (-150, 20, 0), 'upperarm_r': (-150, -20, 0), 'lowerarm_l': (-22, 0, 0), 'lowerarm_r': (-22, 0, 0)}); down = add(dl(st, {'pelvis': (10, 0, 0), 'pelvis.p': (0, -.08, -.14), 'spine_01': (24, 0, 0), 'spine_02': (26, 0, 0), 'head': (-32, 0, 0), 'upperarm_l': (-44, 12, 0), 'upperarm_r': (-44, -12, 0)}))
    side = add({'pelvis': (0, 0, -18), 'spine_01': (-2, 0, -14), 'spine_02': (-4, 0, -26), 'head': (4, 0, 46), 'upperarm_r': (40, -34, 0), 'lowerarm_r': (-40, 0, 0), 'upperarm_l': (-24, 0, 0), 'pelvis.p': (0, .05, -.04)}); punch = add(dl(st, {'pelvis': (6, 0, 18), 'pelvis.p': (0, -.12, -.08), 'spine_01': (10, 0, 16), 'spine_02': (12, 0, 28), 'head': (-14, 0, -48), 'upperarm_r': (-88, 6, 0), 'lowerarm_r': (-6, 0, 0), 'upperarm_l': (30, 0, 0)}))
    r.action('Attack', 34, [(0, B), (10, side), (15, punch), (20, punch), (34, B)], hit=15); r.action('Ability1', 34, [(0, B), (9, up), (11, up), (15, down), (20, down), (34, B)], hit=14)
    curl = add({'pelvis.p': (0, 0, -.16), 'spine_01': (20, 0, 0), 'spine_02': (22, 0, 0), 'head': (10, 0, 0), 'upperarm_l': (-60, -20, 0), 'upperarm_r': (-60, 20, 0), 'lowerarm_l': (-50, 0, 0), 'lowerarm_r': (-50, 0, 0)}); wide = add({'spine_01': (-8, 0, 0), 'spine_02': (-10, 0, 0), 'head': (-6, 0, 0), 'upperarm_l': (-20, -60, 0), 'upperarm_r': (-20, 60, 0), 'lowerarm_l': (-30, 0, 0), 'lowerarm_r': (-30, 0, 0), 'foot_l.p': (.1, -.08, 0), 'foot_r.p': (-.1, .08, 0)})
    r.action('Ability2', 28, [(0, B), (6, curl), (9, curl), (13, wide), (18, wide), (28, B)], hit=8); r.action('Ability3', 34, [(0, B), (7, punch), (11, dl(punch, {'lowerarm_r': (-50, 0, 0)})), (17, up), (21, down), (25, down), (34, B)], hit=9)
    r.action('Ultimate', 60, [(0, B), (9, up), (12, up), (16, down), (23, up), (28, down), (35, up), (38, up), (43, dl(down, {'pelvis.p': (0, -.08, -.24)})), (50, down), (60, B)], hit='16 / 28 / 43')
    SB = add({'pelvis.p': (0, 0, -.1), 'spine_01': (14, 0, 0), 'spine_02': (12, 0, 0), 'head': (16, 0, 0)}); r.action('Stun', 40, [(0, SB), (40, SB)], True, fn=lambda t: {'spine_01': (2*cos(2*pi*t), 4*sin(2*pi*t), 0), 'head': (8*cos(2*pi*t-.6), 12*sin(2*pi*t-.6), 0)})
    lie = {'spin': (-86, 0, 8), 'spin.p': (0, .2, -.42), 'upperarm_l': (0, -46, 0), 'upperarm_r': (0, 46, 0), 'head': (8, 0, 20)}
    r.action('Death', 48, [(0, B), (10, add({'spine_01': (20, 0, 0), 'spine_02': (22, 0, 8), 'head': (20, 0, 0), 'pelvis.p': (0, -.05, -.2)})), (28, dl(lie, {'spin': (-88, 0, 8)})), (32, dl(lie, {'spin': (-80, 0, 8)})), (37, lie), (48, lie)]); return r
SEQ = dict(Lovchiy=(('throw', 'slam', 'burst', 'sky'), True), Lekar=(('throw', 'throw', 'burst', 'sky'),), Rubaka=(('lunge', 'flourish', 'flourish', 'dance'), True, True), Top=(('slam', 'throw', 'burst', 'sky'),), Nochnitsa=(('leap', 'burst', 'throw', 'sky'), True), Travnitsa=(('slam', 'throw', 'slam', 'sky'),))

def monster_golem(o):
    r = Rig(o, weapon='hand_r'); B = {'pelvis.p': (0, 0, -.05), 'foot_l.p': (.05, -.05, 0), 'foot_r.p': (-.05, .05, 0), 'spine_01': (6, 0, 0), 'upperarm_l': (-8, 0, 0), 'upperarm_r': (-8, 0, 0)}; add = lambda d: dl(B, d)
    r.action('Idle', 72, [(0, B), (72, B)], True, fn=lambda t: {'pelvis.p': (0, 0, .012*sin(2*pi*t)), 'spine_02': (2.5*sin(2*pi*t-.8), 0, 0), 'head': (0, 0, 7*sin(2*pi*t)), 'upperarm_l': (3*sin(2*pi*t-1), 0, 0), 'upperarm_r': (3*sin(2*pi*t-1.4), 0, 0)})
    r.action('Run', 28, [(0, B), (28, B)], True, speed=round(2*.3*r.k/(.5*28/FPS)/100, 2), fn=run_cycle(.3, .13, stance=.5, drop=.05, bob=.03, lean=12, yaw=12, w=0, pitch=(-8, 16), arms=lambda t: {'upperarm_r': (-24*cos(2*pi*t), 0, 0), 'upperarm_l': (24*cos(2*pi*t), 0, 0), 'pelvis': (0, 5*sin(2*pi*t), 0)}))
    up = {'pelvis.p': (0, .05, -.02), 'spine_01': (-12, 0, 0), 'spine_02': (-16, 0, 0), 'head': (14, 0, 0), 'upperarm_l': (-150, 22, 0), 'upperarm_r': (-150, -22, 0), 'lowerarm_l': (-24, 0, 0), 'lowerarm_r': (-24, 0, 0)}; hit = {'pelvis': (10, 0, 0), 'pelvis.p': (0, -.08, -.16), 'spine_01': (26, 0, 0), 'spine_02': (28, 0, 0), 'head': (-34, 0, 0), 'upperarm_l': (-46, 14, 0), 'upperarm_r': (-46, -14, 0), 'foot_l.p': (.08, -.2, 0), 'foot_r.p': (-.08, .12, 0)}
    r.action('Attack', 42, [(0, B), (13, add(up)), (15, add(up)), (20, add(hit)), (26, add(hit)), (42, B)], hit=20)
    lie = {'spin': (-86, 0, 8), 'spin.p': (0, .2, -.5), 'upperarm_l': (0, -50, 0), 'upperarm_r': (0, 50, 0), 'head': (8, 0, 20)}
    r.action('Death', 48, [(0, B), (10, add({'spine_01': (20, 0, 0), 'spine_02': (22, 0, 8), 'head': (20, 0, 0), 'pelvis.p': (0, -.05, -.25)})), (28, dl(lie, {'spin': (-88, 0, 8)})), (32, dl(lie, {'spin': (-80, 0, 8)})), (37, lie), (48, lie)]); return r
def monster_sprout(o):
    r = Rig(o, weapon='hand_r'); B = {}
    r.action('Idle', 40, [(0, B), (40, B)], True, fn=lambda t: {'spine_02': (3*sin(2*pi*t), 4*sin(2*pi*t), 0), 'head': (0, 3*sin(2*pi*t-.7), 8*sin(2*pi*t)), 'hat': (4*sin(4*pi*t), 0, 0), 'upperarm_l': (6*sin(2*pi*t), 0, 0), 'upperarm_r': (-6*sin(2*pi*t), 0, 0)})
    r.action('Run', 12, [(0, B), (12, B)], True, speed=round(.36*r.k/(.4*.4)/100, 2), fn=run_cycle(.18, .12, drop=0, bob=.035, lean=16, yaw=14, arms=lambda t: {'upperarm_r': (-34*cos(2*pi*t), 0, 0), 'upperarm_l': (34*cos(2*pi*t), 0, 0), 'hat': (-10+8*sin(4*pi*t), 0, 0)}))
    r.action('Attack', 24, [(0, B), (7, {'spine_01': (-10, 0, 14), 'spine_02': (-10, 0, 20), 'head': (6, 0, -24), 'upperarm_r': (-120, 20, 0), 'upperarm_l': (20, 0, 0), 'pelvis.p': (0, .05, 0)}), (11, {'spine_01': (16, 0, -16), 'spine_02': (16, 0, -24), 'head': (-12, 0, 30), 'upperarm_r': (-46, -10, 0), 'upperarm_l': (30, 0, 0), 'pelvis.p': (0, -.1, -.02), 'foot_l.p': (0, -.1, 0)}), (24, B)], hit=11)
    lie = {'spin': (-88, 0, 12), 'spin.p': (0, .1, -.10), 'upperarm_l': (0, -40, 0), 'upperarm_r': (0, 40, 0)}; r.action('Death', 28, [(0, B), (5, {'spine_02': (22, 0, 0), 'head': (16, 0, 0)}), (14, lie), (17, dl(lie, {'spin': (-78, 0, 12)})), (21, lie), (28, lie)]); return r

sc = lambda n, old, *a: lambda: sculpt.person(n, old, *a)   # sculpted from a picture; the old model gives pose and weapon
BUILD = {'Golem': (sc('Golem', chars.golem), monster_golem), 'Boss': (sc('Boss', lambda: chars.golem(True)), monster_golem), 'Sprout': (sc('Sprout', chars.sprout), monster_sprout), **{'Creep_'+k: (sc('Creep_'+k, lambda k=k: chars.creep(k), 'Creep'), lambda o, k=k: creep(k, o)) for k in chars.KINDS}, 'Captain': (sc('Captain', chars.captain), captain), 'Hunter': (sc('Hunter', chars.hunter), hunter), 'Gromnitsa': (sculpt.gromnitsa, gromnitsa), 'Valun': (sc('Valun', heroes.valun), valun), **{k: (sc(k, heroes.NEW[k]), lambda o, a=a: hero(o, *a)) for k, a in SEQ.items()}}
