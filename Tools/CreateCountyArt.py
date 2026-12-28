"""Author County surface graphs. Use -AllowCommandletRendering. See Docs/COUNTY_ART.md."""
import unreal as u

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
m = u.MaterialEditingLibrary
props = u.MaterialProperty
root = "/Game/County"


class Surface:
    def __init__(self, name, plants=False, instances=False, folder=root):
        self.name = "M_" + name
        key = folder + "/" + self.name
        self.mat = assets.load_asset(key) if assets.does_asset_exist(key) else None
        if self.mat:
            m.delete_all_material_expressions(self.mat)
        else:
            self.mat = tools.create_asset(self.name, folder, u.Material, u.MaterialFactoryNew())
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

    def amount(self, name):
        param = self.node(u.MaterialExpressionScalarParameter)
        param.set_editor_property("parameter_name", name)
        param.set_editor_property("default_value", 1.)
        return param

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


def asphalt(fine=False, landing=False):
    s = Surface("LandingSeal" if landing else ("ShowcaseRoad" if fine else "Asphalt"))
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
road=lerp(road,Dust.rgb*float3(.78,.735,.67),.68*margin);
"""
        if landing:
            # The scanned stones cross the seam at the gravel's actual scale.
            # Sidewall fretting dies away with the terminal treatment.
            extra["EdgeM"] = s.coord(2)
            extra["Pebble"], = s.scan("gravel_ground_01", s.uv_math("return UV.xy/3.4;",UV=s.uv), ("diff",))
            paint_code += """
float endM=EdgeM.x;
float sideM=Lane.y-abs(Lane.x);
float crumble=.043*sin(dot(world,float2(2.34,3.74)))+.028*cos(dot(world,float2(7.4,-5.6)));
float inward=min(endM,sideM-.033+crumble+.065*smoothstep(.1,2.2,endM));
float runoff=.07*sin(dot(world,float2(5.6,-2.1)))+.035*cos(dot(world,float2(14.2,19.5)));
float loose=inward+runoff+.18*spots-.16*(Pebble.g-.19);
float scatter=(1.-smoothstep(-.08,.30,loose))*(1.-smoothstep(7.,13.,endM));
float3 gritBed=float3(.184,.111,.063)*(.21+.79*clamp(Pebble.rgb*3.1,.22,2.2));
road=lerp(road,gritBed,scatter*.92);
"""
        paint_code += "return road;"
    else:
        paint_code += "return lerp(pavement,lerp(.076*asphalt,stripe,.22+.78*chip),paint);"
    s.output("BASE_COLOR", s.math("Patched bitumen, embedded gravel, chipped paint", paint_code,
                                 Tint=s.tint,A=a,B=b,Wear=mix,Lane=lane,**extra))
    s.output("NORMAL", s.math("Aggregate", "return normalize(float3((A.xy*.82+B.xy*(.33+.49*Wear.x))*(1.-.27*Wear.y),1.));", A=n,B=m2,Wear=mix))
    s.output("ROUGHNESS", s.math("Wear", "return clamp(.29+.35*A.r+.26*B.r-.13*step(.7,C.r)-.17*W.y,.41,.91);", 1, A=r,B=r2,C=s.tint,W=mix))
    s.save()


def ground(farm=None, target=None):
    s = target or Surface(("RoadsideField" if "-Roadside01" in args else "Farm3EField") if farm else "Ground")
    layers = s.coord(1)
    roots = s.node(u.MaterialExpressionTextureSampleParameter2D,-1100)
    roots.set_editor_property("parameter_name","RootShade")
    roots.set_editor_property("texture",assets.load_asset(root+"/Scans/asphalt_02_rough_1k"))
    roots.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    shade_pos=s.uv_math("return saturate((P.xy*.01+float2(3900.,4100.))/9216.);",P=s.pos)
    if not m.connect_material_expressions(shade_pos,"",roots,"UVs"):
        raise RuntimeError("Root shade UV")
    # Fade the local root mask to zero *before* its clamp border. Otherwise
    # every tree touching the last row projects a stripe all the way to the rim.
    roots = s.math("Root map extent in metres","""
float2 p=P.xy*.01+float2(3900.,4100.);
float2 border=min(p,9216.-p);
return Shade.r*smoothstep(2.25,112.,min(border.x,border.y));
""",1,-942,P=s.pos,Shade=roots)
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
    # Vary color and relief below the geometry on the outer slopes. Project
    # two rotated scales independently of the expanding terrain grid.
    canopy, relief = s.scan("leafy_grass",s.uv_math("return float2(.8*P.x-.6*P.y,.6*P.x+.8*P.y)*.000054;",P=s.pos),("diff","nor_dx"))
    mottling, = s.scan("leaves_forest_ground",s.uv_math("return P.xy*.0000213;",P=s.pos),("diff",))
    biome=s.math("Distant woods and exposed crests","""
float2 xy=P.xy*.01;
float beyond=max(abs(xy.x-850.)-4550.,abs(xy.y-300.)-3100.);
float outer=smoothstep(-290.,230.,beyond);
float altitude=smoothstep(12.,84.,P.z*.01);
float cover=saturate(Layers.x*.53+.32*altitude+.44*outer);
float strength=smoothstep(230.,810.,DistanceCm*.01)*cover;
float dapple=clamp((C.g-.14)*2.45+(D.g-.11)*1.53,-.34,.66);
return float3(strength,dapple,outer);
""",3,-730,P=s.pos,Layers=layers,C=canopy,D=mottling,DistanceCm=s.node(u.MaterialExpressionPixelDepth))
    # A third grass scale carries the silhouette of swales and clumps beyond
    # individual blades. Rotate it so repetitions don't line up with the turf.
    field, tuft = s.scan("leafy_grass",s.uv_math("return float2(.28*P.x+.96*P.y,.28*P.y-.96*P.x)*.00049;",P=s.pos),("diff","nor_dx"))
    hay=s.math("Seed, drainage and hay rows","""
float2 p=P.xy*.01;
float pasture=(1.-smoothstep(.19,.76,Layers.x))*(1.-Weights.y)*(1.-Root.r);
float cluster=clamp((G.g-.15)*4.+(D.g-.13)*2.3,-.55,.8);
float swale=sin(.094*p.y+.028*p.x+.91*sin(.034*p.x))+.24*cluster;
float wet=1.-smoothstep(.01,.37,abs(swale));
float field=smoothstep(.12,.76,sin(.012*p.x+.008*p.y)+.36*cos(.015*p.y));
float rake=dot(p,float2(1.27,.29))+.25*sin(.113*p.y);
float crop=dot(p,float2(-1.41,6.28))+.26*cos(.31*p.x);
float mow=sin(rake)*(1.-smoothstep(.72,2.9,fwidth(rake)));
float seed=sin(crop)*(1.-smoothstep(.72,2.9,fwidth(crop)));
float shade=.49*cluster-.31*wet+field*(.125*mow+.127*seed);
float straw=saturate(.35+.21*sin(.22*p.x+.089*p.y)+.44*cluster+.26*field-.72*wet);
return float3(pasture,shade,straw);
""",3,-630,P=s.pos,G=field,D=canopy,Layers=layers,Weights=mask,Root=roots)
    base=s.math("Glades, canopy shade and eroded banks","""
float3 c=pow(max(Tint.rgb,.0001),2.2);
float2 xy=P.xy*.01;
float patch=sin(.131*xy.x+.04*xy.y)+.76*cos(.15*xy.y+.019*xy.x)+.38*sin(dot(xy,float2(.514,.31)));
float meadow=smoothstep(-1.5,1.67,patch+1.1*(A.g-.2));
float3 pasture=lerp(float3(.57,.77,.71),float3(.94,1.06,.83),meadow);
float3 grass=c*clamp(.28+3.65*A.rgb,.3,1.65)*lerp(pasture,float3(.86,.95,.82),Weights.x);
float3 harvest=lerp(float3(.59,.91,.77),float3(1.32,1.02,.82),Hay.z);
float clay=smoothstep(.67,.93,Hay.z+1.15*(B.r-.17)-1.3*A.g);
float3 stubble=lerp(grass*harvest,B.rgb*float3(1.12,.74,.48),clay*.71);
grass=lerp(grass,stubble*(1.+Hay.y),Hay.x);
float3 duff=lerp(c*clamp(.36+B.g*5.,.28,1.56),B.rgb*float3(.46,.53,.48),.45);
float3 stone=lerp(c*.57,C.rgb*float3(.95,1.,1.1),.62);
float3 soil=lerp(lerp(grass,duff,Weights.x),stone,Weights.y);
float3 cleared=lerp(soil,soil*.36+B.rgb*float3(.16,.14,.095),Root.r);
float3 stand=lerp(float3(.027,.058,.023),float3(.058,.089,.031),saturate(.5+W.y*2.));
float3 canopy=stand*(1.+W.y*.81);
float3 understory=cleared*(1.-.31*Root.r);
return lerp(understory,canopy,W.x*(.59+.34*W.z));
""",Tint=s.tint,A=a,B=b,C=c,Weights=mask,P=s.pos,Root=roots,W=biome,Hay=hay)
    normal=s.math("Grass to distant crown relief","""
float2 close=lerp(lerp(A.xy,B.xy,Weights.x),C.xy,Weights.y)*.61;
close+=float2(.28*Tuft.x-.96*Tuft.y,.96*Tuft.x+.28*Tuft.y)*(.71*Hay.x);
float2 crowns=float2(.8*D.x+.6*D.y,-.6*D.x+.8*D.y)*.51;
return normalize(float3(lerp(close,crowns,W.x),1.));
""",A=n,B=k,C=l,D=relief,Weights=mask,W=biome,Tuft=tuft,Hay=hay)
    rough=s.math("Dry ground","return .53+.42*lerp(lerp(A.r,B.r,Weights.x),C.r,Weights.y);",1,A=r,B=t,C=u2,Weights=mask)
    if farm:
        farm(s,base,biome,mask,roots,normal,rough)
    else:
        s.output("BASE_COLOR",base)
        s.output("NORMAL",normal)
        s.output("ROUGHNESS",rough)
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
    # This scan decodes to a tilted tangent-space mean in BC5. Remove
    # its DC bias before applying relief so grazing light works both ways.
    xy = "(N.xy-float2(.400,-.396))" if scan == "gravel_ground_01" else "N.xy"
    s.output("NORMAL",s.math("Relief","return normalize(float3("+xy+"*"+str(normal)+",1.));",N=n))
    s.output("ROUGHNESS",s.math("Weathering","return saturate("+str(.32-.14*metallic)+"+.56*R.r);",1,R=r))
    if metallic:
        s.output("METALLIC",s.math("Oxidation","return saturate(.75-abs(D.r-D.b)*1.58);",1,D=a))
    s.save()


def verge():
    s = Surface("Verge")
    lane = s.coord(1)
    grit, n, rough = s.scan("gravel_ground_01",s.uv_math("return UV.xy/3.4;",UV=s.uv))
    grass, gn = s.scan("leafy_grass",s.uv_math("return P.xy*.0021;",P=s.pos),("diff","nor_dx"))
    road, rn = s.scan("asphalt_04",s.uv_math("return P.xy*.0035;",P=s.pos),("diff","nor_dx"))
    detritus, = s.scan("leaves_forest_ground",s.uv_math("return P.xy*.00431;",P=s.pos),("diff",))
    weights=s.math("Edge ravelling, broken gravel and volunteer grass","""
float edge=abs(Lane.x)-Lane.y-.115;
float2 p=P.xy*.01;
float shift=.16*sin(dot(p,float2(.57,.35)))+.13*sin(dot(p,float2(.21,-.43)))+.056*sin(p.x*2.49+p.y*1.48);
float fleck=clamp((G.g-.22)*1.33-(Grass.g-.16)*.87,-.48,.48);
float bitumen=1.-smoothstep(.036,.49,edge+fleck*.69+shift);
float turf=smoothstep(4.55,5.99,abs(Lane.x)+shift+fleck*2.15);
float dust=smoothstep(.14,.52,edge+shift)*(1.-turf)*saturate(.37+.23*sin(p.x*.96+p.y*.28)+.31*cos(p.y*.64));
return float3(bitumen,turf,dust)*step(.1,Lane.y);
""",3,-790,Lane=lane,G=grit,Grass=grass,P=s.pos)
    s.output("BASE_COLOR",s.math("Graded verge, earth and leaf litter","""
float3 gravel=Gravel.rgb*float3(.62,.64,.66);
float3 shoulder=lerp(lerp(gravel,Litter.rgb*.80,.64*M.z),Road.rgb*float3(.48,.51,.55),M.x);
float3 grass=clamp(.21+3.3*Grass.rgb,.31,1.51)*float3(.093,.134,.035);
return lerp(shoulder,grass,M.y);
""",Gravel=grit,Road=road,Litter=detritus,Grass=grass,M=weights))
    s.output("NORMAL",s.math("Aggregate relief","return normalize(float3(lerp(lerp(A.xy,B.xy,M.x),C.xy,M.y)*.91,1.));",A=n,B=rn,C=gn,M=weights))
    s.output("ROUGHNESS",s.math("Stone","return .49+.42*R.r;",1,R=rough))
    s.save()


def cloud_shade():
    s=Surface("CloudShade")
    s.mat.set_editor_property("material_domain",u.MaterialDomain.MD_LIGHT_FUNCTION)
    # Project broad, slowly drifting breaks across all sunlit surfaces, including
    # the road and the cockpit. Same patch in the rear camera at the same time.
    s.output("EMISSIVE_COLOR",s.math("Broken summer cloud shadow","""
float2 p=(P.xy*.01 + P.z*.01*float2(-.89,-1.19) + TimeS*float2(1.63,.89));
float a=sin(dot(p,float2(.028,.019)))+.78*cos(p.y*.048-p.x*.021)+.48*sin(p.x*.067+.61*sin(p.y*.09));
float b=.34*sin(p.x*.13+p.y*.072)+.19*cos(p.y*.24-.09*p.x);
float shadow=smoothstep(.19,1.88,a+b);
return float3(1.,1.,1.)-.44*shadow*ShadeWeight;
""",P=s.pos,TimeS=s.node(u.MaterialExpressionTime),ShadeWeight=s.amount("CloudStrength")))
    s.save()


def river(fine=False):
    s = Surface("RiverLight" if fine else "Water")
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
    if fine:
        # Slow competing ripples broken by advection. Avoid a line of identical
        # highlights on the distant water when the camera moves.
        waves=s.math("Wind shadow and cross current","""
float2 p=P.xy*.01;
float dist=length(float2(length(ddx(p)),length(ddy(p))));
float bend=sin(.68*p.y+.23*p.x+sin(.72*p.x-.33*T));
float r=.008*sin(21.*p.x+3.7*p.y+1.84*T+2.*bend);
float c=.013*cos(4.5*p.x-19.*p.y+1.79*T+sin(p.y*1.39));
float wind=.62+.26*cos(.23*p.x+.42*p.y+.17*T);
float2 slopes=wind*(Wave.xy+float2(r,c))*(1.-.86*smoothstep(.11,.68,dist));
return float3(slopes,Wave.z);
""",Wave=waves,P=s.pos,T=clock)
        s.output("SPECULAR",s.math("Water interface","return .28+.06*W.z;",1,W=waves))
        s.output("BASE_COLOR",s.math("Streambed, suspended silt, current and foam","""
float3 bottom=lerp(float3(.13,.084,.038),float3(.012,.048,.033),smoothstep(.12,1.94,Bed.x));
float3 pool=lerp(bottom,float3(.005,.026,.024),smoothstep(1.93,4.,Bed.x));
float ripple=.77+.19*sin(.017*P.y+.013*P.x+W.x*123.);
return lerp(pool*ripple,float3(.52,.53,.48),smoothstep(.38,.88,W.z));
""",Bed=layers,W=waves,P=s.pos))
        s.output("NORMAL",s.math("Ripples","return normalize(float3(W.xy,1.));",W=waves))
        s.output("ROUGHNESS",s.math("Wind gloss","return .102+.53*W.z+.26*saturate(1.-Bed.x);",1,W=waves,Bed=layers))
        s.save()
        return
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
    # Fade the trunk and leaves together within each instanced cull band.
    # A fixed screen-space threshold keeps the transition stable on a still camera.
    s.output("OPACITY_MASK",with_alpha("Bough silhouette and distance fade","""
float threshold=frac(52.982*frac(dot(floor(Parameters.SvPosition.xy),float2(.06711056,.00583715))));
return (Role.y<.49 ? 1. : Coverage.r)*step(threshold+.00001,Fade);
""",1,Role=role,Fade=s.node(u.MaterialExpressionPerInstanceFadeAmount)))
    s.output("BASE_COLOR",with_alpha("Wood, fronds and photographed leaves","""
float3 tint=pow(max(Tint.rgb,.001),2.2);
float3 bark=tint*clamp(Bark.rgb*6.5,.28,1.8);
float3 color=Leaf.rgb / max(.6,Coverage.r);
float3 blade=color*float3(1.17,.81,1.21)*tint;
float mottling=1.+smoothstep(2.,6.,Role.x)*clamp((Bark.g-.16)*1.6,-.21,.32);
return Role.y<.1 ? bark : (Role.y<.49 ? tint*mottling : blade);
""",3,Tint=s.tint,Bark=a,Leaf=sheet,Role=role))
    s.output("SUBSURFACE_COLOR",s.math("Green light transmission","""
float falloff=1.-.77*smoothstep(7500.,34500.,DepthCm);
return Role.y<.1 ? float3(0.,0.,0.) : falloff*(Role.y<.49 ? Tint.rgb*float3(.18,.24,.09) : Leaf.rgb*float3(.49,.37,.21)*Tint.rgb);
""",Leaf=sheet,Tint=s.tint,Role=role,DepthCm=s.node(u.MaterialExpressionPixelDepth)))
    # A leaf card represents a volume. Illuminate both sides using its crown normal.
    s.output("NORMAL",s.math("Crown and bark normals","return Role.y<.1 ? normalize(float3(N.xy*.69,1.)) : normalize(float3(N.xy*.038,1.))*Side;",N=n,Role=role,Side=s.node(u.MaterialExpressionTwoSidedSign)))
    s.output("ROUGHNESS",s.math("Leaf cuticle","return (Role.y<.1) ? .45+.45*R.r : .83;",1,R=r,Role=role))
    s.output("SPECULAR",s.math("Soft leaf highlights","return Role.y<.1 ? .27 : .055;",1,Role=role))
    s.output("WORLD_POSITION_OFFSET",s.math("Summer breeze", """
float2 p=P.xy*.01;
float amount=Role.y<.1 ? 0. : (Role.y<.48 || Role.y>.94 ? saturate(Role.x*2.4)*2.3 : smoothstep(.3,13.,Role.x)*8.);
float wave=.72*sin(dot(p,float2(.112,.157))+TimeS*1.38)+.28*cos(TimeS*2.24+p.x*.68+p.y*.4);
return float3(1.,.49,.09)*wave*amount*Gust;
""",P=s.pos,Role=role,TimeS=clock,Gust=s.amount("Breeze")))
    s.save()


def headlight():
    s = Surface("Headlight")
    s.mat.set_editor_property("material_domain", u.MaterialDomain.MD_LIGHT_FUNCTION)
    # Unreal spotlight UVs encode local (up, right) / forward. Stay in projector
    # space so an atlas tile works unchanged with steering, roll and pitch.
    s.output("EMISSIVE_COLOR", s.math("Reflector angular distribution", """
float2 slope = (UV - .5) * (2. * ConeTangent);
float down = -slope.x;
float across = abs(slope.y) / WidthTangent;
float cutoff = smoothstep(Cut - .007, Cut + .009, down);
// Flat fan with a central reach lobe. Reduce steep rays to compensate for
// increasing cosine of incidence close to the front tire.
float width = lerp(.69, 1., smoothstep(.035, .15, down));
float fan = exp2(-2.4 * pow(across / width, 2.));
float field = saturate(.049 / max(.025, down)) * (1. - smoothstep(.145, .31, down));
float dipped = cutoff * field * fan * (1. - smoothstep(.83, 1.1, across));
// The main optic adds reach without directing full output at the foreground.
float y = (down - Aim) / .039;
float mainLobe = exp2(-2.7 * across * across - y * y);
float mainBeam = mainLobe * (1. - smoothstep(.04, .105, down));
float result = lerp(dipped, mainBeam, MainWeight);
return float3(result,result,result);
""", UV=s.uv, ConeTangent=s.amount("ConeTangent"), WidthTangent=s.amount("WidthTangent"),
        Cut=s.amount("Cut"), Aim=s.amount("Aim"), MainWeight=s.amount("MainWeight")))
    s.save()


def waterfront():
    """Opaque depth reconstruction for the streamed Map C landscape.
    UV0 = cross-current and downstream metres. UV1 = bed depth and creek weight.
    Keep the gravel fixed to the world. Only wave slopes and refraction move.
    """
    s = Surface("Waterfront")
    bed = s.coord(1)
    clock = s.node(u.MaterialExpressionTime)
    eye = s.node(u.MaterialExpressionCameraVectorWS)
    wake = s.node(u.MaterialExpressionVectorParameter)
    wake.set_editor_property("parameter_name", "Disturbance")
    waves = s.math("Flow along reach, cross wind and local wake", """
float2 q=UV;
float2 xy=P.xy*.01;
float small=Bed.y;
float d=max(Bed.x,0.);
float2 r=xy-Center.xy;
float radius=length(r);
float wake=Center.z*exp(-radius*1.36)*sin(radius*23.-T*13.);
float f=sin(xy.x*.63+cos(xy.y*.84)+xy.y*.33);
float speed=lerp(.24,.47,small);
float2 p=q-float2(.012,speed)*T;
float a=sin(4.7*p.x+8.2*p.y+1.7*f+sin(q.y*2.1+.4*T));
float b=cos(9.8*p.x-14.2*p.y+cos(p.x*2.8+p.y*3.1));
float c=sin(q.x*3.3+q.y*5.8+T*1.6+sin(q.x*2.5+q.y*.5));
float v=cos(p.y*31.+p.x*6.2+b*1.8+sin(p.x*2.9));
float nearFactor=1.-smoothstep(.035,.29,length(ddx(xy))+length(ddy(xy)));
float ripple=.6+.34*f+.15*c;
float riffle=small*smoothstep(.12,.91,f)*(1.-smoothstep(.14,.35,d));
float2 slopes=(.013+.009*small+.025*riffle)*ripple*float2(b+c,a-b*.5+v*.43);
slopes+=wake*.14*r/max(.08,radius);
return float3(slopes*(.16+.84*nearFactor),nearFactor*(.06*riffle*saturate(a+v-.45)+.14*abs(wake)));
""", 3, -1100, UV=s.uv, Bed=bed, T=clock, P=s.pos, Center=wake)
    uv = s.math("Wet gravel refraction", """
float2 x=P.xy*.01+W.xy*min(.55,2.*max(0.,Bed.x));
return float2(.85*x.x+.53*x.y,.85*x.y-.53*x.x)*.66;
""", 2, -850, P=s.pos, W=waves, Bed=bed)
    gravel, = s.scan("gravel_ground_01", uv, ("diff",))
    s.output("BASE_COLOR", s.math("Alluvium, bank shadows and suspended silt", """
float2 x=P.xy*.01;
float d=max(Bed.x,0.);
float g=saturate(dot(Grain.rgb,float3(.82,1.2,.65)));
float soft=.5+.25*sin(.51*x.x+.28*x.y)+.25*sin(.73*x.y-.41*x.x);
float3 stones=lerp(float3(.043,.029,.016),float3(.21,.164,.094),g);
float3 pool=lerp(float3(.016,.047,.033),float3(.039,.061,.034),soft);
float view=saturate(dot(Eye.xyz,normalize(float3(W.xy,1.))));
float3 body=lerp(pool,stones,exp(-d*1.68/max(.32,view)));
return body+W.z*float3(.43,.43,.39);
""", P=s.pos, Bed=bed, Eye=eye, W=waves, Grain=gravel))
    s.output("NORMAL", s.math("Ripple slopes", "return normalize(float3(W.xy,1.));", W=waves))
    s.output("SPECULAR", s.math("Water and wet mud", "return .14+.13*smoothstep(0.,.15,Bed.x);", 1, Bed=bed))
    s.output("ROUGHNESS", s.math("Sheen", """
return .12+.044*Bed.y+.28*(1.-smoothstep(0.,.22,Bed.x))+.4*W.z;
""", 1, Bed=bed, W=waves))
    s.save()


def kickstand(target=None, finish=None):
    """Finish the surveyed concrete only. No extra face or height offset."""
    s = target or Surface("Kickstand")
    # UV0 follows the adjoining gravel. UV1 is signed distance in the
    # authored strip frame, UV2 its half extent, both in metres.
    p, half = s.coord(1), s.coord(2)
    coords = s.uv_math("return P.xy*.008;", P=s.pos) if finish else s.uv_math("return P.xy/2.7;", P=p)
    c, n, r = s.scan("rough_concrete", coords)
    g, gn, gr = s.scan("gravel_ground_01", s.uv_math("return UV.xy/3.4;", UV=s.uv))
    wear = s.math("Loose aggregate, contraction cuts and turning scuffs", """
float2 p=LocalM.xy;
float2 rim=Extent.xy-abs(p);
float grit=saturate(.5+3.2*(G.g-.19));
float dust=.5+.27*sin(p.x*2.3+p.y*1.8)+.23*cos(p.y*6.7-p.x*3.4);
float edge=min(rim.x,rim.y);
float scatter=1.-smoothstep(.015,.19+.21*dust,edge+.12*(grit-.5));
// Cross cuts every ~3 m. Filter the narrow groove at grazing angles.
float width=2.*Extent.x;
float panel=width/max(1.,round(width/3.));
float x=p.x+Extent.x;
float joint=abs(x-round(x/panel)*panel);
float aa=clamp(fwidth(x),.002,.2);
float cut=(1.-smoothstep(.003,.007+aa,joint))*min(1.,.012/aa);
cut=(.49*cut+.12*(1.-smoothstep(.003,.033,joint)))*step(.2*panel,rim.x);
// Intermittent rubber arcs where riders pull in and turn out into the aisle.
float2 q=p/Extent.xy;
float a=abs(length(p-Extent.xy*float2(.43,-1.24))-3.25);
float b=abs(length(p-Extent.xy*float2(-.69,-1.10))-2.62);
float rubber=(1.-smoothstep(.025,.21,a))*smoothstep(-.49,.33,q.x)
            +(1.-smoothstep(.02,.14,b))*(1.-smoothstep(-.50,.12,q.x));
return float3(scatter*(.43+.50*grit),cut,saturate(rubber)*(.35+.65*dust));
""", 3, -805, LocalM=p, Extent=half, G=g)
    if finish:
        finish(s, wear, c, n, r, g, gn, gr)
        s.save()
        return
    s.output("BASE_COLOR", s.math("Warm cement and tracked river dust", """
float3 slab=float3(.308,.275,.229)*(.21+.79*clamp(C.rgb*1.66,.22,2.2));
float3 shale=float3(.226,.158,.098)*(.21+.79*clamp(G.rgb*3.1,.22,2.2));
return lerp(slab*(1.-Wear.y-.17*Wear.z),shale,Wear.x);
""", C=c, G=g, Wear=wear))
    s.output("NORMAL", s.math("Cement grain and loose pebbles", """
float2 relief=lerp(N.xy*.52,(GN.xy-float2(.400,-.396))*.63,Wear.x);
return normalize(float3(relief,1.));
""", N=n, GN=gn, Wear=wear))
    s.output("ROUGHNESS", s.math("Dust and polished arcs", """
return saturate(.36+.53*lerp(R.r,GR.r,Wear.x)-.065*Wear.z);
""", 1, R=r, GR=gr, Wear=wear))
    s.save()


def painted_board():
    """Neutral lit master. The review site's own graphics stay outside Content."""
    s = Surface("PaintedBoard")
    art = s.node(u.MaterialExpressionTextureSampleParameter2D, -1270)
    art.set_editor_property("parameter_name", "Lettering")
    art.set_editor_property("texture", assets.load_asset(root+"/Scans/wood_planks_grey_diff_1k"))
    grain, normal, rough = s.scan("wood_planks_grey", s.uv_math("return UV.xy*float2(.61,.76);", UV=s.uv))
    s.output("BASE_COLOR", s.math("Paint over sawn wood", """
float l=dot(Grain.rgb,float3(.299,.587,.114));
float seam=smoothstep(.025,.19,l);
return saturate(Art.rgb*(.76+.18*seam+.36*l)+.004);
""", Art=art, Grain=grain))
    s.output("NORMAL", s.math("Shallow grain", "return normalize(float3(N.xy*.18,1.));", N=normal))
    s.output("ROUGHNESS", s.math("Dry paint", "return .68+.23*R.r;", 1, R=rough))
    bounce = s.node(u.MaterialExpressionVectorParameter)
    bounce.set_editor_property("parameter_name", "SkyBounce")
    bounce.set_editor_property("default_value", u.LinearColor(0, 0, 0, 1))
    s.output("EMISSIVE_COLOR", s.math("Diffuse sky return on shaded paint",
             "return Art.rgb*Bounce.rgb*(.8+.4*Grain.r);", Art=art, Bounce=bounce, Grain=grain))
    s.save()


args = u.SystemLibrary.get_command_line()
if "-Materials01Only" in args:
    from pathlib import Path
    import runpy
    recipe = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Tools/MapC/materials01_art.py"
    runpy.run_path(str(recipe))["build"](Surface,ground,kickstand)
elif "-Farm3EOnly" in args:
    from pathlib import Path
    import runpy
    recipe = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Tools/MapC/farm3e_art.py"
    runpy.run_path(str(recipe))["build"](Surface,ground)
elif "-CountyLandingOnly" in args:
    asphalt(True, True)
elif "-CountyParkingOnly" in args:
    kickstand()
elif "-CountyBoardOnly" in args:
    painted_board()
elif "-CountyWaterfrontOnly" in args:
    waterfront()
elif "-CountyGravelOnly" in args:
    solid("Gravel","gravel_ground_01",3.4,3.1)
elif "-CountyLampOnly" in args:
    headlight()
elif "-CountyDistanceOnly" in args:
    cloud_shade()
    ground()
    foliage(True)
    foliage()
elif "-CountyFilmOnly" in args:
    verge()
    cloud_shade()
    river(True)
    foliage(True)
    foliage()
elif "-CountyFineOnly" in args:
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
        river(True)
        verge()
        cloud_shade()
if not any(flag in args for flag in ("-Materials01Only","-Farm3EOnly","-CountyRoadOnly","-CountyGroundOnly","-CountyFineOnly","-CountyFilmOnly","-CountyDistanceOnly","-CountyLampOnly","-CountyGravelOnly","-CountyWaterfrontOnly","-CountyBoardOnly","-CountyParkingOnly","-CountyLandingOnly")):
    foliage()
    if "-CountyVegetationOnly" not in args and "-CountyLeavesOnly" not in args:
        asphalt(True)
        foliage(True)
