"""Re-anchor the copied farm finishes to their GIS owner, in centimetres.

Run in the simulator editor commandlet only, after local dependency staging.
The actual ArtLab graphs, their noise and wear remain the source recipes.
"""
import unreal as u
from pathlib import Path


def build():
    if Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).name != "MotorcycleSimulator":
        raise RuntimeError("Craft edits require the simulator project")
    edit = u.MaterialEditingLibrary
    assets = u.EditorAssetLibrary
    for package, offsets in [
        ("Farm_1226/M_Oxide", "float3(3400.,-12359.,0.)"),
        ("Farm_1226/M_Recess", "float3(0.,-12359.,0.)"),
        ("Farm_1226/M_Wood", "float3(128.,0.,0.)"),
        ("Batch01/Materials/M_Metal", "float3(0.,0.,0.)"),
        ("Pasture3E/M_Tube", "float3(763.,0.,0.)"),
    ]:
        mat = u.load_asset("/Game/ArtLab/" + package)
        assert mat, package
        source = u.find_object(mat, "MaterialExpressionWorldPosition_0")
        assert source, package
        expressions = []
        for i in range(40):
            expr = u.find_object(mat, "MaterialExpressionCustom_" + str(i))
            if not expr:
                continue
            code = expr.get_editor_property("code")
            if "Farm owner coordinates" in code:
                break
            if "Loc." in code:
                expressions.append(expr)
        else:
            assert expressions, package
            origin = edit.create_material_expression(mat, u.MaterialExpressionVectorParameter, -2100, 140)
            origin.set_editor_property("parameter_name", "FarmOrigin")
            yaw = edit.create_material_expression(mat, u.MaterialExpressionScalarParameter, -2100, 400)
            yaw.set_editor_property("parameter_name", "FarmYaw")
            frame = edit.create_material_expression(mat, u.MaterialExpressionCustom, -1500, 230)
            pins = {"Pos": source, "Origin": origin, "Heading": yaw}
            inputs = []
            for name in pins:
                item = u.CustomInput()
                item.set_editor_property("input_name", name)
                inputs.append(item)
            frame.set_editor_property("inputs", inputs)
            frame.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
            # Project the old Y-long roof into the new owner's ridge direction.
            axes = "float2(y,x)" if package.endswith("M_Metal") else "float2(x,y)"
            frame.set_editor_property("code", """
// Farm owner coordinates
float3 p=Pos.xyz-Origin.rgb;
float x=dot(p.xy,float2(cos(Heading),sin(Heading)));
float y=dot(p.xy,float2(-sin(Heading),cos(Heading)));
return float3(""" + axes + ",p.z)+" + offsets + ";")
            for name, node in pins.items():
                assert edit.connect_material_expressions(node, "", frame, name), name
            for expr in expressions:
                assert edit.connect_material_expressions(frame, "", expr, "Loc"), package
            edit.recompile_material(mat)
            assert assets.save_loaded_asset(mat, False), package
            u.log("Farm owner coordinates bound " + package)
