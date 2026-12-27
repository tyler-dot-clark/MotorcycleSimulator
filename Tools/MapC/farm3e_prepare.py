"""UE local-only preparation of the audited ArtLab copies."""
from pathlib import Path
import json
import runpy
import unreal as u

folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"FlintCounty3E"
manifest=json.loads((folder/("Extended.json" if (folder/"Extended.json").exists() else "Assets.json")).read_text())
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem) or u.EditorStaticMeshLibrary
prop=u.MaterialProperty.MP_OPACITY_MASK
inventory={}


def fields(obj,**kwargs):
    for k,v in kwargs.items():
        obj.set_editor_property(k,v)
    return obj


def connect(a,b,pin,channel=""):
    if not edit.connect_material_expressions(a,channel,b,pin):
        raise RuntimeError((a,b,pin))


def material(mat):
    name=mat.get_name()
    mat.set_editor_property("used_with_instanced_static_meshes",True)
    if name in ("M_OakLeaf","M_Bark") or name.startswith(("M_41","M_42","M_Weed","M_Hedgerow")):
        mat.set_editor_property("dithered_lod_transition",True)
        original=edit.get_material_property_input_node(mat,prop)
        if original and not u.find_object(mat,"MaterialExpressionPerInstanceFadeAmount_0"):
            fade=edit.create_material_expression(mat,u.MaterialExpressionPerInstanceFadeAmount,-850,910)
            alpha=edit.create_material_expression(mat,u.MaterialExpressionCustom,-370,975)
            alpha.set_editor_property("inputs",[fields(u.CustomInput(),input_name=n) for n in ("Cut","Visibility")])
            alpha.set_editor_property("code","return Cut.r*step(InterleavedGradientNoise(Parameters.SvPosition.xy,0),Visibility.r);")
            alpha.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT1)
            pin=edit.get_material_property_input_node_output_name(mat,prop)
            connect(original,alpha,"Cut",str(pin) if str(pin)!="None" else "")
            connect(fade,alpha,"Visibility")
            assert edit.connect_material_property(alpha,"",prop)
    if name=="M_OakLeaf" or name.startswith(("M_41","M_42","M_Weed","M_Hedgerow")):
        # Preserve scanned pigmentation. Tilt card normals into the canopy
        # to avoid black backs on the shaded side of two-sided masked leaves.
        normal=edit.get_material_property_input_node(mat,u.MaterialProperty.MP_NORMAL)
        if not normal or not isinstance(normal,u.MaterialExpressionCustom) or normal.get_editor_property("description")!="County canopy":
            vertex=edit.create_material_expression(mat,u.MaterialExpressionVertexNormalWS,-810,1230)
            norm=edit.create_material_expression(mat,u.MaterialExpressionCustom,-250,1160)
            norm.set_editor_property("description","County canopy")
            norm.set_editor_property("inputs",[fields(u.CustomInput(),input_name="Leaf")])
            norm.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT3)
            norm.set_editor_property("code","return normalize(float3(Leaf.xy*.64,abs(Leaf.z)*.5+.54));")
            transfer=edit.create_material_expression(mat,u.MaterialExpressionVertexInterpolator,-510,1230)
            connect(vertex,transfer,"")
            connect(transfer,norm,"Leaf")
            mat.set_editor_property("tangent_space_normal",False)
            assert edit.connect_material_property(norm,"",u.MaterialProperty.MP_NORMAL)
        normal=edit.get_material_property_input_node(mat,u.MaterialProperty.MP_NORMAL)
        if name!="M_OakLeaf" and "Relief" not in normal.get_editor_property("code"):
            source=None
            for i in range(28):
                tex=u.find_object(mat,f"MaterialExpressionTextureSample_{i}")
                if tex and tex.get_editor_property("texture") and tex.get_editor_property("texture").get_name().endswith("_Normal"):
                    source=tex
                    break
            if source is None:
                raise RuntimeError("Missing blade relief "+name)
            normal.set_editor_property("inputs",list(normal.get_editor_property("inputs"))+[fields(u.CustomInput(),input_name="Relief")])
            normal.set_editor_property("code","return normalize(float3(Leaf.xy*.56,abs(Leaf.z)*.5+.57)+.48*mul(float3(Relief.xy,0.),Parameters.TangentToWorld));")
            connect(source,normal,"Relief")
        if name.startswith(("M_Hedgerow","M_OakLeaf")):
            channel=u.MaterialProperty.MP_BASE_COLOR
            color=edit.get_material_property_input_node(mat,channel)
            if not isinstance(color,u.MaterialExpressionCustom) or color.get_editor_property("description")!="County leaf":
                tint=edit.create_material_expression(mat,u.MaterialExpressionCustom,-165,195)
                tint.set_editor_property("description","County leaf")
                tint.set_editor_property("inputs",[fields(u.CustomInput(),input_name="Existing")])
                tint.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT3)
                tint.set_editor_property("code","return Existing.rgb*float3(1.12,1.36,.80)+float3(.011,.026,.003);" if name=="M_OakLeaf" else
                    "return Existing.rgb*float3(.62,1.06,.48);")
                connect(color,tint,"Existing")
                assert edit.connect_material_property(tint,"",channel)
    if name=="M_Rake":
        for index in range(12):
            expr=u.find_object(mat,"MaterialExpressionCustom_"+str(index))
            if not expr:
                continue
            code=expr.get_editor_property("code")
            if "max(0.,Loc.z)" in code:
                pivot=edit.create_material_expression(mat,u.MaterialExpressionObjectPositionWS,-1420,535+index*175)
                expr.set_editor_property("inputs",list(expr.get_editor_property("inputs"))+[fields(u.CustomInput(),input_name="Pivot")])
                expr.set_editor_property("code",code.replace("max(0.,Loc.z)","max(0.,Loc.z-Pivot.z+4.87)"))
                connect(pivot,expr,"Pivot")
    edit.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)


def lod(mesh):
    options=u.StaticMeshReductionOptions()
    options.set_editor_property('auto_compute_lod_screen_size',False)
    options.set_editor_property('reduction_settings',[
        fields(u.StaticMeshReductionSettings(),percent_triangles=f,screen_size=size)
        for f,size in [(1.,1.),(.18,.82),(.05,.38),(.012,.175),(.004,.076)]])
    sub.set_lods(mesh,options)
    assert sub.get_lod_count(mesh)==5
    assert lib.save_loaded_asset(mesh,False)


for key in sorted(manifest):
    path="/Game/ArtLab/"+key
    obj=u.load_asset(path)
    if not obj:
        raise RuntimeError("Missing dependency "+path)
    if isinstance(obj,u.Material):
        material(obj)
    if isinstance(obj,u.StaticMesh):
        if key.endswith("SM_Oak") and sub.get_lod_count(obj)<5:
            lod(obj)
        slots=[s.get_editor_property("material_interface").get_path_name() for s in obj.get_editor_property("static_materials")]
        sizes=[sub.get_number_verts(obj,i) for i in range(sub.get_lod_count(obj))]
        inventory[key]=dict(vertices=sizes,materials=slots)
        u.log("Farm3E mesh "+key+" "+str(sizes))
    dependencies=u.AssetRegistryHelpers.get_asset_registry().get_dependencies(
        path,u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)) or []
    inventory.setdefault(key,{})["packages"]=[str(d) for d in dependencies if str(d).startswith('/Game/')]
    for dep in inventory[key]["packages"]:
        if dep.removeprefix("/Game/ArtLab/") not in manifest:
            raise RuntimeError("Out-of-scope dependency "+dep)
(folder/"Prepared.json").write_text(json.dumps(inventory,indent=2))
recipe=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/"Tools/MapC/farm3e_craft.py"
if recipe.is_file():
    runpy.run_path(str(recipe))["build"]()
u.log("Farm3E preparation complete")
