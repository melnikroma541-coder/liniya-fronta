"""numeric checks on every animation"""
from anims import *
def verts(r):
    dg = bpy.context.evaluated_depsgraph_get(); e = r.mesh.evaluated_get(dg); m = e.to_mesh(); a = np.empty(len(m.vertices)*3, np.float32); m.vertices.foreach_get('co', a); e.to_mesh_clear(); return a.reshape(-1, 3)
for n, (mk, an) in BUILD.items():
    reset(); random.seed(7); r = an(mk()); names = [g.name for g in r.mesh.vertex_groups]
    dom = np.array([max(v.groups, key=lambda g: g.weight).group for v in r.mesh.data.vertices]); wsum = [sum(g.weight for g in v.groups) for v in r.mesh.data.vertices]
    print('RIG', n, 'bones', len(r.names), 'weights ok', round(min(wsum), 3), round(max(wsum), 3), 'max influences', max(len(v.groups) for v in r.mesh.data.vertices))
    for a in r.acts:
        r.arm.animation_data.action = a; r.arm.animation_data.action_slot = a.slots[0]; worst = {}; gap = 0; first = None
        for f in range(0, a['length']+1):
            bpy.context.scene.frame_set(f); c = verts(r)
            if f == 0: first = c.copy()
            for i in np.unique(dom[c[:, 2] < -2]):
                z = c[dom == i][:, 2].min()
                if z < worst.get(names[i], (0,))[0]: worst[names[i]] = (round(float(z), 1), f)
            pb = r.arm.pose.bones
            for q in 'lr': gap = max(gap, (pb['lowerarm_'+q].matrix@V((0, pb['lowerarm_'+q].length, 0))-pb['hand_'+q].matrix.translation).length)
        seam = float(np.abs(c-first).max()); lo = a.name.rsplit('_', 1)[1]
        aim = ''
        if 'arrow' in pb and lo in ('Attack', 'PowerShot', 'ArrowRain', 'TripleShot'):
            f = {'Attack': 11, 'PowerShot': 28, 'ArrowRain': 22, 'TripleShot': 15}[lo]; bpy.context.scene.frame_set(f); m = pb['arrow'].matrix@r.rest['arrow'].inverted(); d = (m.to_3x3()@(r.h['weapon']-r.h['string'])).normalized(); aim = 'aim '+str([round(x, 2) for x in d])
        print(' ', a.name, 'returns to start' if seam < .1 else f'ends off start {seam:.1f}', 'wrist gap %.1f' % gap, aim, 'UNDER '+str(worst) if worst else '')
