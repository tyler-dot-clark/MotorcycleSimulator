"""Author County surface graphs. Use -AllowCommandletRendering. See Docs/COUNTY_ART.md."""
import unreal as u

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
m = u.MaterialEditingLibrary
props = u.MaterialProperty
root = "/Game/County"


class Surface:
    def __init__(self, name, plants=False, instances=False):
        self.name = "M_" + name
        key = root + "/" + self.name
        self.mat = assets.load_asset(key) if assets.does_asset_exist(key) else None
        if self.mat:
            m.delete_all_material_expressions(self.mat)
        else:
            self.mat = tools.create_asset(self.name, root, u.Material, u.MaterialFactoryNew())
        self.mat.set_editor_property("two_sided", True)
        if plants:
            self.mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        if instances or plants:
            m.set_base_material_usage(self.mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        self.rows = {}
        self.tint = self.node(u.MaterialExpressionVertexColor)
        self.pos = self.node(u.MaterialExpressionWorldPosition)
        self.uv = self.coord(0)

    def node(self, kind, x=-1850):
        y = self.rows.get(x, -540)
        self.rows[x] = y + 275
        return m.create_material_expression(self.mat, kind, x, y)

    def coord(self, index):
        out = self.node(u.MaterialExpressionTextureCoordinate)
        out.set_editor_property("coordinate_index", index)
        return out

    def math(self, title, code, size=3, column=-420, **nodes):
        out = self.node(u.MaterialExpressionCustom, column)
        inputs = []
        for name in nodes:
            arg = u.CustomInput()
            arg.set_editor_property("input_name", name)
            inputs.append(arg)
        out.set_editor_property("description", title)
        out.set_editor_property("inputs", inputs)
        out.set_editor_property("output_type", getattr(u.CustomMaterialOutputType, "CMOT_FLOAT"+str(size)))
        out.set_editor_property("code", code)
        for name, src in nodes.items():
            if not m.connect_material_expressions(src, "", out, name):
                raise RuntimeError(title + " / " + name)
        return out

    def output(self, slot, expr):
        if not m.connect_material_property(expr, "", getattr(props, "MP_"+slot)):
            raise RuntimeError(slot)

    def uv_math(self, code, **args):
        return self.math("Surface scale", code, 2, -1490, **args)

    def scan(self, name, coords, channels=("diff", "nor_dx", "rough")):
        samples = []
        for channel in channels:
            path = f"{root}/Scans/{name}_{channel}_1k"
            tex = assets.load_asset(path)
            if not tex:
                raise RuntimeError(path)
            sample = self.node(u.MaterialExpressionTextureSample, -1100)
            sample.set_editor_property("texture", tex)
            mode = {"diff":"COLOR", "nor_dx":"NORMAL", "rough":"LINEAR_COLOR"}[channel]
            sample.set_editor_property("sampler_type", getattr(u.MaterialSamplerType, "SAMPLERTYPE_"+mode))
            if not m.connect_material_expressions(coords, "", sample, "UVs"):
                raise RuntimeError("Texture coordinates " + name)
            samples.append(sample)
        return samples

    def save(self):
        m.recompile_material(self.mat)
        if not assets.save_loaded_asset(self.mat, False):
            raise RuntimeError(self.name)
        u.log("County surface ready " + self.name)


def asphalt():
    s = Surface("Asphalt")
    a, n, r = s.scan("asphalt_04", s.uv_math("return P.xy*.0032;", P=s.pos))
    b, m2, r2 = s.scan("asphalt_02", s.uv_math("return float2(dot(P.xy,float2(.83,.56)),dot(P.xy,float2(-.56,.83)))*.00121;", P=s.pos))
    # Vertex color carries the chosen paint, wear strips and starting value for each district.
    mix = s.math("Old paving and repaired sections", """
float2 p = P.xy*.01;
return smoothstep(-.46,.68, sin(dot(p,float2(.101,.079)))+.63*sin(dot(p,float2(.33,-.15)))+.31*cos(p.y*.68));
""", 1, -805, P=s.pos)
    s.output("BASE_COLOR", s.math("Oxidation, cracks, reflective paint wear", """
float3 c=pow(max(Tint.rgb,.0001),2.2);
float3 aggregate=clamp(A.rgb*4.7,.36,1.57);
float3 coarse=clamp(B.rgb*10.,.12,1.85);
float wear=dot(B.rgb,float3(2.1,6.8,1.1));
float3 asphalt=aggregate*lerp(1.,coarse,.19+.54*Age)*float3(.91,.94,.98);
float paint=smoothstep(.39,.53,c.r);
float chip=smoothstep(.17,.65,wear+1.7*(A.g-.175));
float3 pavement=c*asphalt*(.79+.09*Age);
return lerp(pavement,lerp(.084*asphalt,c*clamp(.57+.36*aggregate,.58,1.15),.38+.62*chip),paint);
""", Tint=s.tint, A=a, B=b, Age=mix))
    s.output("NORMAL", s.math("Aggregate", "return normalize(float3(A.xy*.71+B.xy*(.26+.54*Age),1.));", A=n, B=m2, Age=mix))
    s.output("ROUGHNESS", s.math("Wear", "return clamp(.32+.36*A.r+.27*B.r-.16*step(.7,C.r),.45,.92);", 1, A=r,B=r2,C=s.tint))
    s.save()


def ground():
    s = Surface("Ground")
    layers = s.coord(1)
    a, n, r = s.scan("leafy_grass",s.uv_math("return P.xy*.0021;", P=s.pos))
    b, k, t = s.scan("leaves_forest_ground",s.uv_math("return float2(P.x*.6-P.y*.8,P.x*.8+P.y*.6)*.00355;", P=s.pos))
    c, l, u2 = s.scan("rock_face_04",s.uv_math("return P.xy*.0011;", P=s.pos))
    mask = s.math("Leaf litter, exposed rock and bank", """
float breakup=saturate(A.g*2.2+B.r*.45);
float woods=smoothstep(.32,1.,Layers.x+.38*(breakup-.52));
float steep=saturate(Layers.y+.32*(C.g-.12));
return float2(woods*.76,max(steep,smoothstep(110.,550.,-P.z)));
""",2,-805,Layers=layers,A=a,B=b,C=c,P=s.pos)
    s.output("BASE_COLOR",s.math("Glades, canopy shade and eroded banks","""
float3 c=pow(max(Tint.rgb,.0001),2.2);
float2 xy=P.xy*.01;
float patch=sin(.131*xy.x+.04*xy.y)+.76*cos(.15*xy.y+.019*xy.x)+.38*sin(dot(xy,float2(.514,.31)));
float meadow=smoothstep(-1.5,1.67,patch+1.1*(A.g-.2));
float swath=.5+.5*sin(1.28*xy.x+.17*xy.y+.28*sin(xy.y*.079));
float3 pasture=lerp(float3(.48,.68,.71),float3(.94,1.06,.83),meadow);
float3 grass=c*clamp(.28+3.65*A.rgb,.3,1.65)*lerp(pasture*(.9+.1*swath),float3(.86,.95,.82),Weights.x);
float3 duff=lerp(c*clamp(.36+B.g*5.,.28,1.56),B.rgb*float3(.46,.53,.48),.45);
float3 stone=lerp(c*.57,C.rgb*float3(.95,1.,1.1),.62);
return lerp(lerp(grass,duff,Weights.x),stone,Weights.y);
""",Tint=s.tint,A=a,B=b,C=c,Weights=mask,P=s.pos))
    s.output("NORMAL",s.math("Micro relief","return normalize(float3(lerp(lerp(A.xy,B.xy,Weights.x),C.xy,Weights.y)*.61,1.));",A=n,B=k,C=l,Weights=mask))
    s.output("ROUGHNESS",s.math("Dry ground","return .53+.42*lerp(lerp(A.r,B.r,Weights.x),C.r,Weights.y);",1,A=r,B=t,C=u2,Weights=mask))
    s.save()

def solid(name, scan, scale, gain, metallic=0., normal=.63):
    # Construction pieces share the same scanned material with the mesh batches.
    instance = name in ("Metal","Concrete","Wood","Brick")
    s = Surface(name, instances=instance)
    if instance:
        # World alignment keeps a plank or brick at constant scale for any box size.
        coords = s.uv_math("""
float3 f=abs(cross(ddx(P.xyz), ddy(P.xyz)));
float2 uv=(f.z>max(f.x,f.y)) ? P.xy : float2(f.x>f.y ? P.y : P.x,-P.z);
return uv*""" + str(.01 / scale) + ";", P=s.pos)
    else:
        coords = s.uv_math("return UV.xy/"+str(scale)+";", UV=s.uv)
    a,n,r = s.scan(scan,coords)
    param = s.node(u.MaterialExpressionVectorParameter)
    param.set_editor_property("parameter_name","Color")
    param.set_editor_property("default_value",u.LinearColor(1,1,1,1))
    s.output("BASE_COLOR",s.math("Minerals and fibers","""
float3 c=pow(max(Tint.rgb,.0001),2.2)*Pigment.rgb;
float3 detail=clamp(D.rgb*"""+str(gain)+""",.22,2.2);
return c*(.21+.79*detail);
""",Tint=s.tint,Pigment=param,D=a))
    s.output("NORMAL",s.math("Relief","return normalize(float3(N.xy*"+str(normal)+",1.));",N=n))
    s.output("ROUGHNESS",s.math("Weathering","return saturate("+str(.32-.14*metallic)+"+.56*R.r);",1,R=r))
    if metallic:
        s.output("METALLIC",s.math("Oxidation","return saturate(.75-abs(D.r-D.b)*1.58);",1,D=a))
    s.save()


def river():
    s = Surface("Water")
    clock = s.node(u.MaterialExpressionTime)
    eye = s.node(u.MaterialExpressionCameraVectorWS)
    # UV1 holds depth in metres and local turbulence from piers and the spillway.
    layers = s.coord(1)
    waves = s.math("Current, riffles and wind", """
float2 p=P.xy*.01;
float2 drift=float2(.024,-.47)*TimeS;
float2 a=p+drift;
float2 b=p*1.76+drift*.76;
float s=sin(a.x*4.23+a.y*7.88+sin(b.x*1.45+b.y*1.66));
float t=cos(b.x*5.67-b.y*4.53+sin(a.y*6.));
float c=cos(a.x*3.-a.y*17.+sin(a.x*.9));
float crest=sin(a.y*32.+a.x*6.+t*2.36+sin(b.x*4.));
float strength=.029+.092*Bed.y;
return float3(float2(s+t+.54*crest,c+t-.7*s)*strength,
saturate(Bed.y*(.57+.24*crest+.24*t+.18*c)+.27*saturate(1.-Bed.x)*saturate(t+c)));
""",3,-895,P=s.pos,TimeS=clock,Bed=layers)
    s.output("NORMAL",s.math("Ripples","return normalize(float3(W.xy,1.));",W=waves))
    s.output("BASE_COLOR",s.math("Shallows, deep pool and froth","""
float3 lake=lerp(float3(.116,.131,.064),float3(.009,.047,.045),smoothstep(.1,3.9,Bed.x));
float fresnel=pow(1.-saturate(dot(normalize(float3(W.xy,1.)),Eye.xyz)),4.);
return lerp(lake+fresnel*float3(.088,.137,.162),float3(.68,.76,.72),smoothstep(.38,.89,W.z));
""",Bed=layers,W=waves,Eye=eye))
    s.output("ROUGHNESS",s.math("Foam","return .105+.51*W.z;",1,W=waves))
    s.save()


def foliage():
    s = Surface("Leaves",plants=True)
    role=s.coord(2)
    edge=s.coord(1)
    clock=s.node(u.MaterialExpressionTime)
    a,n,r=s.scan("jolcham_oak_bark_01",s.uv_math("return UV.xy*float2(.75,-.58);",UV=s.uv))
    # Overlapping pairs of pointed leaflets break up the silhouettes of the sprays.
    # Gradually collapse to the low frequency coverage as they get smaller than pixels.
    leaves="""
struct Canopy {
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
Canopy field;
float2 p=Coords.xy;
float branch=field.f(p*2.8);
float2 uv=p*float2(7.2,9.8)+float2(1.22*field.f(p*4.5),1.7*branch);
float fade=1.-smoothstep(.34,1.4,max(length(ddx(uv)),length(ddy(uv))));
float2 a=frac(uv)-.5;
float2 b=frac(uv.yx+float2(.47,.48))-.5;
a.x+=a.y*(.46+field.h(floor(uv))*.54);
b.x-=b.y*(.56+field.h(floor(uv.yx+float2(.47,.48)))*.51);
float2 margins=float2(abs(a.x),abs(b.x))*2.7+pow(abs(float2(a.y,b.y))*2.,1.52);
float cover=saturate(3.6*(.98-min(margins.x,margins.y)));
float midrib=1.-smoothstep(.012,.043,abs(margins.x<margins.y ? a.x : b.x));
float blade=lerp(field.f(p*float2(14.,19.)),cover*.76+.24*midrib,fade*.48);
"""
    s.output("BASE_COLOR",s.math("Leaf clusters, sun flecks and bark",leaves+"""
float3 tint=pow(max(Tint.rgb,.0001),2.2);
float3 bark=tint*clamp(Bark.rgb*6.7,.24,1.9);
float mottling=.20+.72*branch+.68*blade+.58*field.f(p*23.);
float3 hue=lerp(float3(.71,.88,.79),float3(1.25,1.11,.85),blade);
return lerp(bark,tint*hue*mottling,step(.1,Role.y));
""",Coords=s.uv,Tint=s.tint,Bark=a,Role=role))
    s.output("NORMAL",s.math("Bark relief","return normalize(float3(N.xy*(Role.y<.1 ? .69 : .07),1.));",N=n,Role=role))
    s.output("ROUGHNESS",s.math("Cuticle","return (Role.y<.1) ? .45+.45*R.r : .78;",1,R=r,Role=role))
    s.output("OPACITY_MASK",s.math("Leaf gaps",leaves+"""
float border=min(min(Edge.x,Edge.y),1.-Edge.x-Edge.y);
float breakup=branch*.31+blade*.41+field.f(p*34.)*.28;
float density=Role.y>.83 ? .59 : .64;
return Role.y<.5 ? 1. : step(density-saturate(border*6.)*.26,breakup);
""",1,Coords=s.uv,Edge=edge,Role=role))
    s.output("WORLD_POSITION_OFFSET",s.math("Summer breeze", """
float2 p=P.xy*.01;
float amount=Role.y<.1 ? 0. : (Role.y<.48 ? saturate(Role.x*2.4)*2.3 : smoothstep(1.5,13.,Role.x)*7.);
float wave=.72*sin(dot(p,float2(.112,.157))+TimeS*1.38)+.28*cos(TimeS*2.24+p.x*.68+p.y*.4);
return float3(1.,.49,.09)*wave*amount;
""",P=s.pos,Role=role,TimeS=clock))
    s.save()


ground()
if "-CountyVegetationOnly" not in u.SystemLibrary.get_command_line():
    asphalt()
    solid("Gravel","gravel_ground_01",3.4,3.1)
    solid("Rock","rock_face_04",4.2,8.4)
    solid("Concrete","rough_concrete",2.7,1.66)
    solid("Wood","wood_planks_grey",2.1,9.2)
    solid("Brick","brick_wall_04",2.3,6.3)
    solid("Metal","rusty_metal_02",2.45,2.5,.7,.34)
    river()
foliage()
