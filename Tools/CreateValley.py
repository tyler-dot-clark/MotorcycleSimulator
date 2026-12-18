"""Generate the original Valley foliage shader in the UE Python commandlet."""
import unreal as u

assets = u.EditorAssetLibrary
m = u.MaterialEditingLibrary
if not assets.does_asset_exist("/Game/Flint/M_ValleyLeaves"):
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ValleyLeaves", "/Game/Flint", u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    m.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    def node(kind, x, y):
        return m.create_material_expression(mat, kind, x, y)

    tint = node(u.MaterialExpressionVertexColor, -1050, 0)
    coord = node(u.MaterialExpressionTextureCoordinate, -1050, 180)
    edge = node(u.MaterialExpressionTextureCoordinate, -1050, 380)
    edge.set_editor_property("coordinate_index", 1)
    noise = """
struct LeafField {
    float h(float2 p) {
        float3 q=frac(p.xyx*float3(.1031,.1030,.0973));
        q+=dot(q,q.yzx+33.33);
        return frac((q.x+q.y)*q.z);
    }
    float f(float2 p) {
        float2 a=floor(p), b=frac(p);
        b=b*b*(3.-2.*b);
        return lerp(lerp(h(a),h(a+float2(1,0)),b.x),
                    lerp(h(a+float2(0,1)),h(a+1.),b.x),b.y);
    }
};
LeafField n;
float2 p=Coord.xy;
float clump=n.f(p*3.2);
float leaf=n.f(p*float2(14.,19.));
float3 c=pow(max(Tint.rgb,.0001),2.2);
float green=step(c.r*1.08,c.g);
"""

    def connect(prop, code, output, y):
        op = node(u.MaterialExpressionCustom, -510, y)
        inputs = []
        for name in ("Tint", "Coord", "Edge"):
            item = u.CustomInput()
            item.set_editor_property("input_name", name)
            inputs.append(item)
        op.set_editor_property("inputs", inputs)
        op.set_editor_property("output_type", output)
        op.set_editor_property("code", noise + code)
        for src, key in ((tint, "Tint"), (coord, "Coord"), (edge, "Edge")):
            if not m.connect_material_expressions(src, "", op, key):
                raise RuntimeError(key)
        if not m.connect_material_property(op, "", prop):
            raise RuntimeError(str(prop))

    connect(u.MaterialProperty.MP_BASE_COLOR, """
float mottling=.27+.58*clump+.94*leaf+(.23*n.f(p*41.));
return c*lerp(.8+.4*clump,mottling,green)*float3(.89,1.,.92);
""", u.CustomMaterialOutputType.CMOT_FLOAT3, 0)
    connect(u.MaterialProperty.MP_OPACITY_MASK, """
float border=min(min(Edge.x,Edge.y),1.-Edge.x-Edge.y);
float breakup=clump*.42+leaf*.49+n.f(p*30.)*.09;
return lerp(1.,step(.57-saturate(border*6.)*.27,breakup),green);
""", u.CustomMaterialOutputType.CMOT_FLOAT1, 380)
    rough = node(u.MaterialExpressionConstant, -310, 700)
    rough.set_editor_property("r", .91)
    m.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
    m.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError("Cannot save Valley foliage")
u.log("Valley foliage ready")
