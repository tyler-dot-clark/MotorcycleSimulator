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
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Could not save " + mat.get_name())


def new_graph(name):
    if assets.does_asset_exist(root + name):
        mat = assets.load_asset(root + name)
        m.delete_all_material_expressions(mat)
        return mat
    return create(name)


def bike_finish():
    bike = new_graph("M_CountyBike")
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
float2 uv = Coords.xy * float2(51., 91.);
float stain = sin(uv.x + .52*sin(uv.y)) * sin(uv.y*.71 + .4*cos(uv.x));
stain *= saturate(1.-.35*max(length(ddx(uv)),length(ddy(uv))));
"""
    write(bike, formula(bike, variation + "return Pigment.rgb * (1. + grain*.096 + stain*.035);",
                        {"Coords": uv, "Metal": metal, "Pigment": color},
                        u.CustomMaterialOutputType.CMOT_FLOAT3, -180),
          u.MaterialProperty.MP_BASE_COLOR)
    write(bike, formula(bike, variation + "return saturate(Matte + grain*.13 + stain*.047);",
                        {"Coords": uv, "Metal": metal, "Matte": rough},
                        u.CustomMaterialOutputType.CMOT_FLOAT1, 125),
          u.MaterialProperty.MP_ROUGHNESS)
    write(bike, metal, u.MaterialProperty.MP_METALLIC)
    # Subtle sky fill on polished edges when the real environment is outside
    # the screen. This is a fixed daylight approximation, not another capture.
    sky = m.create_material_expression(bike, u.MaterialExpressionReflectionVectorWS, -850, 565)
    edge = m.create_material_expression(bike, u.MaterialExpressionFresnel, -850, 765)
    polish = """
float horizon = exp2(-abs(Bounce.z-.11)*7.);
float glint = (.28+.72*saturate(Bounce.z*1.8)+.74*horizon);
float coating = lerp(.055,.004,smoothstep(.15,.75,Matte));
return Daylight * float3(.67,.82,1.) * coating * glint * (.17+.72*Metal+Edge);
"""
    write(bike, formula(bike, polish, {"Edge": edge, "Bounce": sky, "Metal": metal, "Matte": rough,
                                      "Daylight": scalar(bike,"SkyGlint",1.,950)},
                        u.CustomMaterialOutputType.CMOT_FLOAT3, 465),
          u.MaterialProperty.MP_EMISSIVE_COLOR)
    save(bike)


def instrument_lens():
    glass = new_graph("M_CountyLens")
    glass.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    glass.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    edge = m.create_material_expression(glass, u.MaterialExpressionFresnel, -800, 0)
    coord = m.create_material_expression(glass, u.MaterialExpressionTextureCoordinate, -800, 240)
    bounce = m.create_material_expression(glass, u.MaterialExpressionReflectionVectorWS, -800, 455)
    gleam = """
float a = Coords.x + Coords.y*.38 + Bounce.y*.45;
float band = smoothstep(.23,.33,a) * (1.-smoothstep(.33,.72,a));
float rim = smoothstep(.36,.51,max(abs(Coords.x-.5),abs(Coords.y-.55)));
return saturate(.026 + .08*Edge + .053*band + .09*rim);
"""
    write(glass, formula(glass, gleam, {"Coords": coord, "Edge": edge, "Bounce": bounce},
                         u.CustomMaterialOutputType.CMOT_FLOAT1, 0),
          u.MaterialProperty.MP_OPACITY)
    shade = m.create_material_expression(glass, u.MaterialExpressionConstant3Vector, -430, 280)
    shade.set_editor_property("constant", u.LinearColor(.096, .139, .183, 1.))
    write(glass, shade, u.MaterialProperty.MP_EMISSIVE_COLOR)
    save(glass)

def rear_surface():
    rear = new_graph("M_CountyRear")
    rear.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    rear.set_editor_property("two_sided", True)
    feed = m.create_material_expression(rear, u.MaterialExpressionTextureSampleParameter2D, -800, 0)
    feed.set_editor_property("parameter_name", "RearCamera")
    feed.set_editor_property("texture", assets.load_asset("/Game/County/Scans/asphalt_02_rough_1k"))
    feed.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    write(rear, formula(rear, "return Rear.rgb * float3(.56,.635,.71) + Tint * float3(.012,.02,.029);",
                        {"Rear": feed, "Tint": scalar(rear,"Daylight",1.,300)}, u.CustomMaterialOutputType.CMOT_FLOAT3, 0),
          u.MaterialProperty.MP_EMISSIVE_COLOR)
    save(rear)


def rear_fill():
    # Only attached to the shared rear camera. Preserve the actual road albedo
    # in fully shadowed pixels without raising the brightness of sunlit areas.
    mat = new_graph("M_RearFill")
    mat.set_editor_property("material_domain", u.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", u.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
    color = m.create_material_expression(mat, u.MaterialExpressionSceneTexture, -800, -250)
    color.set_editor_property("scene_texture_id", u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    base = m.create_material_expression(mat, u.MaterialExpressionSceneTexture, -800, 90)
    base.set_editor_property("scene_texture_id", u.SceneTextureId.PPI_BASE_COLOR)
    code = """
float3 floorLight = Amount * Albedo.rgb * float3(.38,.43,.51);
return max(Lit.rgb, floorLight);
"""
    write(mat, formula(mat, code, {"Lit": color, "Albedo": base, "Amount":scalar(mat,"Daylight",1.,380)}, u.CustomMaterialOutputType.CMOT_FLOAT3, 0),
          u.MaterialProperty.MP_EMISSIVE_COLOR)
    save(mat)


if "-BikeFinishOnly" in u.SystemLibrary.get_command_line():
    bike_finish()
else:
    if "-RearSurfacesOnly" in u.SystemLibrary.get_command_line():
        rear_surface()
    elif "-RearFillOnly" not in u.SystemLibrary.get_command_line():
        bike_finish()
        instrument_lens()
        rear_surface()
    rear_fill()
