"""UE Python commandlet. Duplicate just the Roadside inner crown for the pilot."""
import unreal as u


def prepare():
    lib = u.EditorAssetLibrary
    edit = u.MaterialEditingLibrary
    src = "/Game/County/M_RoadsideBough"
    flip = "-TreeStreakFlip" in u.SystemLibrary.get_command_line()
    dst = src + ("Flip" if flip else "Volume")
    mat = lib.load_asset(dst) if lib.does_asset_exist(dst) else lib.duplicate_asset(src, dst)
    mask = edit.get_material_property_input_node(mat, u.MaterialProperty.MP_OPACITY_MASK)
    candidates = [node for node in edit.get_inputs_for_material_expression(mat, mask)
                  if isinstance(node, u.MaterialExpressionCustom)
                  and node.get_editor_property("description") == "Branch gaps"]
    if len(candidates) != 1:
        raise RuntimeError("Expected one shared Branch gaps node")
    node = candidates[0]
    code = node.get_editor_property("code")
    if flip:
        if code.count("float2(.49,-.77)") != 1 and "float2(-.49,.77)" not in code:
            raise RuntimeError("Roadside slope changed")
        code = code.replace("float2(.49,-.77)", "float2(-.49,.77)")
    else:
        code = volume()
    node.set_editor_property("code", code)
    edit.recompile_material(mat)
    if not lib.save_loaded_asset(mat, False):
        raise RuntimeError(dst)
    u.log("Tree study saved " + dst)


def volume():
    # Trilinear smooth value noise. A third blend axis scales variance by
    # 26/35. Restore the contrast of the two-axis control before its mask.
    return """
struct CrownField {
    float4 H(uint4 n) {
        n=(n^(n>>16))*2246822519u;
        n=(n^(n>>13))*3266489917u;
        return float4(n^(n>>16))*(1.0/4294967296.0);
    }
    float N(float3 p) {
        uint3 q=asuint(int3(floor(p)));
        float3 a=frac(p);
        a=a*a*(3.-2.*a);
        uint seed=q.x*1597334677u+q.y*3812015801u+q.z*2798796415u;
        uint4 xy=seed+uint4(0u,1597334677u,3812015801u,1114383182u);
        float4 cells=lerp(H(xy),H(xy+2798796415u),a.z);
        float2 rows=lerp(cells.xz,cells.yw,a.x);
        return saturate(.5+1.16*(lerp(rows.x,rows.y,a.y)-.5));
    }
};
CrownField f;
float3 p=P*.01;
float3 q=(2./3.)*(p.x+p.y+p.z)-p;
return float3(f.N(q*2.8),f.N(p*8.5),f.N(q.zxy*.82));
"""


prepare()
