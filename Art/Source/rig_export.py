"""Rigged characters: SK_*.fbx (mesh + skeleton), A_*.fbx (one per animation), MOBA_Characters.blend, preview frames."""
from anims import *
from export import bake
from preview import play, stage
import csv
OUT = ART+'/FBX/Characters'; rows = []
def fbx(objs, path, anim):
    for q in bpy.data.objects: q.select_set(False)
    for q in objs: q.select_set(True)
    bpy.context.view_layer.objects.active = objs[-1]
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH', 'ARMATURE'}, mesh_smooth_type='FACE', use_triangles=True, path_mode='RELATIVE', add_leaf_bones=False,
        bake_anim=anim, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0)
only = os.environ.get('ONLY'); prev = ART+'/Source/_prev/vid'; os.makedirs(prev, exist_ok=True)
for n in (only.split(',') if only else BUILD):
    mk, an = BUILD[n]; reset(); sc = bpy.context.scene; scene_setup(64, 64); random.seed(7); o = mk(); bake(o)
    sc.unit_settings.scale_length = .01; sc.render.fps = FPS; r = an(o); rows += r.info
    d = f'{OUT}/{n}'; os.makedirs(d, exist_ok=True); [r.mesh.data.color_attributes.remove(r.mesh.data.color_attributes[c]) for c in ('Col', 'Mask')]
    r.mesh.hide_render = False; r.arm.name = 'Armature'
    r.arm.data.pose_position = 'REST'; fbx([r.mesh, r.arm], f'{d}/SK_{n}.fbx', False); r.arm.data.pose_position = 'POSE'
    for a in r.acts: play(r, a); sc.frame_start, sc.frame_end = 0, a['length']; fbx([r.arm], f'{d}/{a.name}.fbx', True)
    play(r, r.acts[0]); r.arm.name = 'Armature_'+n
    bpy.ops.wm.save_as_mainfile(filepath=f'{d}/{n}.blend', relative_remap=True)
    if os.environ.get('VIDEO'):
        for l in [x for x in bpy.data.objects if x.type in ('LIGHT', 'CAMERA')]: bpy.data.objects.remove(l)
        stage(r, 480 if 'Creep' not in n else 300); i = 0
        for a in r.acts:
            play(r, a)
            for rep in range({'Run': 3 if 'Creep' not in n else 4, 'Idle': 1}.get(a.name.rsplit('_', 1)[1], 1)):
                for f in range(0, a['length'], 2): sc.frame_set(f); sc.render.filepath = f'{prev}/{n}_{i:04d}_{a.name[len(n)+3:]}.png'; bpy.ops.render.render(write_still=True); i += 1
    print('EXPORTED', n, len(r.acts))
if not only:
    with open(OUT+'/Animations.csv', 'w', newline='') as f:
        w = csv.writer(f); w.writerow(['Name', 'Frames', 'Seconds', 'Loop', 'HitFrame', 'RunSpeed_m_s']); w.writerows(rows)
