"""HUD icons rendered from the models: Art/Icons/*.png"""
from anims import *
from preview import play
OUT = ART+'/Icons'; os.makedirs(OUT, exist_ok=True)
def shoot(name, target, scale, d=(-.55, -1, .32)):
    sc = bpy.context.scene; scene_setup(256, 256, 48); sc.render.film_transparent = True
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = scale; c.clip_end = 9999; o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); sc.camera = o
    d = V(d).normalized(); o.location = V(target)+d*900; o.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    sc.render.image_settings.color_mode = 'RGBA'; sc.render.filepath = f'{OUT}/raw_{name}.png'; bpy.ops.render.render(write_still=True)
    for x in [x for x in bpy.data.objects if x.type in ('LIGHT', 'CAMERA')]: bpy.data.objects.remove(x)
H = {'Captain': [('Ability1_ShieldBash', 10, (15, -25, 95), 150), ('Ability2_HammerSlam', 14, (-5, 0, 155), 210), ('Ability3_WarCry', 20, (-10, 0, 150), 160), ('Ultimate_Whirlwind', 12, (0, 0, 115), 200)],
     'Hunter': [('Ability1_PowerShot', 27, (0, -20, 115), 160), ('Ability2_ArrowRain', 21, (0, 0, 135), 170), ('Ability3_DodgeRoll', 5, (0, -10, 100), 165), ('Ultimate_TripleShot', 15, (0, -20, 130), 135)],
     'Gromnitsa': [('Ability1_Spark', 11, (15, -45, 130), 120), ('Ability2_Pillar', 11, (-15, -10, 175), 170), ('Ability3_Blink', 10, (0, 0, 120), 190), ('Ultimate_Storm', 20, (0, 0, 185), 185)]}
FACE = {'Captain': 172, 'Gromnitsa': 176, 'Lovchiy': 180, 'Lekar': 172, 'Rubaka': 182, 'Top': 176, 'Valun': 170, 'Nochnitsa': 181, 'Travnitsa': 153}; H.update({k: [] for k in FACE if k not in H})   # portraits; skill pictures are painted, see cut_icons.py
if os.environ.get('ONLY') in H: H = {os.environ['ONLY']: H[os.environ['ONLY']]}
def works():
    import build
    for k, (f, t, s, d) in enumerate(((build.barricade, (0, 0, .85), 4.1, (-.35, -1, .45)), (build.logs, (0, 0, .3), 5.0, (-.3, -1, .9)), (build.trail, (0, 0, 1.45), 3.6, (-.25, -1, .18)), (build.trophy, (0, 0, .48), 1.35, (-.2, -1, .25)))):
        reset(); random.seed(7); f(); shoot(f'Work_{k}' if k < 3 else 'Trophy', t, s, d)
if os.environ.get('ONLY') == 'boss': reset(); random.seed(7); mk, an = BUILD['Boss']; r = an(mk()); play(r, r.acts[0]); bpy.context.scene.frame_set(0); shoot('Boss', (0, -20, 330), 260, (-.3, -1, .12)); H = {}
if os.environ.get('ONLY') == 'works': works(); H = {}
for n, L in H.items():
    reset(); random.seed(7); mk, an = BUILD[n]; r = an(mk()); act = {a.name[len(n)+3:]: a for a in r.acts}
    for i, (a, f, t, s) in enumerate(L): play(r, act[a]); bpy.context.scene.frame_set(f); shoot(f'{n}_{i}', t, s)
    play(r, act['Idle']); bpy.context.scene.frame_set(0); shoot(n, (0, -10 if n != 'Valun' else -35, FACE.get(n, 163)), 92 if n != 'Valun' else 150, (-.35, -1, .08 if n != 'Top' else -.3))
    if n == 'Hunter': shoot('Item_2', (0, -5, 22), 72, (-.8, -1, .45))
for i, k in enumerate(('Shield', 'Archer', 'Banner', 'Sword') if len(H) > 1 else ()):
    reset(); random.seed(7); mk, an = BUILD['Creep_'+k]; r = an(mk()); play(r, r.acts[0]); bpy.context.scene.frame_set(0); shoot(f'Wave_{i}', (4, -10, 62 if k != 'Banner' else 82), 118 if k != 'Banner' else 158, (-.2, -1, .15))
for i, (f, tgt, s, d) in enumerate(() if len(H) < 2 else (('SM_Captain_Weapon', None, 1.05, (1, -.6, .5)), ('SM_Captain_Shield', None, 1.35, (.12, -1, .1)))):
    reset(); bpy.ops.import_scene.fbx(filepath=f'{ART}/FBX/{f}.fbx'); o = next(x for x in bpy.data.objects if x.type == 'MESH'); bpy.context.view_layer.update(); b = [o.matrix_world@V(c) for c in o.bound_box]; shoot(f'Item_{i}', sum(b, V())/8, s, d)
