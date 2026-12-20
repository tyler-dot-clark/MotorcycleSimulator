"""Build the optional County helmet experiment with the UE Python commandlet."""
import unreal as u

m = u.MaterialEditingLibrary
name = "M_RiderPeriphery"
folder = "/Game/County"
asset = u.EditorAssetLibrary
path = folder + "/" + name
if asset.does_asset_exist(path):
    mat = asset.load_asset(path)
    m.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
mat.set_editor_property("material_domain", u.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
node = m.create_material_expression(mat, u.MaterialExpressionCustom, -360, 50)
inputs = []
for label in ("SourceRGB", "SceneZ", "SpeedMix"):
    pin = u.CustomInput()
    pin.set_editor_property("input_name", label)
    inputs.append(pin)
node.set_editor_property("inputs", inputs)
node.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
node.set_editor_property("code", """
// Approximate forward optical flow by inverse depth and radial position.
// Ignore cockpit, ground immediately below the bike and distant silhouettes.
float2 screen = GetViewportUV(Parameters);
float edge = smoothstep(.35, .49, abs(screen.x-.5));
float nearField = smoothstep(220.,430.,SceneZ.r) * (1.-smoothstep(900.,2300.,SceneZ.r));
float weight = SpeedMix * edge * nearField * (1.-smoothstep(.70,.92,screen.y));
float3 base = SourceRGB.rgb;
if (weight < .001) return base;
float2 uv = GetDefaultSceneTextureUV(Parameters,14);
float2 direction = normalize(screen - float2(.5,.35));
float2 offset = direction * GetSceneTextureBufferSize(14).zw * (1.+2.*weight);
float3 a = SceneTextureLookup(ClampSceneTextureUV(uv-offset,14),14,true).rgb;
float3 b = SceneTextureLookup(ClampSceneTextureUV(uv+offset,14),14,true).rgb;
// Reject high contrast edges (lettering, reflectors, posts).
float contrast = max(length(a-base), length(b-base));
return lerp(base, (a+b)*.5, .42*weight*(1.-smoothstep(.19,.55,contrast)));
""")
for i, key in enumerate(("PPI_POST_PROCESS_INPUT0","PPI_SCENE_DEPTH")):
    s = m.create_material_expression(mat, u.MaterialExpressionSceneTexture, -800, i*240)
    s.set_editor_property("scene_texture_id", getattr(u.SceneTextureId, key))
    assert m.connect_material_expressions(s, "Color", node, ("SourceRGB","SceneZ")[i])
speed = m.create_material_expression(mat, u.MaterialExpressionScalarParameter, -800, 480)
speed.set_editor_property("parameter_name","SpeedMix")
speed.set_editor_property("default_value",0.)
assert m.connect_material_expressions(speed,"",node,"SpeedMix")
assert m.connect_material_property(node,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
m.recompile_material(mat)
if not asset.save_loaded_asset(mat,False):
    raise RuntimeError("Could not save periphery")
u.log("RiderPeriphery saved")
