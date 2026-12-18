"""Import and map the CC0 panorama. The bottom half is excluded from the terrain view."""
import hashlib
from pathlib import Path
import unreal as u

root = "/Game/County"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
m = u.MaterialEditingLibrary
src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "CountyScans/kloofendal_48d_partly_cloudy_4k.exr"
if hashlib.sha256(src.read_bytes()).hexdigest() != "bf53ca0fcd2ebdba385619a761a966eeee4b7b54c610c375132b00234dcf182b":
    raise ValueError("Unexpected sky content")
key = root + "/" + src.stem
if not assets.does_asset_exist(key):
    job = u.AssetImportTask()
    job.set_editor_property("filename",src.as_posix())
    job.set_editor_property("destination_path",root)
    job.set_editor_property("automated",True)
    job.set_editor_property("save",False)
    tools.import_asset_tasks([job])
image = assets.load_asset(key)
image.set_editor_property("srgb", False)
image.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_HDR_COMPRESSED)
if not assets.save_loaded_asset(image,False):
    raise RuntimeError("Sky import")
name = "M_CountySky"
if assets.does_asset_exist(root+"/"+name):
    mat=assets.load_asset(root+"/"+name)
    m.delete_all_material_expressions(mat)
else:
    mat=tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
mat.set_editor_property("two_sided",True)
mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("is_sky",True)

def expression(code, args, x, kind):
    expr=m.create_material_expression(mat,u.MaterialExpressionCustom,x,0)
    params=[]
    for label in args:
        param=u.CustomInput()
        param.set_editor_property("input_name",label)
        params.append(param)
    expr.set_editor_property("inputs",params)
    expr.set_editor_property("output_type",kind)
    expr.set_editor_property("code",code)
    for label,source in args.items():
        if not m.connect_material_expressions(source,"",expr,label):
            raise RuntimeError(label)
    return expr

# Brightest pixel in 1024 x 512 radiance copy is (614,119). Align disk with
# the incoming ray at yaw 231 and elevation 27. Never sample the source landscape.
eye=m.create_material_expression(mat,u.MaterialExpressionCameraVectorWS,-1450,-310)
coords=expression("""
float3 ray=-normalize(Eye.xyz);
float u=atan2(ray.y,ray.x)*.159154943+.95843;
float angle=atan2(max(0.,ray.z)*2.175,max(.0001,length(ray.xy)));
return float2(u,min(.473,.5-angle*.318309886));
""",{"Eye":eye},-1120,u.CustomMaterialOutputType.CMOT_FLOAT2)
tex=m.create_material_expression(mat,u.MaterialExpressionTextureSample,-750,0)
tex.set_editor_property("texture",image)
# The longitude wraps by one repeat at atan2's branch cut. An implicit
# derivative there picked the coarsest mip, drawing a thin bright line in the sky.
tex.set_editor_property("mip_value_mode",u.TextureMipValueMode.TMVM_MIP_LEVEL)
tex.set_editor_property("const_mip_value",0)
tex.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
if not m.connect_material_expressions(coords,"",tex,"UVs"):
    raise RuntimeError("Sky coordinates")
sky=expression("""
float z=-Eye.z;
float3 hemi=min(Radiance.rgb*float3(1.47,1.69,1.99),float3(15.,14.,12.));
float3 haze=float3(.51,.688,.91);
return lerp(haze,hemi,smoothstep(-.008,.114,z));
""",{"Eye":eye,"Radiance":tex},-380,u.CustomMaterialOutputType.CMOT_FLOAT3)
if not m.connect_material_property(sky,"",u.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError("Sky output")
m.recompile_material(mat)
if not assets.save_loaded_asset(mat,False):
    raise RuntimeError("Sky material")
u.log("County panorama ready")
