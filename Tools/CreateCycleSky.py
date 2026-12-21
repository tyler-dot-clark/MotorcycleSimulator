"""Generate only the moving County sky. Both legacy panorama materials stay intact."""
import unreal as u

assets = u.EditorAssetLibrary
m = u.MaterialEditingLibrary
root = "/Game/County"
name = "M_CycleSky"
image = assets.load_asset(root + "/kloofendal_48d_partly_cloudy_4k")
if not image:
    raise RuntimeError("The original County daylight scan is required")
if assets.does_asset_exist(root + "/" + name):
    mat = assets.load_asset(root + "/" + name)
    m.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("two_sided", True)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("is_sky", True)


def expression(title, code, x, kind, **nodes):
    expr = m.create_material_expression(mat, u.MaterialExpressionCustom, x, 0)
    params = []
    for label in nodes:
        param = u.CustomInput()
        param.set_editor_property("input_name", label)
        params.append(param)
    expr.set_editor_property("description", title)
    expr.set_editor_property("inputs", params)
    expr.set_editor_property("output_type", kind)
    expr.set_editor_property("code", code)
    for label, source in nodes.items():
        if not m.connect_material_expressions(source, "", expr, label):
            raise RuntimeError(label)
    return expr


def vector(name, value, y):
    node = m.create_material_expression(mat, u.MaterialExpressionVectorParameter, -770, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", u.LinearColor(*value, 1.))
    return node


eye = m.create_material_expression(mat, u.MaterialExpressionCameraVectorWS, -1450, -310)
coords = expression("Cloud coordinates", """
float3 ray=-normalize(Eye.xyz);
float angle=atan2(max(0.,ray.z)*2.175,max(.0001,length(ray.xy)));
return float2(atan2(ray.y,ray.x)*.159154943+.95843,min(.473,.5-angle*.318309886));
""", -1120, u.CustomMaterialOutputType.CMOT_FLOAT2, Eye=eye)
tex = m.create_material_expression(mat, u.MaterialExpressionTextureSample, -770, 0)
tex.set_editor_property("texture", image)
tex.set_editor_property("mip_value_mode", u.TextureMipValueMode.TMVM_MIP_LEVEL)
tex.set_editor_property("const_mip_value", 0)
tex.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
if not m.connect_material_expressions(coords, "", tex, "UVs"):
    raise RuntimeError("Cloud coordinates")

sky = expression("Flint County sunrise to starlight", """
float3 ray=-normalize(Eye.xyz);
float z=saturate(ray.z);
float edge=smoothstep(-.014,.11,ray.z);
float3 sunDir=normalize(SolarAxis.rgb);
float daylight=PhaseWeights.r, twilight=PhaseWeights.g, dawn=PhaseWeights.b;

// The scan's sun is at yaw 231, elevation 27. Reconstruct cloud fraction
// from chromaticity and remove the bright source and its innermost halo.
float3 sampleRGB=min(5.,Radiance.rgb);
float source=dot(ray,float3(-.5607,-.6925,.4540));
float clean=1.-smoothstep(.961,.993,source);
float cloud=smoothstep(.355,.87,sampleRGB.r/max(.01,sampleRGB.b))*clean;
float detail=saturate(sampleRGB.g*.88);
float3 cloudDay=lerp(float3(.32,.38,.48),float3(1.49,1.59,1.71),detail);
float horizon=exp2(-4.7*z);
float3 blue=lerp(float3(.12,.269,.562),float3(.51,.688,.91),horizon);
float3 noon=lerp(blue,cloudDay,cloud*edge);
// Capture a stable diffuse reference once. Scale its color and illuminance
// continuously in CountySky rather than capturing today's sun in the IBL.
if (GetReflectionCapturePassSwitchState()) return noon;

float facing=saturate(dot(ray,sunDir));
float rim=pow(facing,7.);
float3 orange=lerp(float3(1.32,.42,.121),float3(1.04,.51,.315),dawn);
float3 tint=lerp(float3(.52,.38,.31),float3(.40,.46,.64),dawn);
float3 high=lerp(float3(.084,.161,.264),float3(.077,.156,.31),dawn);
float3 clearSky=lerp(high,tint,horizon)+orange*rim*(.23+horizon*.67);
float3 cloudWarm=lerp(high*.63,tint,detail)+orange*(.14+rim)*(.08+detail);
float3 warm=lerp(clearSky,cloudWarm,cloud*edge);
float3 air=lerp(warm,noon,daylight);
float3 dark=lerp(float3(.0021,.0051,.0135),float3(.014,.024,.039),horizon);
dark=lerp(dark,float3(.004,.007,.013)*(.55+detail),cloud*edge);

// World-space stars. Use direction cells, not a screen-space noise texture,
// so the sky is stable through a camera turn, in mirrors and at the poles.
float3 p=ray*67.;
float3 q=frac(floor(p)*float3(.1031,.11369,.13787));
q+=dot(q,q.yzx+19.19);
float3 seed=frac((q.xxy+q.yzz)*q.zyx);
float3 d=frac(p)-(.16+.68*seed);
float sparkle=exp2(-dot(d,d)*343.)*smoothstep(.18,1.,seed.y);
// Even the brightest stars wait for the sun to pass several degrees
// below the horizon. Hide the fainter ones through civil twilight.
float visible=smoothstep(.046,.132,-sunDir.z)*smoothstep(.04,.33,z);
dark+=float3(.27,.32,.42)*sparkle*(1.-cloud)*visible*visible;
float3 skyRGB=lerp(dark,air,twilight);
// Narrow solar limb, wider forward scatter and warm horizon after sunset.
float separation=length(ray-sunDir);
float disc=1.-smoothstep(.0062,.0079,separation);
float aureole=exp2(-separation*10.)*.94+exp2(-separation*37.)*1.52;
float3 core=lerp(float3(1.,.56,.264),float3(1.,.901,.728),daylight);
float solar=smoothstep(-.021,.026,sunDir.z)*smoothstep(-.002,.011,ray.z);
return skyRGB+core*(disc*14.+aureole)*solar*(1.-.77*cloud);
""", -375, u.CustomMaterialOutputType.CMOT_FLOAT3, Eye=eye, Radiance=tex,
                 SolarAxis=vector("SolarAxis", (-.5607, -.6925, .454), 300),
                 PhaseWeights=vector("PhaseWeights", (1., 1., 0.), 600))
if not m.connect_material_property(sky, "", u.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError("Sky output")
m.recompile_material(mat)
if not assets.save_loaded_asset(mat, False):
    raise RuntimeError("Sky material")
u.log("County cycle sky ready")
