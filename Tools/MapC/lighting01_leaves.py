"""Create a private, optional Lighting 01 variant without editing V06."""
import unreal as u


def prepare(source, destination):
    assets = u.EditorAssetLibrary
    edit = u.MaterialEditingLibrary
    if assets.does_asset_exist(destination):
        raise RuntimeError("Preserve existing material " + destination)
    prop = u.MaterialProperty.MP_SPECULAR
    original = assets.load_asset(source)
    spec = edit.get_material_property_input_node(original, prop)
    if not isinstance(spec, u.MaterialExpressionConstant):
        raise RuntimeError("Check the leaf specular input before duplicating " + source)
    strength = spec.get_editor_property("r")
    u.log(f"Lighting01 source={source} specular={strength}")
    leaf = assets.duplicate_asset(source, destination)
    parameter = edit.create_material_expression(leaf, u.MaterialExpressionScalarParameter, -510, 820)
    parameter.set_editor_property("parameter_name", "LeafSpecular")
    parameter.set_editor_property("default_value", strength)
    if not edit.connect_material_property(parameter, "", prop):
        raise RuntimeError("Cannot connect leaf specular")
    edit.recompile_material(leaf)
    if not assets.save_loaded_asset(leaf, False):
        raise RuntimeError("Cannot save " + destination)
    u.log("Lighting01 prepared " + destination)


prepare("/Game/County/M_RoadsideLeaves", "/Game/County/M_RoadsideLeaves_Lighting01")
