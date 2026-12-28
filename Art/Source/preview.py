"""contact sheets: blender ... preview.py ; env ONLY=Captain,Hunter  STEPS=6"""
from anims import *
def stage(r, w=260):
    sc = bpy.context.scene; scene_setup(w, w, 8); sc.render.use_persistent_data = True
    H = r.mesh.dimensions.z; c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = H*1.75; c.clip_end = 9999; o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); sc.camera = o
    d = V((-.62, -1, .5)).normalized(); o.location = V((0, -H*.12, H*.5))+d*900; o.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    me = bpy.data.meshes.new('fl'); me.from_pydata([(-900, -900, 0), (900, -900, 0), (900, 900, 0), (-900, 900, 0)], [], [(0, 1, 2, 3)]); f = bpy.data.objects.new('fl', me); sc.collection.objects.link(f); return sc
def play(r, a):
    r.arm.animation_data.action = a; r.arm.animation_data.action_slot = a.slots[0]
if __name__ == '__main__':
    steps = int(os.environ.get('STEPS', 7)); out = ART+'/Source/_prev'; os.makedirs(out, exist_ok=True)
    for n in (os.environ.get('ONLY') or ','.join(BUILD)).split(','):
        reset(); random.seed(7); mk, an = BUILD[n]; r = an(mk()); sc = stage(r)
        for i, a in enumerate(r.acts):
            play(r, a)
            for k in range(steps):
                sc.frame_set(round(a['length']*k/(steps-1))); sc.render.filepath = f'{out}/{n}_{i:02d}_{k}.png'; bpy.ops.render.render(write_still=True)
        print('DONE', n, len(r.acts))
