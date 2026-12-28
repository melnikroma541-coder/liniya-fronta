"""Forged HUD panels rendered to Art/UI/*.png at 2x. Coordinates are HUD pixels from the top-left corner."""
from lib import *
OUT = ART+'/UI'
def mat(name, col, metal, rough, bump=.25, scale=30, var=.35, coat=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links; p = next(x for x in n if x.type == 'BSDF_PRINCIPLED'); g = n.new('ShaderNodeTexCoord')
    a = n.new('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = scale*.12; a.inputs['Detail'].default_value = 8; b = n.new('ShaderNodeTexNoise'); b.inputs['Scale'].default_value = scale; b.inputs['Detail'].default_value = 6
    for x in (a, b): l.new(g.outputs['Object'], x.inputs['Vector'])
    r = n.new('ShaderNodeMapRange'); r.inputs[1].default_value = .3; r.inputs[2].default_value = .7; r.inputs[3].default_value = 1-var; r.inputs[4].default_value = 1+var*.6; l.new(a.outputs[0], r.inputs[0]); ao = n.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = .16
    m1 = n.new('ShaderNodeMath'); m1.operation = 'MULTIPLY'; l.new(r.outputs[0], m1.inputs[0]); l.new(ao.outputs['AO'], m1.inputs[1]); v = n.new('ShaderNodeVectorMath'); v.operation = 'SCALE'; v.inputs[0].default_value = tuple(col); l.new(m1.outputs[0], v.inputs['Scale']); l.new(v.outputs[0], p.inputs['Base Color'])
    rr = n.new('ShaderNodeMapRange'); rr.inputs[1].default_value = .3; rr.inputs[2].default_value = .7; rr.inputs[3].default_value = rough-.12; rr.inputs[4].default_value = rough+.18; l.new(b.outputs[0], rr.inputs[0]); l.new(rr.outputs[0], p.inputs['Roughness'])
    bu = n.new('ShaderNodeBump'); bu.inputs['Strength'].default_value = bump; bu.inputs['Distance'].default_value = .02; l.new(b.outputs[0], bu.inputs['Height']); l.new(bu.outputs[0], p.inputs['Normal']); p.inputs['Metallic'].default_value = metal; return m
class Art:
    def __init__(s, w, h):
        reset(); s.w, s.h = w, h; s.m = dict(iron=mat('iron', hexc('282a2f'), 1, .5, .13, 70), steel=mat('steel', hexc('70747c'), 1, .34, .12, 60), brass=mat('brass', hexc('b98a3e'), 1, .30, .12, 60), dark=mat('dark', hexc('15171b'), .2, .7, .5, 60), leather=mat('leather', hexc('1a110c'), 0, .6, .5, 90), teal=mat('teal', hexc('0f6f66'), .1, .28, .1), ivory=mat('ivory', hexc('e2d3ae'), 0, .45, .1))
    def add(s, bm, m, bev=.015, seg=2):
        me = bpy.data.meshes.new('u'); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); me.materials.append(s.m[m]); o = bpy.data.objects.new('u', me); bpy.context.scene.collection.objects.link(o)
        if bev: b = o.modifiers.new('b', 'BEVEL'); b.width = bev; b.segments = seg; b.angle_limit = radians(28)
        return o
    def poly(s, pts, y0, y1, m, bev=.015): return s.add(T(0, -y0, 0) and (lambda b: (b.transform(T(0, -y0, 0)), b)[1])(plate([(x/100, -y/100) for x, y in pts], y1-y0)), m, bev)
    def rect(s, x, y, w, h, y0, y1, m, bev=.015, cut=0):
        c = cut; p = [(x+c, y), (x+w-c, y), (x+w, y+c), (x+w, y+h-c), (x+w-c, y+h), (x+c, y+h), (x, y+h-c), (x, y+c)] if c else [(x, y), (x+w, y), (x+w, y+h), (x, y+h)]; return s.poly(p, y0, y1, m, bev)
    def frame(s, x, y, w, h, t, y0, y1, m, bev=.012, cut=0):
        """mitred frame around the rectangle (outside of it)"""
        def ring_(e): c = cut*(1 if e else .6); X, Y, W, H = x-e, y-e, w+2*e, h+2*e; return [(X+c, Y), (X+W-c, Y), (X+W, Y+c), (X+W, Y+H-c), (X+W-c, Y+H), (X+c, Y+H), (X, Y+H-c), (X, Y+c)] if cut else [(X, Y), (X+W, Y), (X+W, Y+H), (X, Y+H)]
        a, b = ring_(t), ring_(0); n = len(a)
        for i in range(n): j = (i+1) % n; s.poly([a[i], a[j], b[j], b[i]], y0, y1, m, bev)
    def rivet(s, x, y, r=5, m='brass', y0=.1): s.add((lambda b: (b.transform(T(x/100, -y0, -y/100)@R('X', 90)), b)[1])(lathe([(r/100, 0), (r/100, r/200), (r*.7/100, r*.85/100), (r*.2/100, r/100)], 14)), m, 0)
    def slot(s, x, y, w, h, t=5): s.rect(x, y, w, h, -.10, -.02, 'dark', 0); s.frame(x, y, w, h, t, -.02, .13, 'brass', .014)
    def disc(s, x, y, r, y0, y1, m, r2=0):
        prof = [(r/100, 0), (r/100, y1-y0)] if not r2 else None
        b = lathe(prof, 48) if prof else hoop([(r2/100, 0), (r/100, 0), (r/100, y1-y0), (r2/100, y1-y0)], 48); b.transform(T(x/100, -y0, -y/100)@R('X', 90)); return s.add(b, m, .014)
    def emblem(s, x, y, k, y0, m='ivory'): b = plate([(a*k/100, c*k/100) for a, c in EMBLEM], .05); b.transform(T(x/100, -y0, -y/100)); s.add(b, m, .008)
    def base(s, x, y, w, h, cut=16, rivets=True):
        s.rect(x+4, y+4, w-8, h-8, -.16, 0, 'iron', .02, cut); s.frame(x+9, y+9, w-18, h-18, 8, -.05, .10, 'steel', .02, cut); s.frame(x+12, y+12, w-24, h-24, 2.5, .0, .14, 'brass', .008, cut)
        if rivets:
            for a in (x+22, x+w-22):
                for b in (y+22, y+h-22): s.rivet(a, b, 5.5, 'brass', .02)
    def render(s, name, hole=None):
        sc = bpy.context.scene; scene_setup(s.w*2, s.h*2, 96); sc.render.film_transparent = True; sc.render.image_settings.color_mode = 'RGBA'; c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.sensor_fit = 'HORIZONTAL'; c.ortho_scale = s.w/100; o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); o.location = (s.w/200, -30, -s.h/200); o.rotation_euler = (pi/2, 0, 0); sc.camera = o
        for x in [x for x in bpy.data.objects if x.type == 'LIGHT']: bpy.data.objects.remove(x)
        for e, rot, col in ((3.4, (38, -28, 0), (1, .9, .75)), (1.1, (70, 40, 0), (.6, .8, 1))): L_ = bpy.data.lights.new('s', 'SUN'); L_.energy = e; L_.color = col; L_.angle = .2; q = bpy.data.objects.new('s', L_); q.rotation_euler = [radians(a) for a in rot]; sc.collection.objects.link(q)
        # softboxes for metal reflections
        for x, z, e in ((.2, 1.2, 260), (.8, 1.0, 160)): L_ = bpy.data.lights.new('a', 'AREA'); L_.energy = e*s.w/600; L_.size = 5; L_.size_y = .8; L_.shape = 'RECTANGLE'; q = bpy.data.objects.new('a', L_); q.location = (s.w/100*x, -4.5, z*2.4); q.rotation_euler = (radians(52), 0, 0); sc.collection.objects.link(q)
        next(n for n in sc.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[1].default_value = .22; sc.render.filepath = f'{OUT}/{name}.png'; bpy.ops.render.render(write_still=True)

def main_panel():
    a = Art(1240, 200); a.base(90, 26, 1146, 172, 18); a.rect(196, 40, 252, 146, -.02, .015, 'leather', .01, 6)
    # portrait block stands proud of the panel
    a.rect(2, 2, 184, 196, -.12, .20, 'iron', .03, 26); a.frame(8, 8, 172, 184, 5, .17, .29, 'brass', .02, 22); a.rect(18, 14, 150, 150, .19, .21, 'dark', 0); a.frame(18, 14, 150, 150, 6, .18, .32, 'brass', .014); a.disc(93, 172, 24, .20, .36, 'brass'); a.disc(93, 172, 19, .35, .38, 'dark')
    for x, y in ((18, 182), (168, 182)): a.rivet(x, y, 6, 'steel', .20)
    for y, h in ((46, 30), (82, 22), (110, 12)): a.slot(202, y, 240, h, 3.5)
    a.slot(202, 134, 112, 44, 3.5)
    for i in range(4): a.slot(466+i*112, 44, 100, 100, 6)
    for i in range(3): a.rivet(578+i*112-6, 170, 4, 'brass', .02)
    a.rect(912, 38, 4, 150, -.02, .1, 'brass', .01)
    for r in range(2):
        for c in range(3): a.slot(926+c*102, 40+r*76, 58, 58, 4)
    b = [(620, 26), (760, 26), (738, 8), (706, 0), (674, 0), (642, 8)]; a.poly(b, -.08, .12, 'iron', .02); a.poly([(646, 24), (734, 24), (722, 12), (704, 5), (676, 5), (658, 12)], .1, .15, 'teal', .01); a.emblem(690, 16, 9, .14)
    a.render('Main')
def map_frame():
    a = Art(300, 300); x, y, w, h = 20, 20, 260, 260
    a.frame(x, y, w, h, 13, -.12, .06, 'iron', .025, 0); a.frame(x, y, w, h, 4, .0, .14, 'brass', .012)
    for cx, cy, sx, sy in ((x, y, 1, 1), (x+w, y, -1, 1), (x, y+h, 1, -1), (x+w, y+h, -1, -1)):
        a.poly([(cx-17*sx, cy-17*sy), (cx+32*sx, cy-17*sy), (cx+18*sx, cy-2*sy), (cx-2*sx, cy+18*sy), (cx-17*sx, cy+32*sy)], .02, .16, 'steel', .016); a.rivet(cx-5*sx, cy-5*sy, 6, 'brass', .15)
    a.render('MapFrame')
def top_bar():
    a = Art(580, 104); a.base(40, 12, 500, 62, 14, False)
    for x in (6, 500): a.rect(x, 4, 74, 84, -.05, .20, 'iron', .025, 10); a.rect(x+7, 10, 60, 60, .19, .21, 'dark', 0); a.frame(x+7, 10, 60, 60, 5, .18, .31, 'brass', .014)
    for x in (92, 352): a.slot(x, 26, 136, 16, 3)
    a.disc(290, 50, 50, -.08, .20, 'iron'); a.disc(290, 50, 48, .18, .32, 'brass', 41); a.disc(290, 50, 42, .18, .24, 'dark')
    for i in range(12): t = 2*pi*i/12; a.rivet(290+44.5*cos(t), 50+44.5*sin(t), 2.6, 'steel', .31)
    a.render('Top')
def top5():
    a = Art(740, 96); a.base(4, 2, 732, 72, 14, False)
    for i in range(5):
        for x in (14+i*58, 440+i*58): a.slot(x, 10, 48, 48, 3)
    a.disc(370, 46, 46, -.08, .20, 'iron'); a.disc(370, 46, 44, .18, .32, 'brass', 38); a.disc(370, 46, 39, .18, .24, 'dark')
    for i in range(12): t = 2*pi*i/12; a.rivet(370+41*cos(t), 46+41*sin(t), 2.4, 'steel', .31)
    a.render('Top5')
def plates():
    a = Art(250, 104); a.base(0, 0, 250, 104, 12, False); a.render('Stat')
    a = Art(420, 154); a.base(0, 0, 420, 154, 18); a.render('Button')
    a = Art(760, 62); a.rect(3, 3, 754, 56, -.1, 0, 'leather', .015, 12); a.frame(7, 7, 746, 48, 4, -.02, .08, 'brass', .012, 11); a.render('Tip')
    a = Art(900, 120); a.poly([(60, 60), (140, 24), (760, 24), (840, 60), (760, 96), (140, 96)], -.1, .02, 'iron', .02); a.poly([(84, 60), (148, 31), (752, 31), (816, 60), (752, 89), (148, 89)], .0, .06, 'leather', .015)
    for p in ([(60, 60), (140, 24), (760, 24), (840, 60), (816, 60), (752, 31), (148, 31), (84, 60)], [(60, 60), (84, 60), (148, 89), (752, 89), (816, 60), (840, 60), (760, 96), (140, 96)]): a.poly(p, .02, .13, 'brass', .014)
    for x in (40, 860): a.disc(x, 60, 20, -.05, .12, 'brass'); a.disc(x, 60, 14, .1, .16, 'teal')
    a.render('Title')
if __name__ == '__main__':
    for f in (os.environ.get('ONLY') or 'main_panel,map_frame,top5,plates').split(','): globals()[f]()
