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


def asphalt(fine=False):
    s = Surface("ShowcaseRoad" if fine else "Asphalt")
    lane = s.coord(1)
    a, n, r = s.scan("asphalt_04", s.uv_math("return P.xy*.0035;", P=s.pos))
    b, m2, r2 = s.scan("asphalt_02", s.uv_math("return float2(dot(P.xy,float2(.83,.56)),dot(P.xy,float2(-.56,.83)))*.00121;", P=s.pos))
    # Flowing travel bands in local cross section metres. The world samples keep
    # repair, paint and fracture locations continuous across road section borders.
    mix = s.math("Crown, wheelpaths, longitudinal seams and oxidation", """
float2 p=P.xy*.01;
float x=abs(Lane.x);
float age=smoothstep(-.53,.73, sin(dot(p,float2(.101,.079)))+.63*sin(dot(p,float2(.33,-.15)))+.31*cos(p.y*.68));
float edge=Lane.y;
float wander=.042*sin(.35*p.x+.22*p.y)+.058*sin(.32*p.y-.1*p.x);
float trace=abs(abs(x-.5*edge+wander)-.802);
float contact=(1.-smoothstep(.015,.53,trace))*(.64+.36*age);
float rough=smoothstep(edge-.46,edge+.08,x+(.11*A.r-.03));
float seam=1.-smoothstep(.002,.035,abs(x-.044*sin(.6*p.x+.7*p.y)-.082*A.r));
return float3(age,step(.5,edge)*contact,step(.5,edge)*(.31*seam+.19*rough));
""",3,-805,P=s.pos,Lane=lane,A=a)
    extra = {}
    if fine:
        extra["Dust"], = s.scan("gravel_ground_01", s.uv_math("return P.xy*.0047;", P=s.pos), ("diff",))
        extra["Along"] = s.pos
    paint_code = """
float3 c=pow(max(Tint.rgb,.0001),2.2);
float3 aggregate=clamp(A.rgb*4.7,.27,1.57);
float3 coarse=clamp(B.rgb*10.,.08,1.85);
float3 asphalt=aggregate*lerp(1.,coarse,.19+.54*Wear.x)*float3(.89,.94,1.01);
float paint=smoothstep(.39,.53,c.r);
float grain=(A.g-.16)*2.55+(B.r-.1)*1.3;
float x=abs(Lane.x);
float boundary=(x<.4) ? abs(x-.1125) : abs(x-Lane.y-.0575);
float lip=smoothstep(.024,.062,boundary);
float chip=smoothstep(-.36,.35,grain+.28-.41*lip);
float3 pavement=c*asphalt*(.75+.08*Wear.x-.146*Wear.y-Wear.z);
float3 stripe=c*clamp(.59+.28*aggregate,.5,1.09)*float3(.99,.87,.86);
"""
    if fine:
        # The gravel maps supply continuous aggregate-scale interruptions in
        # both the painted edge and the grit lying outside the travel band.
        paint_code += """
float grit=saturate((Dust.g-.19)*4.+.46);
float spots=(A.g-.15)*3.1+(B.r-.086)*2.6+.62*(grit-.5);
float scuff=.24*Wear.x+.15*lip;
float coverage=smoothstep(-.31,.045,spots+.31-scuff);
float3 road=lerp(pavement,lerp(.071*asphalt,stripe,.07+.93*coverage),paint);
float2 world=Along.xy*.01;
float irregular=.039*sin(dot(world,float2(2.83,1.55)))+.011*cos(dot(world,float2(12.2,8.3)));
float margin=step(.5,Lane.y)*smoothstep(-.046,.127,x-Lane.y-.115+irregular+.125*(grit-.5));
float band=1.-smoothstep(.006,.039,abs(x-Lane.y+.209+.055*spots+irregular));
road*=1.-.29*band*step(.5,Lane.y)*Wear.x;
return lerp(road,Dust.rgb*float3(.78,.735,.67),.68*margin);
"""
    else:
        paint_code += "return lerp(pavement,lerp(.076*asphalt,stripe,.22+.78*chip),paint);"
    s.output("BASE_COLOR", s.math("Patched bitumen, embedded gravel, chipped paint", paint_code,
                                 Tint=s.tint,A=a,B=b,Wear=mix,Lane=lane,**extra))
    s.output("NORMAL", s.math("Aggregate", "return normalize(float3((A.xy*.82+B.xy*(.33+.49*Wear.x))*(1.-.27*Wear.y),1.));", A=n,B=m2,Wear=mix))
    s.output("ROUGHNESS", s.math("Wear", "return clamp(.29+.35*A.r+.26*B.r-.13*step(.7,C.r)-.17*W.y,.41,.91);", 1, A=r,B=r2,C=s.tint,W=mix))
    s.save()


def ground():
    s = Surface("Ground")
    layers = s.coord(1)
    roots = s.node(u.MaterialExpressionTextureSampleParameter2D,-1100)
    roots.set_editor_property("parameter_name","RootShade")
    roots.set_editor_property("texture",assets.load_asset(root+"/Scans/asphalt_02_rough_1k"))
    roots.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    shade_pos=s.uv_math("return saturate((P.xy*.01+float2(3900.,4100.))/9216.);",P=s.pos)
    if not m.connect_material_expressions(shade_pos,"",roots,"UVs"):
        raise RuntimeError("Root shade UV")
    s.output("AMBIENT_OCCLUSION",s.math("Canopy ambient occlusion","return 1.-.81*Root.r;",1,Root=roots))
    a, n, r = s.scan("leafy_grass",s.uv_math("return P.xy*.0021;", P=s.pos))
    b, k, t = s.scan("leaves_forest_ground",s.uv_math("return float2(P.x*.6-P.y*.8,P.x*.8+P.y*.6)*.00355;", P=s.pos))
    c, l, u2 = s.scan("rock_face_04",s.uv_math("return P.xy*.0011;", P=s.pos))
    mask = s.math("Leaf litter, exposed rock and bank", """
float breakup=saturate(A.g*2.2+B.r*.45);
float woods=smoothstep(.25,.98,Layers.x+.36*(breakup-.52)+.67*Root.r);
float steep=saturate(Layers.y*.79+.46*(C.g-.12)-.38*Root.r);
return float2(woods*.76,max(steep,smoothstep(110.,550.,-P.z)));
""",2,-805,Layers=layers,A=a,B=b,C=c,P=s.pos,Root=roots)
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
float3 soil=lerp(lerp(grass,duff,Weights.x),stone,Weights.y);
float3 cleared=lerp(soil,soil*.36+B.rgb*float3(.16,.14,.095),Root.r);
return cleared*(1.-.31*Root.r);
""",Tint=s.tint,A=a,B=b,C=c,Weights=mask,P=s.pos,Root=roots))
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
float strength=.014+.083*Bed.y;
return float3(float2(s+t+.54*crest,c+t-.7*s)*strength,
saturate(Bed.y*(.57+.24*crest+.24*t+.18*c)+.27*saturate(1.-Bed.x)*saturate(t+c)));
""",3,-895,P=s.pos,TimeS=clock,Bed=layers)
    s.output("NORMAL",s.math("Ripples","return normalize(float3(W.xy,1.));",W=waves))
    s.output("BASE_COLOR",s.math("Shallows, deep pool and froth","""
float3 lake=lerp(float3(.116,.131,.064),float3(.009,.047,.045),smoothstep(.1,3.9,Bed.x));
float fresnel=pow(1.-saturate(dot(normalize(float3(W.xy,1.)),Eye.xyz)),4.);
return lerp(lake+fresnel*float3(.045,.083,.107),float3(.68,.76,.72),smoothstep(.38,.89,W.z));
""",Bed=layers,W=waves,Eye=eye))
    s.output("ROUGHNESS",s.math("Foam","return .205+.48*W.z;",1,W=waves))
    s.save()


def foliage(fine=False):
    s = Surface("Twigs" if fine else "Leaves", plants=True)
    s.mat.set_editor_property("opacity_mask_clip_value", .37)
    s.mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    role = s.coord(2)
    clock = s.node(u.MaterialExpressionTime)
    a,n,r = s.scan("jolcham_oak_bark_01",s.uv_math("return UV.xy*float2(.75,-.58);",UV=s.uv))
    sheet = s.node(u.MaterialExpressionTextureSample, -1100)
    sheet.set_editor_property("texture",assets.load_asset(root+("/CountyTwigs" if fine else "/CountyBoughs")))
    sheet.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    def with_alpha(title, code, size, **inputs):
        expr = s.math(title, code, size, **inputs, Coverage=sheet)
        if not m.connect_material_expressions(sheet,"A",expr,"Coverage"):
            raise RuntimeError("Branch opacity")
        return expr
    s.output("OPACITY_MASK",with_alpha("Bough silhouette",
        "return Role.y<.49 ? 1. : Coverage.r;",1,Role=role))
    s.output("BASE_COLOR",with_alpha("Wood, fronds and photographed leaves","""
float3 tint=pow(max(Tint.rgb,.001),2.2);
float3 bark=tint*clamp(Bark.rgb*6.5,.28,1.8);
float3 color=Leaf.rgb / max(.6,Coverage.r);
float3 blade=color*float3(1.17,.81,1.21)*tint;
return Role.y<.1 ? bark : (Role.y<.49 ? tint : blade);
""",3,Tint=s.tint,Bark=a,Leaf=sheet,Role=role))
    s.output("SUBSURFACE_COLOR",s.math("Green light transmission","""
return (Role.y<.49) ? float3(0.,0.,0.) : Leaf.rgb*float3(.51,.39,.21)*Tint.rgb;
""",Leaf=sheet,Tint=s.tint,Role=role))
    s.output("NORMAL",s.math("Bark relief","return normalize(float3(N.xy*(Role.y<.1 ? .69 : .025),1.));",N=n,Role=role))
    s.output("ROUGHNESS",s.math("Leaf cuticle","return (Role.y<.1) ? .45+.45*R.r : .83;",1,R=r,Role=role))
    s.output("SPECULAR",s.math("Soft leaf highlights","return Role.y<.1 ? .27 : .16;",1,Role=role))
    s.output("WORLD_POSITION_OFFSET",s.math("Summer breeze", """
float2 p=P.xy*.01;
float amount=Role.y<.1 ? 0. : (Role.y<.48 || Role.y>.94 ? saturate(Role.x*2.4)*2.3 : smoothstep(.3,13.,Role.x)*8.);
float wave=.72*sin(dot(p,float2(.112,.157))+TimeS*1.38)+.28*cos(TimeS*2.24+p.x*.68+p.y*.4);
return float3(1.,.49,.09)*wave*amount;
""",P=s.pos,Role=role,TimeS=clock))
    s.save()


args = u.SystemLibrary.get_command_line()
if "-CountyFineOnly" in args:
    asphalt(True)
    foliage(True)
elif "-CountyGroundOnly" in args:
    ground()
elif "-CountyRoadOnly" in u.SystemLibrary.get_command_line():
    asphalt()
    river()
elif "-CountyLeavesOnly" not in u.SystemLibrary.get_command_line():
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
if not any(flag in u.SystemLibrary.get_command_line() for flag in ("-CountyRoadOnly","-CountyGroundOnly","-CountyFineOnly")):
    foliage()
    if "-CountyVegetationOnly" not in args and "-CountyLeavesOnly" not in args:
        asphalt(True)
        foliage(True)
