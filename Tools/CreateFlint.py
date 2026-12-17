"""Create the original Flint Bend level and terrain material. Safe to resume after a partial run."""
import unreal as u

asset = u.EditorAssetLibrary
m = u.MaterialEditingLibrary
material_path = "/Game/Flint/M_Flint"
if not asset.does_asset_exist(material_path):
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Flint", "/Game/Flint", u.Material, u.MaterialFactoryNew())
    material.set_editor_property("two_sided", True)
    def node(kind, x, y):
        return m.create_material_expression(material, kind, x, y)
    color = node(u.MaterialExpressionVertexColor, -720, 0)
    uv = node(u.MaterialExpressionTextureCoordinate, -720, 180)
    custom = node(u.MaterialExpressionCustom, -380, 0)
    custom.set_editor_property("description", "Flint Bend surface grain")
    inputs = []
    for name in ("Tint", "Coord"):
        item = u.CustomInput()
        item.set_editor_property("input_name", name)
        inputs.append(item)
    custom.set_editor_property("inputs", inputs)
    custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("code", """
struct FlintNoise {
    float hash(float2 p) {
        float3 q = frac(p.xyx * float3(.1031,.1030,.0973));
        q += dot(q, q.yzx+33.33);
        return frac((q.x+q.y)*q.z);
    }
    float value(float2 p) {
        float2 a=floor(p), t=frac(p);
        t=t*t*(3.-2.*t);
        return lerp(lerp(hash(a),hash(a+float2(1,0)),t.x),
                    lerp(hash(a+float2(0,1)),hash(a+1.),t.x),t.y);
    }
};
FlintNoise n;
float2 p=Coord.xy;
float pixel=max(length(ddx(p)),length(ddy(p)));
float f=n.value(p*.19)-.5;
float g=(n.value(p*2.7)-.5)*saturate(2.-pixel*3.);
float grit=(n.value(p*37.)-.5)*saturate(2.-pixel*34.);
float3 c=pow(max(Tint.rgb,0.0001),2.2);
float grass=step(c.r*1.28,c.g)*step(c.b*1.45,c.g);
float variation=(.17+.32*grass)*f + (.12+.26*grass)*g + .56*grit;
return c * max(.25,1.+variation);
""")
    if not (m.connect_material_expressions(color, "", custom, "Tint")
            and m.connect_material_expressions(uv, "", custom, "Coord")
            and m.connect_material_property(custom, "", u.MaterialProperty.MP_BASE_COLOR)):
        raise RuntimeError("Failed to connect Flint surface")
    rough = node(u.MaterialExpressionConstant, -310, 390)
    rough.set_editor_property("r", .86)
    m.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
    m.recompile_material(material)
    if not asset.save_loaded_asset(material):
        raise RuntimeError("Failed to save terrain material")

path = "/Game/Maps/FlintBend"
if not asset.does_asset_exist(path):
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    if not levels.new_level(path):
        raise RuntimeError("Could not create Flint Bend")
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", u.PracticeGameMode)
    scene = actors.spawn_actor_from_class(u.PracticeLot, u.Vector(0, 0, 0))
    scene.set_editor_property("tags", ["FlintBend"])
    scene.set_actor_label("Flint Bend • Road and daylight")
    start = actors.spawn_actor_from_class(u.PlayerStart, u.Vector(-26000, 195, 96))
    if not start or not levels.save_current_level():
        raise RuntimeError("Failed to save Flint Bend")
u.log("Flint Bend assets ready")
