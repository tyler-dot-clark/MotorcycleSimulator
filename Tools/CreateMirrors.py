"""Create County motorcycle finishes in an editor Python commandlet.

The rear view uses an explicit linear HDR sampler for the transient render target.
"""
import unreal as u

m = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
root = "/Game/Flint/"


def create(name):
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        name, root.rstrip("/"), u.Material, u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + name)
    return mat


def scalar(mat, name, default, y):
    node = m.create_material_expression(mat, u.MaterialExpressionScalarParameter, -800, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", default)
    return node


def write(mat, node, target):
    if not m.connect_material_property(node, "", target):
        raise RuntimeError(str(target))


def formula(mat, code, sources, output, y):
    node = m.create_material_expression(mat, u.MaterialExpressionCustom, -445, y)
    inputs = []
    for key in sources:
        i = u.CustomInput()
        i.set_editor_property("input_name", key)
        inputs.append(i)
    node.set_editor_property("inputs", inputs)
    node.set_editor_property("output_type", output)
    node.set_editor_property("code", code)
    for key, src in sources.items():
        if not m.connect_material_expressions(src, "", node, key):
            raise RuntimeError(key)
    return node


def save(mat):
    m.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Could not save " + mat.get_name())


def bike_finish():
    if assets.does_asset_exist(root + "M_CountyBike"):
        bike = assets.load_asset(root + "M_CountyBike")
        m.delete_all_material_expressions(bike)
    else:
        bike = create("M_CountyBike")
    m.set_base_material_usage(bike, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    color = m.create_material_expression(bike, u.MaterialExpressionVectorParameter, -800, -280)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", u.LinearColor(.18, .19, .20, 1.))
    uv = m.create_material_expression(bike, u.MaterialExpressionTextureCoordinate, -800, 0)
    metal = scalar(bike, "Metallic", .18, 180)
    rough = scalar(bike, "Roughness", .40, 370)
    # Fade fine detail into a uniform finish when subpixel at grazing angles.
    variation = """
float2 p = Coords.xy * lerp(float2(575., 613.), float2(267., 936.), Metal);
float af = saturate(1. - max(length(ddx(p)), length(ddy(p))));
float2 q = floor(p);
float3 n = frac(q.xyx * float3(.1031,.1030,.0973));
n += dot(n, n.yzx + 33.33);
float grain = (frac((n.x+n.y)*n.z)-.5) * af;
"""
    write(bike, formula(bike, variation + "return Pigment.rgb * (1. + grain*.064);",
                        {"Coords": uv, "Metal": metal, "Pigment": color},
                        u.CustomMaterialOutputType.CMOT_FLOAT3, -180),
          u.MaterialProperty.MP_BASE_COLOR)
    write(bike, formula(bike, variation + "return saturate(Matte + grain*.07);",
                        {"Coords": uv, "Metal": metal, "Matte": rough},
                        u.CustomMaterialOutputType.CMOT_FLOAT1, 125),
          u.MaterialProperty.MP_ROUGHNESS)
    write(bike, metal, u.MaterialProperty.MP_METALLIC)
    save(bike)


bike_finish()
if not assets.does_asset_exist(root + "M_CountyLens"):
    glass = create("M_CountyLens")
    glass.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    glass.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    edge = m.create_material_expression(glass, u.MaterialExpressionFresnel, -800, 0)
    coord = m.create_material_expression(glass, u.MaterialExpressionTextureCoordinate, -800, 240)
    gleam = """
float a = Coords.x + Coords.y*.33;
float band = smoothstep(.40, .46, a) * (1. - smoothstep(.56, .73, a));
return .025 + .14*Edge + .035*band;
"""
    write(glass, formula(glass, gleam, {"Coords": coord, "Edge": edge},
                         u.CustomMaterialOutputType.CMOT_FLOAT1, 0),
          u.MaterialProperty.MP_OPACITY)
    shade = m.create_material_expression(glass, u.MaterialExpressionConstant3Vector, -430, 280)
    shade.set_editor_property("constant", u.LinearColor(.23, .33, .41, 1.))
    write(glass, shade, u.MaterialProperty.MP_EMISSIVE_COLOR)
    save(glass)

def rear_surface():
    if assets.does_asset_exist(root + "M_CountyRear"):
        rear = assets.load_asset(root + "M_CountyRear")
        m.delete_all_material_expressions(rear)
    else:
        rear = create("M_CountyRear")
    rear.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    rear.set_editor_property("two_sided", True)
    feed = m.create_material_expression(rear, u.MaterialExpressionTextureSampleParameter2D, -800, 0)
    feed.set_editor_property("parameter_name", "RearCamera")
    feed.set_editor_property("texture", assets.load_asset("/Game/County/Scans/asphalt_02_rough_1k"))
    feed.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    write(rear, formula(rear, "return Rear.rgb * float3(.56,.635,.71) + float3(.012,.02,.029);",
                        {"Rear": feed}, u.CustomMaterialOutputType.CMOT_FLOAT3, 0),
          u.MaterialProperty.MP_EMISSIVE_COLOR)
    save(rear)


rear_surface()
u.log("County motorcycle finishes ready")
