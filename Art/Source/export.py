"""Build every model, bake colour to a texture, export FBX for Unreal, render the baked result."""
from lib import *
import json
import env, build, chars
OUT, TEX, REN = ART+'/FBX', ART+'/Textures', ART+'/Renders'
for d in (OUT, TEX, REN): os.makedirs(d, exist_ok=True)

dens = json.load(open(TEX+'/density.json')) if os.path.exists(TEX+'/density.json') else {}
def bake(o, size=2048):
    for x in bpy.data.objects: x.select_set(False)
    o.select_set(True); bpy.context.view_layer.objects.active = o
    if not o.get('uv_ready'):
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=radians(60), island_margin=.0015)
        bpy.ops.object.mode_set(mode='OBJECT')
    name = 'T_'+o.name[3:]+'_BC'; img = bpy.data.images.new(name, size, size)
    for m in o.data.materials:
        n, l = m.node_tree.nodes, m.node_tree.links
        e = n.new('ShaderNodeEmission'); l.new(next(s for s in n[m['out_node']].outputs if s.identifier == m['out_sock']), e.inputs[0])
        l.new(e.outputs[0], next(x for x in n if x.type == 'OUTPUT_MATERIAL').inputs[0])
        t = n.new('ShaderNodeTexImage'); t.image = img; n.active = t; t.select = True
    sc = bpy.context.scene; sc.cycles.samples = 16; sc.render.bake.margin = 6
    others = [x for x in bpy.data.objects if x is not o]
    for x in others: x.hide_render = True
    # relief first, while the full surface shader is still connected (DirectX green, for Unreal)
    nm = bpy.data.images.new(name[:-2]+'N', size, size); nm.colorspace_settings.name = 'Non-Color'
    for m in o.data.materials:
        n, l = m.node_tree.nodes, m.node_tree.links; to = next(x for x in n if x.type == 'OUTPUT_MATERIAL').inputs[0]; em = to.links[0].from_socket
        l.new(next(x for x in n if x.type == 'BSDF_PRINCIPLED').outputs[0], to); n.active.image = nm; m['em'] = em.node.name
    sc.render.bake.normal_g = 'NEG_Y'; bpy.ops.object.bake(type='NORMAL'); nm.filepath_raw = f'{TEX}/{name[:-2]}N.png'; nm.file_format = 'PNG'; nm.save()
    for m in o.data.materials:
        n, l = m.node_tree.nodes, m.node_tree.links; l.new(n[m['em']].outputs[0], next(x for x in n if x.type == 'OUTPUT_MATERIAL').inputs[0]); n.active.image = img
    bpy.ops.object.bake(type='EMIT')
    img.filepath_raw = f'{TEX}/{name}.png'; img.file_format = 'PNG'; img.save()
    # second bake: surface classes
    mk = bpy.data.images.new(name[:-2]+'MK', size//2, size//2); mk.colorspace_settings.name = 'Non-Color'
    for m in o.data.materials:
        n, l = m.node_tree.nodes, m.node_tree.links; a = n.new('ShaderNodeVertexColor'); a.layer_name = 'Mask'; l.new(a.outputs['Color'], next(x for x in n if x.type == 'EMISSION').inputs[0]); n.active.image = mk
    bpy.ops.object.bake(type='EMIT'); mk.filepath_raw = f'{TEX}/{name[:-2]}MK.png'; mk.file_format = 'PNG'; mk.save()
    me = o.data; me.calc_loop_triangles(); uv = me.uv_layers.active.data; A = U = 0
    for t in me.loop_triangles: a, b, c = (uv[i].uv for i in t.loops); A += t.area; U += abs((b-a).cross(c-a))/2
    dens[o.name[3:]] = (A/U)**.5   # metres covered by one UV unit, so detail textures keep a real-world size
    json.dump(dens, open(TEX+'/density.json', 'w'), indent=1)
    idx = [p.material_index if p.material_index < len(MATS) else 0 for p in o.data.polygons]; [idx.__setitem__(i, 2) for i in o.get('glowfaces', [])]; o.data.materials.clear()  # clear() resets face indices; sculpted parts bring extra slots
    for k in MATS:
        m = bpy.data.materials.new(f'M_{o.name[3:]}_{k}'); m.use_nodes = True; n, l = m.node_tree.nodes, m.node_tree.links
        p = next(x for x in n if x.type == 'BSDF_PRINCIPLED'); t = n.new('ShaderNodeTexImage'); t.image = img
        l.new(t.outputs[0], p.inputs['Base Color']); setup(p, k)
        if k == 'Glow': l.new(t.outputs[0], p.inputs['Emission Color'])
        o.data.materials.append(m)
    o.data.polygons.foreach_set('material_index', idx); o.data.update()
    for i in bpy.data.materials[:]:
        if i.name.startswith('src_'): bpy.data.materials.remove(i)

def split(o):
    """Weapon and Shield become separate meshes sharing the model origin."""
    out = [o]; parts = list(o['parts'])
    for w in ('Weapon', 'Shield'):
        if w not in parts: continue
        c = o.copy(); c.data = o.data.copy(); c.name = c.data.name = f'{o.name}_{w}'; bpy.context.scene.collection.objects.link(c); out.append(c)
    keep = {id(x): ({parts.index(x.name.rsplit('_', 1)[1])} if x is not o else {i for i, p in enumerate(parts) if p not in ('Weapon', 'Shield')}) for x in out}
    for x in out:
        bm = bmesh.new(); bm.from_mesh(x.data); g = bm.faces.layers.int['grp']
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[g] not in keep[id(x)]], context='FACES')
        used = sorted({f.material_index for f in bm.faces})
        for f in bm.faces: f.material_index = used.index(f.material_index)
        bm.to_mesh(x.data); bm.free(); ms = [x.data.materials[i] for i in used]
        idx = [p.material_index for p in x.data.polygons]; x.data.materials.clear()
        for m in ms: x.data.materials.append(m)
        x.data.polygons.foreach_set('material_index', idx); x.data.update()
        for c in ('Col', 'Mask'): x.data.color_attributes.remove(x.data.color_attributes[c])
    return out

def fbx(x):
    for q in bpy.data.objects: q.select_set(False)
    x.hide_render = False; x.select_set(True); bpy.context.view_layer.objects.active = x
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{x.name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_triangles=True, path_mode='RELATIVE', add_leaf_bones=False, bake_anim=False)

def drop(o, part):
    """delete one named part from a model"""
    if part not in o['parts']: return
    k = list(o['parts']).index(part); bm = bmesh.new(); bm.from_mesh(o.data); g = bm.faces.layers.int['grp']
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[g] == k], context='FACES'); bm.to_mesh(o.data); bm.free()

def main():
    reset(); scene_setup(64, 64)
    for q in bpy.data.objects[:]: bpy.data.objects.remove(q)
    sets = {'Buildings': [build.tower, build.throne], 'Works': [build.barricade, build.logs, build.trail, build.spot, build.trophy],
            'Creeps': [lambda k=k: chars.creep(k) for k in chars.KINDS], 'Heroes': [chars.captain, chars.hunter, chars.gromnitsa]}
    if os.environ.get('ONLY'): sets = {k: v for k, v in sets.items() if k in os.environ['ONLY'].split(',')}
    done = {}
    for s, fs in sets.items():
        done[s] = []
        for f in fs: random.seed(7); o = f(); bake(o); drop(o, 'Arrow'); done[s].append(o)
    views = {}
    for s, os_ in done.items():
        for o in os_:
            full = o.copy(); full.data = o.data.copy(); full.name = 'full_'+o.name; bpy.context.scene.collection.objects.link(full); views.setdefault(s, []).append(full)
            for x in split(o): fbx(x)
    def shot(objs, name, w):
        for l in [x for x in bpy.data.objects if x.type in ('LIGHT', 'CAMERA')]: bpy.data.objects.remove(l)
        for x in bpy.data.objects: x.hide_render = True
        sheet_render(objs, f'{REN}/{name}.png', w)
    for o in views.get('Buildings', [])+views.get('Works', [])+views.get('Heroes', []): shot([[o]], o.name[8:], 2000)
    if 'Creeps' in views: shot([views['Creeps']], 'Creeps', 2000)
    for o in views.get('Creeps', []): shot([[o]], o.name[8:], 1600)
    for o in [x for v in views.values() for x in v]: bpy.data.objects.remove(o)
    for l in [x for x in bpy.data.objects if x.type in ('LIGHT', 'CAMERA')]: bpy.data.objects.remove(l)
    x0 = 0
    for v in done.values():
        for o in v:
            x0 += o.dimensions.x/2
            for q in bpy.data.objects:
                if q.name == o.name or q.name in (o.name+'_Weapon', o.name+'_Shield'): q.location.x = x0; q.hide_render = False
            x0 += o.dimensions.x/2+1
    if os.environ.get('ONLY'): return
    bpy.ops.wm.save_as_mainfile(filepath=ART+'/MOBA_Models.blend', relative_remap=True)
    bpy.ops.file.make_paths_relative(); bpy.ops.wm.save_mainfile()

    # self-check: every FBX re-imports with the right scale, one UV set and its texture
    bad = 0
    for f in sorted(os.listdir(OUT)):
        if not f.endswith('.fbx'): continue
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f'{OUT}/{f}')
        o = [x for x in bpy.data.objects if x.type == 'MESH']; ok = len(o) == 1 and len(o[0].data.uv_layers) == 1 and len(o[0].data.polygons) > 0
        tx = all(any(n.type == 'TEX_IMAGE' and n.image and n.image.size[0] for n in m.node_tree.nodes) for m in o[0].data.materials)
        bad += not (ok and tx); print('CHECK', f, 'OK' if ok and tx else 'BAD', len(o[0].data.polygons), 'tris', [round(q, 2) for q in o[0].dimensions], [m.name for m in o[0].data.materials])
    assert not bad

if __name__ == '__main__': main()
