"""Imports Art/FBX, builds materials and the Lane map. Re-run after changing art:
UnrealEditor-Cmd MOBA.uproject -run=pythonscript -script=Tools/make_content.py"""
import unreal, os, glob, math, random
ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); SRC = ROOT+'Art/FBX'
EAL, MEL, AT = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
E = unreal
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
def log(*a): unreal.log_warning('MOBA_CONTENT '+' '.join(map(str, a)))

def make(path, cls, factory):
    if EAL.does_asset_exist(path): EAL.delete_asset(path)
    d, n = path.rsplit('/', 1); return AT.create_asset(n, d, cls, factory)
def node(m, cls, **kw):
    e = MEL.create_material_expression(m, cls)
    for k, v in kw.items(): e.set_editor_property(k, v)
    return e
def custom(m, code, out, **ins):
    c = node(m, E.MaterialExpressionCustom, code=code, output_type=out); arr = []
    for n in ins: i = E.CustomInput(); i.set_editor_property('input_name', n); arr.append(i)
    c.set_editor_property('inputs', arr)
    for n, (e, p) in ins.items(): assert MEL.connect_material_expressions(e, p, c, n), n
    return c
F1, F3 = E.CustomMaterialOutputType.CMOT_FLOAT1, E.CustomMaterialOutputType.CMOT_FLOAT3
P = E.MaterialProperty
def scalar(m, n, v): return node(m, E.MaterialExpressionScalarParameter, parameter_name=n, default_value=v)
def finish(m): MEL.recompile_material(m); EAL.save_loaded_asset(m)

def tex(m, asset, param=None, sampler=None, uv=None):
    t = node(m, E.MaterialExpressionTextureSampleParameter2D, parameter_name=param) if param else node(m, E.MaterialExpressionTextureSample)
    t.set_editor_property('texture', E.load_asset(asset)); 
    if sampler: t.set_editor_property('sampler_type', sampler)
    if uv: MEL.connect_material_expressions(uv[0], uv[1], t, 'UVs')
    return t
def tobj(m, asset, normal=False, linear=False):
    """texture handed to a Custom node, which samples it itself"""
    t = node(m, E.MaterialExpressionTextureObject, texture=E.load_asset(asset)); t.set_editor_property('sampler_type', E.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else E.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if linear else E.MaterialSamplerType.SAMPLERTYPE_COLOR); return (t, '')
def outs(m, **k):
    P_ = dict(base=P.MP_BASE_COLOR, normal=P.MP_NORMAL, rough=P.MP_ROUGHNESS, metal=P.MP_METALLIC, em=P.MP_EMISSIVE_COLOR, mask=P.MP_OPACITY_MASK, sss=P.MP_SUBSURFACE_COLOR, wpo=P.MP_WORLD_POSITION_OFFSET, spec=P.MP_SPECULAR, ao=P.MP_AMBIENT_OCCLUSION)
    for n, e in k.items(): e = e if isinstance(e, tuple) else (e, ''); assert MEL.connect_material_property(e[0], e[1], P_[n]), n
NRM, T = E.MaterialSamplerType.SAMPLERTYPE_NORMAL, '/Game/Textures/Tile/'

def tiles():
    k = 0
    for f in sorted(glob.glob(ROOT+'Art/Textures/Tile/*.png'))+[ROOT+'Art/Nature/T_Bark_01_C.png', ROOT+'Art/Nature/T_Bark_01_N.png']+sorted(glob.glob(ROOT+'Art/Textures/*_MK.png')):
        for a in imp(f, '/Game/Textures/Tile' if '_MK' not in f else '/Game/Textures'):
            k += 1; n = a.get_name()
            if n.endswith('_N') and n != 'Leaves_N': a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_NORMALMAP)
            elif n.endswith('_MK') or n in ('Vary', 'Leaves_N', 'Splat'): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_MASKS)
            else: a.set_editor_property('srgb', True)
            if 'Leaves' in n: a.set_editor_property('alpha_coverage_thresholds', E.Vector4(0, 0, 0, .4))
            if 'Bark' in n: a.set_editor_property('max_texture_size', 1024)
            EAL.save_loaded_asset(a)
    log('tiles', k)

WIND = 'float2 q=w.xy/900+t*float2(.35,.2); float g=.55+.45*sin(q.x*3.1+sin(q.y*2.3)); float a=t*k+dot(w.xy,float2(.013,.017)); return float3(g*(sin(a)+.6),g*(.6*sin(a*1.31+1)+.35),-.25*g*abs(sin(a)))*amp*v;'
def wind(m, amp, k):
    vc = node(m, E.MaterialExpressionVertexColor); return custom(m, WIND, F3, w=(node(m, E.MaterialExpressionWorldPosition), ''), t=(node(m, E.MaterialExpressionTime), ''), v=(vc, 'R'), amp=(node(m, E.MaterialExpressionConstant, r=amp), ''), k=(node(m, E.MaterialExpressionConstant, r=k), ''))
def new(name, **props):
    m = make('/Game/Materials/'+name, E.Material, E.MaterialFactoryNew())
    for k, v in props.items(): m.set_editor_property(k, v)
    return m

def unit():
    """the material of every hero, creep and building; rebuilt in place so its instances keep their parent"""
    path = '/Game/Materials/M_Unit'
    if EAL.does_asset_exist(path): m = E.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = new('M_Unit', used_with_skeletal_mesh=True)
    t = tex(m, '/Game/Textures/T_Captain_BC', 'Tex'); mk = tex(m, '/Game/Textures/T_Captain_MK', 'Mask', E.MaterialSamplerType.SAMPLERTYPE_MASKS)
    leaf = scalar(m, 'TeamLeaf', 0); amt, fl, glow, tile = scalar(m, 'TeamAmt', 0), scalar(m, 'Flash', 0), scalar(m, 'Glow', 0), scalar(m, 'Tile', 20)
    uv = custom(m, 'return uv*s;', E.CustomMaterialOutputType.CMOT_FLOAT2, uv=(node(m, E.MaterialExpressionTextureCoordinate), ''), s=(tile, ''))
    dn = [tex(m, T+x, sampler=NRM, uv=(uv, '')) for x in ('Cloth_N', 'Leather_N', 'Metal_N', 'Stone_N')]; va = tex(m, T+'Vary', sampler=E.MaterialSamplerType.SAMPLERTYPE_MASKS, uv=(uv, ''))
    W = 'float st=min(k.r,k.g), cl=k.r-st, le=k.g-st, me=k.b; '
    rel = tex(m, '/Engine/EngineMaterials/DefaultNormal', 'Relief', NRM)   # baked folds, dents and scratches of this model
    nrm = custom(m, W+'float2 n=c.xy*cl*.8+l.xy*le*1.0+s.xy*me*.6+r.xy*st*1.1; return normalize(float3(n+b.xy*1.3,max(b.z,.2)));', F3, b=(rel, 'RGB'), k=(mk, 'RGB'), c=(dn[0], 'RGB'), l=(dn[1], 'RGB'), s=(dn[2], 'RGB'), r=(dn[3], 'RGB'))
    # teal and cyan become the enemy red; everything else keeps its colour
    col = custom(m, 'float t=min(c.g,c.b); float k=max(saturate((t-c.r*1.35)*14), d*saturate((t/(c.r+.003)-1.25)*4))*a; float l=dot(c,float3(.3,.5,.4)); return lerp(c, lerp(float3(.55,.035,.025)*l*4.2, float3(1,.35,.06)*l*1.5, g), k);', F3, c=(t, 'RGB'), a=(amt, ''), g=(glow, ''), d=(scalar(m, 'TeamDark', 0), ''))
    # a red-side Hunter wears autumn leaves
    col = custom(m, 'float k=saturate((c.g-max(c.r*1.12,c.b*1.5))*26)*a; return lerp(c, float3(.62,.075,.02)*dot(c,float3(.3,.6,.1))*2.6, k);', F3, c=(col, ''), a=(leaf, ''))
    base = custom(m, W+'c*=lerp(1,.62+.62*v.r,.75*(1-g)); c*=lerp(1,.8+.4*v.g,st+le*.6); c=lerp(c,c*1.75*(.8+.35*v.b),me); return lerp(c,float3(1,.95,.85),saturate(f))*(1-g*.7);', F3, k=(mk, 'RGB'), c=(col, ''), v=(va, 'RGB'), f=(fl, ''), g=(glow, ''))
    em = custom(m, 'return c*g*3.2+c*(1-g)*.02+float3(1,.9,.7)*f*.3;', F3, c=(col, ''), f=(fl, ''), g=(glow, ''))
    ro = custom(m, W+'float pl=1-max(max(k.r,k.g),me); return clamp(cl*.93+le*(.5+.25*v.g)+st*(.78+.18*v.g)+me*(.24+.34*v.r+.12*v.g)+pl*(.46+.3*v.g),.12,1);', F1, k=(mk, 'RGB'), v=(va, 'RGB'))
    mask = custom(m, 'float2 p=Parameters.SvPosition.xy; return step(frac(52.9829*frac(dot(p,float2(.06711056,.00583715)))), f)-.001;', F1, f=(scalar(m, 'Fade', 1.01), ''))
    outs(m, base=base, em=em, normal=nrm, rough=ro, metal=custom(m, 'return b*.9;', F1, b=(mk, 'B')), mask=mask); finish(m); log('M_Unit')
def materials():
    unit()
    m = new('M_Rock', tangent_space_normal=False)
    TRI = 'float3 b=pow(abs(n),4); b/=b.x+b.y+b.z; float3 p=w/330; float2 ux=p.yz, uy=p.xz, uz=p.xy; '
    inp = lambda: dict(w=(node(m, E.MaterialExpressionWorldPosition), ''), n=(node(m, E.MaterialExpressionVertexNormalWS), ''))
    MOSS = 'float mo=smoothstep(.45,.8,n.z+(Texture2DSample(V,VSampler,w.xy/500).g-.5)*.9); '
    outs(m, base=custom(m, TRI+MOSS+'float3 c=Texture2DSample(C,CSampler,ux).rgb*b.x+Texture2DSample(C,CSampler,uy).rgb*b.y+Texture2DSample(C,CSampler,uz).rgb*b.z; c*=.65+.7*Texture2DSample(V,VSampler,p.xz*.23+p.y*.1).r; c*=lerp(.5,1,saturate(w.z/90)); float3 g=Texture2DSample(G,GSampler,w.xy/210).rgb*1.25; return lerp(c,g,mo);', F3, **inp(), C=tobj(m, T+'Rock_C'), V=tobj(m, T+'Vary', linear=True), G=tobj(m, T+'Soil_C')),
         normal=custom(m, TRI+'float3 a=UnpackNormalMap(Texture2DSample(NT,NTSampler,ux)), d=UnpackNormalMap(Texture2DSample(NT,NTSampler,uy)), e=UnpackNormalMap(Texture2DSample(NT,NTSampler,uz)); float3 r=float3(0,a.x,a.y)*b.x+float3(d.x,0,d.y)*b.y+float3(e.x,e.y,0)*b.z; return normalize(n+r*1.15);', F3, **inp(), NT=tobj(m, T+'Rock_N', True)), rough=node(m, E.MaterialExpressionConstant, r=.86)); finish(m)

    TINT = 'float h=frac(sin(dot(floor(o.xy/50),float2(12.98,78.23)))*43758.5); '
    m = new('M_Leaf', blend_mode=E.BlendMode.BLEND_MASKED, shading_model=E.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, two_sided=True, opacity_mask_clip_value=.38, used_with_instanced_static_meshes=True)
    lf = tex(m, T+'Leaves_C'); ob = node(m, E.MaterialExpressionObjectPositionWS)
    outs(m, base=custom(m, TINT+'return c*lerp(float3(1.9,2.2,1.0),float3(2.5,2.4,.95),h);', F3, c=(lf, 'RGB'), o=(ob, '')), sss=custom(m, 'return c*float3(2.2,2.6,.6);', F3, c=(lf, 'RGB')), mask=(lf, 'A'), rough=node(m, E.MaterialExpressionConstant, r=.62), spec=node(m, E.MaterialExpressionConstant, r=.3), wpo=wind(m, 9, 1.5)); finish(m)
    m = new('M_Bark'); outs(m, base=custom(m, 'return c*1.05;', F3, c=(tex(m, T+'T_Bark_01_C'), 'RGB')), normal=(tex(m, T+'T_Bark_01_N', sampler=NRM), 'RGB'), rough=node(m, E.MaterialExpressionConstant, r=.9), wpo=wind(m, 9, 1.5)); finish(m)
    m = new('M_Grass', shading_model=E.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, two_sided=True, used_with_instanced_static_meshes=True)
    gi = dict(u=(node(m, E.MaterialExpressionTextureCoordinate), ''), w=(node(m, E.MaterialExpressionWorldPosition), '')); GR = 'float b=Texture2DSample(V,VSampler,w.xy/2600).r; float3 lo=float3(.030,.050,.014), hi=lerp(float3(.13,.22,.040),float3(.27,.27,.085),saturate(b*.8+u.x*.45-.25)); float3 c=lerp(lo,hi,smoothstep(0,.85,u.y)); '
    outs(m, base=custom(m, GR+'return c;', F3, **gi, V=tobj(m, T+'Vary', linear=True)), sss=custom(m, GR+'return c*float3(.9,1.1,.35);', F3, **gi, V=tobj(m, T+'Vary', linear=True)), rough=node(m, E.MaterialExpressionConstant, r=.7), spec=node(m, E.MaterialExpressionConstant, r=.25), wpo=wind(m, 5, 2.3)); finish(m)
    m = new('M_Petal', shading_model=E.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, two_sided=True, used_with_instanced_static_meshes=True); pc = custom(m, TINT+'float3 c=h<.45?float3(.75,.72,.62):h<.75?float3(.75,.5,.08):float3(.32,.2,.55); return lerp(float3(.5,.3,.03),c,step(.5,u.y));', F3, u=(node(m, E.MaterialExpressionTextureCoordinate), ''), o=(node(m, E.MaterialExpressionWorldPosition), '')); outs(m, base=pc, sss=pc, rough=node(m, E.MaterialExpressionConstant, r=.7), wpo=wind(m, 5, 2.3)); finish(m)
    m = new('M_Wood'); outs(m, base=custom(m, 'float r=u.x*100; float g=.5+.5*sin(r*1.7+sin(r*.6)*2); return lerp(float3(.20,.12,.06),float3(.40,.27,.14),g)*(.75+.25*smoothstep(28,20,r));', F3, u=(node(m, E.MaterialExpressionTextureCoordinate), '')), rough=node(m, E.MaterialExpressionConstant, r=.8)); finish(m)

    m = make('/Game/Materials/M_Ring', E.Material, E.MaterialFactoryNew()); m.set_editor_property('blend_mode', E.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', E.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    c = node(m, E.MaterialExpressionVectorParameter, parameter_name='Color', default_value=E.LinearColor(1, 1, 1, 1)); uv = node(m, E.MaterialExpressionTextureCoordinate)
    op = custom(m, 'float r=length(uv-.5)*2; float w=smoothstep(.8,.95,r)*(1-smoothstep(.96,1,r)); return saturate(w+fill*(1-smoothstep(.93,.97,r))*(.4+.6*r))*fade;', F1, uv=(uv, ''), fill=(scalar(m, 'Fill', 0), ''), fade=(scalar(m, 'Fade', 1), ''))
    em = custom(m, 'return c*1.05;', F3, c=(c, '')); MEL.connect_material_property(em, '', P.MP_EMISSIVE_COLOR); MEL.connect_material_property(op, '', P.MP_OPACITY); finish(m)

    def ghost(name, code, **params):
        m = make('/Game/Materials/'+name, E.Material, E.MaterialFactoryNew()); m.set_editor_property('blend_mode', E.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', E.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
        c = node(m, E.MaterialExpressionVectorParameter, parameter_name='Color', default_value=E.LinearColor(1, 1, 1, 1)); ins = dict(c=(c, ''), fade=(scalar(m, 'Fade', 1), ''))
        for n, v in params.items(): ins[n] = (scalar(m, n.capitalize(), v), '') if isinstance(v, (int, float)) else (node(m, v), '')
        col = custom(m, code+' return rgb;', F3, **ins); op = custom(m, code+' return saturate(a*fade);', F1, **ins)
        MEL.connect_material_property(col, '', P.MP_EMISSIVE_COLOR); MEL.connect_material_property(op, '', P.MP_OPACITY); finish(m)
    ghost('M_Slash', 'float2 p=(uv-.5)*2; float r=length(p); float an=abs(atan2(p.y,p.x))/3.14159; float w=1-smoothstep(arc*.35,arc,an); float a=smoothstep(.5,.86,r)*(1-smoothstep(.93,1,r))*w*.9; float3 rgb=lerp(c,float3(1,1,1),smoothstep(.84,.97,r)*.7)*1.3;', uv=E.MaterialExpressionTextureCoordinate, arc=.4)
    ghost('M_Crack', 'float2 p=(uv-.5)*2; float r=length(p); float an=atan2(p.y,p.x)/6.28318+.5; float j=sin(r*17)*.10+sin(r*41+an*30)*.05; float k=abs(frac(an*9+j)-.5); float k2=abs(frac(an*18+j*2+.3)-.5); float l=1-smoothstep(.02,.11*(1.05-r),k); float l2=(1-smoothstep(.02,.09*(1.05-r),k2))*step(.35,r); float a=saturate(max(l,l2*.8)*(1-smoothstep(.6,1,r))+(1-smoothstep(0,.16,r))*.7); float3 rgb=lerp(float3(.05,.03,.02),c*2.4,saturate((fade-.45)*1.8)*(1-r));', uv=E.MaterialExpressionTextureCoordinate)
    ghost('M_Soft', 'float a=.06+.5*pow(saturate(f),1.5); float3 rgb=c*1.1;', f=E.MaterialExpressionFresnel)
    m = make('/Game/Materials/M_Shot', E.Material, E.MaterialFactoryNew()); m.set_editor_property('shading_model', E.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('used_with_instanced_static_meshes', True)
    c = node(m, E.MaterialExpressionVectorParameter, parameter_name='Color', default_value=E.LinearColor(1, 1, 1, 1)); MEL.connect_material_property(custom(m, 'return c*2.5;', F3, c=(c, '')), '', P.MP_EMISSIVE_COLOR); finish(m)

    m = new('M_Ground'); W = lambda: (node(m, E.MaterialExpressionWorldPosition), '')
    MASKS = """float2 p=w.xy; float4 v1=Texture2DSample(V,VSampler,p/2300), v2=Texture2DSample(V,VSampler,p/610+.37); float3 sp=Texture2DSample(M,MSampler,p/18200+.5).rgb;
float path=saturate((sp.r-.5)*1.9+.5+(v2.r-.5)*.5), river=saturate((sp.g-.5)*2.2+.5+(v2.r-.5)*.4), bases=saturate((sp.b-.5)*2.4+.5+(v2.r-.5)*.5); path=max(path,river);
float2 ud=p/420, us=p/360, ub=p/560; float wet=max(river*smoothstep(-22,-48,w.z), path*(1-bases)*smoothstep(.62,.78,v1.r*.65+v2.r*.4)); """
    I = lambda **k: dict(w=W(), V=tobj(m, T+'Vary', linear=True), M=tobj(m, T+'Splat', linear=True), **k)
    base = custom(m, MASKS+"""float4 d=Texture2DSample(D,DSampler,ud), d2=Texture2DSample(D,DSampler,ud.yx*.37+.2), s=Texture2DSample(S,SSampler,us), b=Texture2DSample(B,BSampler,ub);
float3 dirt=lerp(dot(d.rgb,.333),d.rgb,.72)*(.62+.9*d2.rgb)*float3(1.02,1.05,1.08), soil=s.rgb*(.7+.6*v1.r)*.95; float hp=saturate((path*1.6-.3)+(d.a-s.a)*.5); float3 c=lerp(soil,dirt,smoothstep(.35,.65,hp)); c*=lerp(1,.42,wet);
float hb=smoothstep(.3,.6,bases*1.3-.25+(b.a-.5)*.4); return lerp(c,b.rgb*(.7+.6*v2.r),hb);""", F3, **I(D=tobj(m, T+'Dirt_C'), S=tobj(m, T+'Soil_C'), B=tobj(m, T+'Slab_C')))
    nrm = custom(m, MASKS+"""float3 d=UnpackNormalMap(Texture2DSample(D,DSampler,ud)), s=UnpackNormalMap(Texture2DSample(S,SSampler,us)), b=UnpackNormalMap(Texture2DSample(B,BSampler,ub)); float3 n=lerp(lerp(s,d,path),b,bases); n.xy*=lerp(1.25,.12,smoothstep(.4,1,wet)); return normalize(n);""", F3, **I(D=tobj(m, T+'Dirt_N', True), S=tobj(m, T+'Soil_N', True), B=tobj(m, T+'Slab_N', True)))
    outs(m, base=base, normal=nrm, rough=custom(m, MASKS+'return lerp(lerp(.93,.13,smoothstep(.45,1,wet)),.62+.3*v2.g,bases);', F1, **I())); finish(m)
    m = new('M_Water', blend_mode=E.BlendMode.BLEND_TRANSLUCENT, two_sided=False); m.set_editor_property('translucency_lighting_mode', E.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); m.set_editor_property('screen_space_reflections', True)
    tm = lambda: (node(m, E.MaterialExpressionTime), ''); wn = custom(m, 'float2 p=w.xy; float3 a=UnpackNormalMap(Texture2DSample(S,SSampler,p/520+t*float2(.021,.026))), b=UnpackNormalMap(Texture2DSample(S,SSampler,p/310-t*float2(.03,.012))); return normalize(float3((a.xy+b.xy)*.16,1));', F3, w=W(), t=tm(), S=tobj(m, T+'Stone_N', True))
    dp = node(m, E.MaterialExpressionDepthFade, fade_distance_default=55.0); foam = custom(m, 'float n=Texture2DSample(V,VSampler,w.xy/420+t*float2(.02,.028)).g; return smoothstep(.55,.95,(1-d)+n*.35)*.55;', F1, w=W(), t=tm(), d=(dp, ''), V=tobj(m, T+'Vary', linear=True))
    outs(m, base=custom(m, 'return lerp(float3(.012,.045,.045),float3(.42,.48,.45),f);', F3, f=(foam, '')), normal=wn, rough=custom(m, 'return lerp(.06,.6,f);', F1, f=(foam, '')), spec=node(m, E.MaterialExpressionConstant, r=.6)); assert MEL.connect_material_property(custom(m, 'return saturate(d*.72+f*.5);', F1, d=(dp, ''), f=(foam, '')), '', P.MP_OPACITY); finish(m)
    # fog of war: darkens and greys what the player's side cannot see
    m = new('M_Fog', material_domain=E.MaterialDomain.MD_POST_PROCESS); m.set_editor_property('blendable_location', E.BlendableLocation.BL_SCENE_COLOR_AFTER_DOF)
    sc = node(m, E.MaterialExpressionSceneTexture, scene_texture_id=E.SceneTextureId.PPI_POST_PROCESS_INPUT0); fg = node(m, E.MaterialExpressionTextureObjectParameter, parameter_name='Fog', texture=E.load_asset(T+'Vary')); fg.set_editor_property('sampler_type', E.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    em = custom(m, 'float2 u=w.xy/15000+.5; float h=Texture2DSampleLevel(G,GSampler,saturate(u),0).a*o; float g=dot(c.rgb,float3(.3,.6,.1)); return lerp(c.rgb, lerp(c.rgb,g.xxx,.55)*float3(.30,.35,.42), h);', F3, c=(sc, 'Color'), w=W(), G=(fg, ''), o=(scalar(m, 'On', 1), '')); assert MEL.connect_material_property(em, '', P.MP_EMISSIVE_COLOR); finish(m)

def ui(kind, skel=None):
    u = E.FbxImportUI(); u.automated_import_should_detect_type = False; u.import_materials = u.import_textures = False
    u.mesh_type_to_import = {'sk': E.FBXImportType.FBXIT_SKELETAL_MESH, 'anim': E.FBXImportType.FBXIT_ANIMATION, 'sm': E.FBXImportType.FBXIT_STATIC_MESH}[kind]
    u.import_as_skeletal = kind == 'sk'; u.import_mesh = kind != 'anim'; u.import_animations = kind == 'anim'; u.create_physics_asset = False
    if skel: u.skeleton = skel
    for d in (u.static_mesh_import_data, u.skeletal_mesh_import_data): d.set_editor_property('normal_import_method', E.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    u.static_mesh_import_data.set_editor_property('vertex_color_import_option', E.VertexColorImportOption.REPLACE); u.static_mesh_import_data.set_editor_property('auto_generate_collision', False)
    return u
def imp(f, dst, opt=None):
    t = E.AssetImportTask(); t.filename = f; t.destination_path = dst; t.automated = True; t.save = True; t.replace_existing = True
    if opt: t.options = opt
    AT.import_asset_tasks([t]); return [E.load_asset(p) for p in t.imported_object_paths]
import json
DENS = json.load(open(ROOT+'Art/Textures/density.json'))
def instance(slot, tex):
    """M_<Model>_<Paint|Metal|Glow> -> material instance"""
    path = '/Game/Materials/Units/MI_'+slot[2:]
    if EAL.does_asset_exist(path): return E.load_asset(path)
    kind = slot.rsplit('_', 1)[1]; mi = make(path, E.MaterialInstanceConstant, E.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(mi, E.load_asset('/Game/Materials/M_Unit'))
    MEL.set_material_instance_texture_parameter_value(mi, 'Tex', tex); who = slot[2:].rsplit('_', 1)[0]; MEL.set_material_instance_texture_parameter_value(mi, 'Mask', E.load_asset(f'/Game/Textures/T_{who}_MK'))
    big = who in ('Tower', 'Throne')
    if big or who.startswith('Fx'): o = mi.get_editor_property('base_property_overrides'); o.set_editor_property('override_blend_mode', True); o.set_editor_property('blend_mode', E.BlendMode.BLEND_MASKED); mi.set_editor_property('base_property_overrides', o)   # can be dithered away in front of a hero
    for n, v in dict(Tile=DENS[who]/(2.6 if big else .55), Glow=1 if kind == 'Glow' else 0).items(): MEL.set_material_instance_scalar_parameter_value(mi, n, v)
    EAL.save_loaded_asset(mi); return mi
def dress(slots): 
    out = []
    for s in slots:
        n = str(s.material_slot_name); tex = E.load_asset('/Game/Textures/T_'+n[2:].rsplit('_', 1)[0]+'_BC'); assert tex, n; s.material_interface = instance(n, tex); out.append(s)
    return out

def models():
    if EAL.does_directory_exist('/Game/Materials/Units'): EAL.delete_directory('/Game/Materials/Units')
    for f in glob.glob(ROOT+'Art/Textures/*_BC.png'): imp(f, '/Game/Textures')
    byname = dict(Bark='M_Bark', Leaves='M_Leaf', Grass='M_Grass', Petal='M_Petal', Rock='M_Rock', Wood='M_Wood', Ground='M_Ground')
    for f in sorted(glob.glob(ROOT+'Art/Nature/SM_*.fbx')):
        m = [a for a in imp(f, '/Game/Models/Nature', ui('sm')) if isinstance(a, E.StaticMesh)][0]; sl = []
        for q in m.static_materials: q.material_interface = E.load_asset('/Game/Materials/'+byname[str(q.material_slot_name).split('.')[0].split('_')[0]]); sl.append(q)
        m.set_editor_property('static_materials', sl); EAL.save_loaded_asset(m); log('nature', f.split('SM_')[-1])
    for n in ('SM_Tower', 'SM_Throne', 'SM_Barricade', 'SM_Logs', 'SM_Trail', 'SM_Spot', 'SM_Trophy'):
        m = [a for a in imp(f'{SRC}/{n}.fbx', '/Game/Models/Static', ui('sm')) if isinstance(a, E.StaticMesh)][0]; m.set_editor_property('static_materials', dress(m.static_materials)); EAL.save_loaded_asset(m); log('static', n)
    for d in sorted(glob.glob(SRC+'/Characters/*/')): skeletal(d)
def skeletal(d):
    n = os.path.basename(d.rstrip('/\\')); m = [a for a in imp(f'{d}SK_{n}.fbx', '/Game/Models/'+n, ui('sk')) if isinstance(a, E.SkeletalMesh)][0]
    m.set_editor_property('materials', dress(m.materials)); EAL.save_loaded_asset(m); k = 0
    for f in sorted(glob.glob(d+'A_*.fbx')): k += len([a for a in imp(f, '/Game/Models/'+n, ui('anim', m.skeleton)) if isinstance(a, E.AnimSequence)])
    # lighter copies for the usual camera distance
    s = E.get_editor_subsystem(E.SkeletalMeshEditorSubsystem); log('lods', n, s.regenerate_lod(m, 4, True, False), s.get_lod_count(m)); EAL.save_loaded_asset(m)
    EAL.save_loaded_asset(m.skeleton); log('skeletal', n, 'anims', k)
    if os.path.exists(f'{ROOT}Art/Textures/T_{n}_N.png'): relief(n)

def relief(n):
    """baked normal map of one character, set on its three material instances"""
    a = imp(f'{ROOT}Art/Textures/T_{n}_N.png', '/Game/Textures')[0]; a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_NORMALMAP); EAL.save_loaded_asset(a)
    for k in ('Paint', 'Metal'):
        p = f'/Game/Materials/Units/MI_{n}_{k}'
        if EAL.does_asset_exist(p): mi = E.load_asset(p); assert MEL.set_material_instance_texture_parameter_value(mi, 'Relief', a), p; EAL.save_loaded_asset(mi)
def skins():
    """new colours and relief of all characters; meshes stay (after rebake.py)"""
    unit()
    for f in sorted(glob.glob(ROOT+'Art/Textures/*_N.png')): n = os.path.basename(f)[2:-6]; imp(f'{ROOT}Art/Textures/T_{n}_BC.png', '/Game/Textures'); relief(n); log('skin', n)
def hero():
    """characters with their textures and icons, nothing else touched: ONLY=hero HERO=Gromnitsa,Top"""
    for n in os.environ['HERO'].split(','): one_hero(n)
def things():
    """ward, trap, flower, owl, rune"""
    for n in ('Ward', 'Trap', 'Flower', 'Owl', 'Rune'):
        imp(f'{ROOT}Art/Textures/T_{n}_BC.png', '/Game/Textures')
        for a in imp(f'{ROOT}Art/Textures/T_{n}_MK.png', '/Game/Textures'): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_MASKS); EAL.save_loaded_asset(a)
        m = [a for a in imp(f'{SRC}/SM_{n}.fbx', '/Game/Models/Static', ui('sm')) if isinstance(a, E.StaticMesh)][0]; m.set_editor_property('static_materials', dress(m.static_materials)); EAL.save_loaded_asset(m); relief(n); log('thing', n)
def bit():
    """lit chips of stone and earth that fly from a blow"""
    m = new('M_Bit', used_with_instanced_static_meshes=True); c = node(m, E.MaterialExpressionVectorParameter, parameter_name='Color', default_value=E.LinearColor(1, 1, 1, 1)); outs(m, base=custom(m, 'return c*.8;', F3, c=(c, '')), rough=node(m, E.MaterialExpressionConstant, r=.9)); finish(m)
def fx():
    """models of the abilities: ONLY=fx [FX=Owl,Hook]"""
    if not EAL.does_asset_exist('/Game/Materials/M_Bit'): bit()
    only = [x for x in os.environ.get('FX', '').split(',') if x]
    for f in sorted(glob.glob(SRC+'/Fx/SM_*.fbx')):
        n = os.path.basename(f)[3:-4]
        if only and n not in only: continue
        t = f'{ROOT}Art/Textures/T_Fx{n}_BC.png'; m = [a for a in imp(f, '/Game/Models/Fx', ui('sm')) if isinstance(a, E.StaticMesh)][0]; sl = m.static_materials
        painted_ = os.path.exists(t) and str(sl[0].material_slot_name) != 'M_Fx'   # ghosts have one colour, given by the game
        if painted_:
            imp(t, '/Game/Textures')
            for a in imp(f'{ROOT}Art/Textures/T_Fx{n}_MK.png', '/Game/Textures'): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_MASKS); EAL.save_loaded_asset(a)
            sl = dress(sl)
        else:
            for q in sl: q.material_interface = E.load_asset('/Game/Materials/M_Shot')
        m.set_editor_property('static_materials', sl); EAL.save_loaded_asset(m)
        if painted_: relief('Fx'+n)
        log('fx', n)
def painted(): icons('I_G_*.png', 'I_Rune_*.png')
def one_hero(n):   # TeamDark: painted cloth has dark folds that must change colour with the team too
    d = f'{SRC}/Characters/{n}/'; imp(f'{ROOT}Art/Textures/T_{n}_BC.png', '/Game/Textures')
    for a in imp(f'{ROOT}Art/Textures/T_{n}_MK.png', '/Game/Textures'): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_MASKS); EAL.save_loaded_asset(a)
    skeletal(d); icons(f'I_{n}*.png', f'I_M_{n}*.png')
    for k in ('Paint', 'Metal', 'Glow'):   # a new mesh has a new texture density
        p = f'/Game/Materials/Units/MI_{n}_{k}'
        if EAL.does_asset_exist(p): mi = E.load_asset(p); MEL.set_material_instance_scalar_parameter_value(mi, 'Tile', DENS[n]/.55); MEL.set_material_instance_scalar_parameter_value(mi, 'TeamDark', float(n in ('Captain', 'Gromnitsa') or n.startswith('Creep'))); EAL.save_loaded_asset(mi)

def anims():
    """new or changed animations only; meshes and materials stay"""
    for d in sorted(glob.glob(SRC+'/Characters/*/')):
        n = os.path.basename(d.rstrip('/\\')); m = E.load_asset(f'/Game/Models/{n}/SK_{n}'); k = 0
        for f in sorted(glob.glob(d+'A_*.fbx')): k += len([a for a in imp(f, '/Game/Models/'+n, ui('anim', m.skeleton)) if isinstance(a, E.AnimSequence)])
        log('anims', n, k)
def audio():
    k = 0
    for f in sorted(glob.glob(ROOT+'Art/Sounds/*.wav')):
        for a in imp(f, '/Game/Sounds'):
            k += 1; a.set_editor_property('looping', 'Ambient' in f); EAL.save_loaded_asset(a)
    log('sounds', k)
def icons(*only):
    k = 0
    for f in sorted(sum((glob.glob(ROOT+'Art/Icons/'+p) for p in only), []) if only else glob.glob(ROOT+'Art/Icons/I_*.png')+glob.glob(ROOT+'Art/UI/*.png')):
        for a in imp(f, '/Game/Icons' if '/Icons/' in f.replace(chr(92), '/') else '/Game/UI'):
            k += 1; a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_EDITOR_ICON); a.set_editor_property('mip_gen_settings', E.TextureMipGenSettings.TMGS_NO_MIPMAPS); a.set_editor_property('lod_group', E.TextureGroup.TEXTUREGROUP_UI); a.set_editor_property('never_stream', True); EAL.save_loaded_asset(a)
    log('icons', k)

def ground():
    """new terrain and its colour map after Tools/map_layout.py and nature.py ONLY=ground"""
    m = [a for a in imp(ROOT+'Art/Nature/SM_Ground.fbx', '/Game/Models/Nature', ui('sm')) if isinstance(a, E.StaticMesh)][0]; sl = []
    for q in m.static_materials: q.material_interface = E.load_asset('/Game/Materials/M_Ground'); sl.append(q)
    m.set_editor_property('static_materials', sl); EAL.save_loaded_asset(m)
    for a in imp(ROOT+'Art/Textures/Tile/Splat.png', '/Game/Textures/Tile'): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', E.TextureCompressionSettings.TC_MASKS); EAL.save_loaded_asset(a)
    log('ground')
def level():
    les = E.get_editor_subsystem(E.LevelEditorSubsystem); eas = E.get_editor_subsystem(E.EditorActorSubsystem); path = '/Game/Maps/Lane'
    if os.path.exists(ROOT+'Content/Maps/Lane.umap'):
        assert les.load_level(path)
        for a in eas.get_all_level_actors(): eas.destroy_actor(a)     # rebuilt from scratch: hand edits to the map are lost
    else: assert les.new_level(path)
    def spawn(cls, x=0, y=0, z=0, rot=(0, 0, 0), label=None, folder='World'):
        a = eas.spawn_actor_from_class(cls, E.Vector(x, y, z), E.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2])); a.set_folder_path(folder)
        if label: a.set_actor_label(label)
        return a
    def mesh(p, x, y, z, yaw, s, folder):
        a = spawn(E.StaticMeshActor, x, y, z, (0, 0, yaw), folder=folder); c = a.static_mesh_component; c.set_static_mesh(E.load_asset(p)); a.set_actor_scale3d(E.Vector(*(s if isinstance(s, tuple) else (s, s, s)))); c.set_collision_enabled(E.CollisionEnabled.NO_COLLISION); return a
    LAY = json.load(open(ROOT+'Art/Nature/layout.json')); M = '/Game/Models/Nature/SM_'; STAT = E.ShadowCacheInvalidationBehavior.STATIC
    mesh(M+'Ground', 0, 0, 0, 0, 1, 'World').set_actor_label('Ground'); w = mesh('/Engine/BasicShapes/Plane', 0, 0, -34, 0, (182, 182, 1), 'World'); w.static_mesh_component.set_material(0, E.load_asset('/Game/Materials/M_Water')); w.static_mesh_component.set_editor_property('cast_shadow', False); w.set_actor_label('Water')
    s = spawn(E.DirectionalLight, 0, 0, 900, (0, -56, -40), 'Sun'); c = s.light_component; c.set_mobility(E.ComponentMobility.MOVABLE); c.set_editor_property('intensity', 6.6); c.set_editor_property('light_source_angle', 1.0); c.set_editor_property('volumetric_scattering_intensity', 1.6); c.set_editor_property('light_color', E.Color(r=255, g=226, b=188)); c.set_editor_property('dynamic_shadow_distance_movable_light', 5500); c.set_editor_property('atmosphere_sun_light', True)
    spawn(E.SkyAtmosphere, label='Sky'); k = spawn(E.SkyLight, 0, 0, 600, label='SkyLight').light_component; k.set_mobility(E.ComponentMobility.MOVABLE); k.set_editor_property('real_time_capture', True); k.set_editor_property('intensity', 5.2)
    fog = spawn(E.ExponentialHeightFog, 0, 0, -50, label='Fog').component; fog.set_editor_property('fog_density', .012); fog.set_editor_property('fog_height_falloff', .35); fog.set_editor_property('enable_volumetric_fog', True); fog.set_editor_property('volumetric_fog_extinction_scale', 1.4)
    pp = spawn(E.PostProcessVolume, label='Post'); pp.set_editor_property('unbound', True); st = pp.settings
    for n, v in dict(auto_exposure_method=E.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=0.4, auto_exposure_apply_physical_camera_exposure=False, bloom_intensity=.55, vignette_intensity=.32, color_contrast=E.Vector4(1.06, 1.06, 1.06, 1), color_saturation=E.Vector4(1.02, 1.02, 1.02, 1), film_grain_intensity=.0).items(): st.set_editor_property('override_'+n, True); st.set_editor_property(n, v)
    pp.set_editor_property('settings', st); spawn(E.PlayerStart, -5200, 5200, 200, label='Start')
    U = E.load_class(None, '/Script/MOBA.MobaUnit')
    for b in LAY['buildings']:
        a = eas.spawn_actor_from_class(U, E.Vector(b['x'], b['y'], b['z']), E.Rotator(yaw=b['yaw'])); kd = {'Tower': E.Kind.TOWER, 'Throne': E.Kind.THRONE, 'Barrack': E.Kind.BARRACK, 'Fountain': E.Kind.FOUNTAIN}[b['kind']]
        for k, v in dict(kind=kd, team=[E.Team.BLUE, E.Team.RED][b['team']], tier=b['tier'], lane=b['lane']).items(): a.set_editor_property(k, v)
        a.set_folder_path('Buildings'); a.set_actor_label(['Blue', 'Red'][b['team']]+f"_{b['kind']}_{['Top', 'Mid', 'Bot', 'Base'][b['lane']]}{b['tier']+1}")
    r = random.Random(4)
    for x, y, z, kind, k, yaw in LAY['trees']:
        a = mesh(M+(r.choice(('TreeA', 'TreeB', 'TreeC')) if kind == 'Tree' else r.choice(('BushA', 'BushB'))), x, y, z, yaw, k, 'Trees'); a.static_mesh_component.set_editor_property('shadow_cache_invalidation_behavior', STAT)
    for x, y, z, kind, k, yaw in LAY['rocks']: mesh(M+('Rock', 'RockB', 'RockB', 'Stump')[kind if z > -30 else kind % 3], x, y, z, yaw, k, 'Decor')
    for i in range(50):   # cliffs close the horizon
        t = i/50*4; s_, q = int(t), (t % 1)*2-1; x, y = [(q, -1), (1, q), (-q, 1), (-1, -q)][s_]; mesh(M+r.choice(('CliffA', 'CliffB')), x*8650, y*8650, 40 if y < .9 else -220, [0, 90, 180, 270][s_]+r.uniform(-10, 10), r.uniform(1.2, 1.7) if y < .9 else 1.0, 'Decor')
    eas.spawn_actor_from_class(E.load_class(None, '/Script/MOBA.MobaFoliage'), E.Vector(0, 0, 0)).set_actor_label('Grass')
    assert les.save_current_level(); log('level saved')
if __name__ == '__main__':
    steps = (os.environ.get("ONLY") or "tiles,materials,models,audio,icons,level").split(",")   # ONLY=level rebuilds just the map
    for s in steps: globals()[s](); log("done", s)
