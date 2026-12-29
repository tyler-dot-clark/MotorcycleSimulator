"""Run only in isolated ArtLab through the Unreal Python commandlet."""
import os, json, traceback
from pathlib import Path
import unreal as u

assert u.SystemLibrary.get_game_name() == 'MotoSim_ArtLab'
root = Path(os.environ['RANCH_INPUT'])
output = Path(os.environ['RANCH_OUTPUT'])
mode = os.environ['RANCH_TASK']
library = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
M = u.MaterialEditingLibrary

def prop(obj, **kwargs):
    for k, v in kwargs.items():
        obj.set_editor_property(k, v)
    return obj

def xyz(v):
    return [round(c, 4) for c in (v.x,v.y,v.z)]

def ingest(folder, path, name, mesh=False):
    key = folder+'/'+name
    if library.does_asset_exist(key):
        return library.load_asset(key)
    assert mode != 'Audit'
    task = prop(u.AssetImportTask(), filename=str(path), destination_path=folder,
                destination_name=name, automated=True, replace_existing=False, save=False)
    if mesh:
        opt = prop(u.FbxImportUI(), automated_import_should_detect_type=False,
                   mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                   import_mesh=True,import_as_skeletal=False,import_materials=False,
                   import_textures=False,import_animations=False)
        prop(opt.static_mesh_import_data, combine_meshes=True,generate_lightmap_u_vs=False,
             auto_generate_collision=False,import_mesh_lods=False,convert_scene=True,
             convert_scene_unit=False,import_uniform_scale=100.,
             force_front_x_axis=False,transform_vertex_to_absolute=True,
             normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        prop(task,options=opt)
    tools.import_asset_tasks([task])
    obj, = [o for o in task.get_objects() if isinstance(o, u.StaticMesh if mesh else u.Texture2D)]
    assert obj.get_path_name().split('.')[0]==key, obj.get_path_name()
    return obj

def report(mesh):
    b=mesh.get_bounding_box()
    slots=mesh.get_editor_property('static_materials')
    return dict(path=mesh.get_path_name(),lo=xyz(b.min),hi=xyz(b.max),
        slots=[str(x.material_slot_name) for x in slots],lod=mesh.get_num_lods(),
        triangles=mesh.get_num_triangles(0), vertices=mesh.get_num_vertices(0),
        bindings=[x.material_interface.get_path_name() if x.material_interface else '' for x in slots])

def save(asset):
    assert library.save_loaded_asset(asset, False), asset.get_path_name()

def make_material(folder, slot, maps):
    name='M_'+slot['name']
    key=folder+'/'+name
    mat=library.load_asset(key) if library.does_asset_exist(key) else tools.create_asset(
        name,folder,u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(mat)
    def node(cls, **kw):
        return prop(M.create_material_expression(mat,getattr(u,'MaterialExpression'+cls)),**kw)
    def wire(a,b,pin):
        assert M.connect_material_expressions(a,'',b,pin),pin
    def link(a,pin):
        assert M.connect_material_property(a,'',getattr(u.MaterialProperty,'MP_'+pin)),pin
    def scalar(v):
        return node('Constant',r=float(v))
    base=node('Constant3Vector',constant=u.LinearColor(*slot['base']))
    for m in slot['maps']:
        kind=m['role']
        if kind=='Height':
            link(node('TextureSample',texture=maps[kind],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),'NORMAL')
        else:
            color=node('TextureSample',texture=maps[kind],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
            blend=node('LinearInterpolate',const_alpha=float(slot['tint']))
            wire(color,blend,'A')
            wire(base,blend,'B')
            base=blend
    if slot['weather']:
        # Ground splash measured relative to the mesh pivot. No world-anchored texture drift.
        pos=node('WorldPosition')
        actor=node('ActorPositionWS')
        inputs=[prop(u.CustomInput(),input_name=k) for k in ('P','Origin','C')]
        weather=node('Custom',inputs=inputs,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
            code='float3 q=(P-Origin)*0.01; float n=0.5+0.23*sin(14*q.x+12*q.y+5*q.z)+0.16*sin(23*q.y-8*q.x); return C*lerp(clamp(0.56+0.44*q.z/0.62,0.56,1.0),n,0.19);')
        for a,k in zip((pos,actor,base),('P','Origin','C')):
            wire(a,weather,k)
        base=weather
    if slot['transmission']:
        prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True,
            translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        link(scalar(1-slot['transmission']),'OPACITY')
    link(base,'BASE_COLOR')
    if slot['metallic']:
        link(scalar(slot['metallic']),'METALLIC')
    link(scalar(slot['roughness']),'ROUGHNESS')
    if slot['emission']:
        e=node('Multiply',const_b=float(slot['emission']))
        wire(base,e,'A')
        link(e,'EMISSIVE_COLOR')
    M.layout_material_expressions(mat)
    M.recompile_material(mat)
    save(mat)
    return mat

def finish(mesh,folder,source,info,data):
    lo,hi=data['bounds']
    target=[lo[0],-hi[1],lo[2],hi[0],-lo[1],hi[2]]
    error=max(abs(a*100-b) for a,b in zip(target,info['lo']+info['hi']))
    assert error<.1, (error,info)
    slots=json.loads((source/'materials.json').read_text())['slots']
    assert sorted(info['slots'])==sorted(s['name'] for s in slots)
    if mode=='Audit':
        # An async texture that hasn't finished building reports the 32px placeholder.
        u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),
            'Editor.AsyncTextureCompilationFinishAll')
    sizes={}
    for s in slots:
        index=info['slots'].index(s['name'])
        if mode=='Zinc':
            if s['metallic']:
                assert not s['maps']
                assert mesh.get_material(index)==make_material(folder,s,{})
            continue
        maps={}
        for m in s['maps']:
            kind=m['role']
            normal=kind=='Height'
            path=source/m['path']
            if normal:
                path=root/source.name/path.name.replace('_Height','_Normal')
            tex=ingest(folder,path,'T_'+path.stem)
            if mode!='Audit':
                tc=u.TextureCompressionSettings
                prop(tex,srgb=not normal,compression_settings=tc.TC_NORMALMAP if normal else tc.TC_DEFAULT,flip_green_channel=False)
                save(tex)
            assert tex.get_editor_property('srgb')!=normal
            assert (tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_NORMALMAP)==normal
            sizes[tex.get_name()]=[tex.blueprint_get_size_x(),tex.blueprint_get_size_y()]
            if mode=='Audit':
                import struct
                assert tuple(sizes[tex.get_name()])==struct.unpack('>II',path.read_bytes()[16:24]),sizes
                assert not tex.get_editor_property('flip_green_channel')
            maps[kind]=tex
        if mode!='Audit':
            mesh.set_material(index,make_material(folder,s,maps))
        else:
            material=mesh.get_material(index)
            assert material.get_path_name().split('.')[0]==folder+'/M_'+s['name']
            used={t.get_path_name() for t in M.get_used_textures(material)}
            assert used=={t.get_path_name() for t in maps.values()},(s['name'],used)
    if mode not in ('Audit','Zinc'):
        save(mesh)
    return dict(report(mesh),textures=sizes,error_cm=error)

def process(source):
    data=json.loads((source/'asset.json').read_text())
    folder='/Game/Ranch01/'+source.name.replace('-','_')
    path=next(source.glob('*.fbx'))
    mesh=ingest(folder,path,path.stem,True)
    info=report(mesh)
    print('RANCH01',info)
    if mode=='Axes':
        return info
    return finish(mesh,folder,source,info,data)

def run():
    u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),
        'Interchange.FeatureFlags.Import.FBX 0')
    reports={}
    for item in json.loads((root/'approved.json').read_text()):
        p=Path(item)
        if mode in ('Axes','Pair') and p.name[6:9] not in ('002','007'):
            continue
        if mode=='Zinc' and not p.name.endswith('r03'):
            continue
        if mode=='Rest' and p.name[6:9] in ('002','007'):
            continue
        try:
            reports[p.name]=process(p)
        except Exception:
            reports[p.name]={'error':traceback.format_exc()}
            u.log_warning(reports[p.name]['error'])
        (output/'result.json').write_text(json.dumps(reports,indent=2))
    print('RANCH01 DONE',len(reports))
run()
