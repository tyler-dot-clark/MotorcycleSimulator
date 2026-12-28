"""Build local county variants of the ArtLab zinc-gate Farm3E surface graphs.
Positions in cm enter the shader once. The yx projection and yxz normal swizzle
are paired. All material weights come from the actual county mesh.
"""
import unreal as u

ROADSIDE = "-Roadside01" in u.SystemLibrary.get_command_line()


def build(surface, ground):
    lane(surface)
    ground(field)
    if ROADSIDE:
        roadside_leaves()
        bough_mass(surface)
        clipped_grass(surface)


def clipped_grass(surface):
    # No bark, card opacity or branch samplers on the tapered triangles.
    s=surface("RoadsideBlade",plants=True,instances=True)
    s.mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    s.output("OPACITY_MASK",s.math("Page fade","""
return step(InterleavedGradientNoise(Parameters.SvPosition.xy,0)+.00001,Fade);
""",1,Fade=s.node(u.MaterialExpressionPerInstanceFadeAmount)))
    s.output("BASE_COLOR",s.math("Clipped blades","return pow(max(.001,T.rgb),2.2);",T=s.tint))
    s.output("SUBSURFACE_COLOR",s.math("Transmission","return T.rgb*float3(.15,.20,.065);",T=s.tint))
    s.output("NORMAL",s.math("Blade","return float3(0.,0.,Side);",Side=s.node(u.MaterialExpressionTwoSidedSign)))
    s.output("ROUGHNESS",s.math("Matte","return .84+.035*T.g;",1,T=s.tint))
    s.output("SPECULAR",s.math("Soft","return .035+.012*T.g;",1,T=s.tint))
    s.output("WORLD_POSITION_OFFSET",s.math("Short grass breeze","""
float2 p=P.xy*.01;
float gust=sin(dot(p,float2(.112,.157))+ClockS*1.38);
return float3(1.,.49,.09)*gust*max(0.,Role.x)*4.2*Breeze;
""",P=s.pos,Role=s.coord(2),ClockS=s.node(u.MaterialExpressionTime),Breeze=s.amount("Breeze")))
    s.save()


def bough_mass(surface):
    # An inner mass for the reduced sprays. Break the silhouette in metres,
    # relaxing the finest detail before it becomes sub-pixel.
    s=surface("RoadsideBough",plants=True,instances=True)
    depth=s.node(u.MaterialExpressionPixelDepth)
    role=s.coord(2)
    s.mat.set_editor_property("tangent_space_normal",False)
    s.mat.set_editor_property("two_sided",False)
    s.mat.set_editor_property("opacity_mask_clip_value",.33)
    low=s.math("Branch gaps",NOISE+"""
float2 q=(P.xy+P.z*float2(.49,-.77))*.01;
return float3(f.N(q*2.8),f.N(q*8.5),f.N(q*.82));
""",3,-740,P=s.pos)
    s.output("OPACITY_MASK",s.math("Outer leaf gaps","""
float fill=smoothstep(1000.,6800.,D);
float coarse=smoothstep(6200.,17900.,D);
float cover=.38*N.r+.44*lerp(N.g,.5,coarse)+.18*N.b;
float mask=Kind.y<.1 ? smoothstep(4100.,7700.,D) : (cover+.215*fill-.337);
return mask*step(InterleavedGradientNoise(Parameters.SvPosition.xy,0),Fade);
""",1,N=low,Kind=role,D=depth,Fade=s.node(u.MaterialExpressionPerInstanceFadeAmount)))
    s.output("BASE_COLOR",s.math("Shade within a bough","""
return pow(max(.001,T.rgb),2.2)*float3(.34,.43,.29)*(.09+.65*N.x+.81*N.y+.41*N.z);
""",T=s.tint,N=low))
    vertex=s.node(u.MaterialExpressionVertexNormalWS)
    normal=s.node(u.MaterialExpressionVertexInterpolator)
    if not u.MaterialEditingLibrary.connect_material_expressions(vertex,"",normal,""):
        raise RuntimeError("Missing canopy normals")
    s.output("NORMAL",s.math("Rounded sprays","""
return normalize(float3(V.xy*.50+(N.xy-.5)*.86,.56+.31*V.z));
""",V=normal,N=low))
    s.output("ROUGHNESS",s.math("Dry leaf","return .88+.1*N.x;",1,N=low))
    s.output("SPECULAR",s.math("Low shine","return .07+.04*N.y;",1,N=low))
    s.save()


def roadside_leaves():
    # Isolate the study from the staged oak. At grazing angles and in small
    # mips the averaged leaf alpha was almost entirely below the fixed clip.
    lib, edit = u.EditorAssetLibrary, u.MaterialEditingLibrary
    path = "/Game/County/M_RoadsideLeaves"
    leaf = (lib.load_asset(path) if lib.does_asset_exist(path) else
            lib.duplicate_asset("/Game/ArtLab/Batch01/Materials/M_OakLeaf",path))
    alpha = edit.get_material_property_input_node(leaf,u.MaterialProperty.MP_OPACITY_MASK)
    if not isinstance(alpha,u.MaterialExpressionCustom) or "Cut.r" not in alpha.get_editor_property("code"):
        raise RuntimeError("Expected the prepared Farm 3E oak mask")
    leaf.set_editor_property("opacity_mask_clip_value",.32)
    alpha.set_editor_property("code","""
float distant=smoothstep(1800.,10500.,Parameters.ScreenPosition.w);
float cover=Cut.r*(1.08+5.3*distant);
return cover*step(InterleavedGradientNoise(Parameters.SvPosition.xy,0),Visibility.r);
""")
    edit.recompile_material(leaf)
    if not lib.save_loaded_asset(leaf,False):
        raise RuntimeError("Could not save the isolated canopy study")


NOISE="""
struct FieldNoise {
 float H(float2 p) {
    uint2 q=asuint(int2(p));
    uint n=q.x*1597334677u+q.y*3812015801u;
    n=(n^(n>>16))*2246822519u;
    n=(n^(n>>13))*3266489917u;
    return float(n^(n>>16))*(1.0/4294967296.0);
 }
 float N(float2 p){
    float2 q=floor(p),a=frac(p); a=a*a*(3.-2.*a);
    return lerp(lerp(H(q),H(q+float2(1,0)),a.x),lerp(H(q+float2(0,1)),H(q+1.),a.x),a.y);}
 float F(float2 p){return .52*N(p)+.265*N(p*2.13+30.)+.145*N(p*4.34)+.07*N(p*9.4);}
};
FieldNoise f;
"""


def scan(s,index,uv,count=3):
    results=[]
    for suffix,sampler in list(zip(("BaseColor","Normal","Roughness"),("COLOR","NORMAL","MASKS")))[:count]:
        key=f"/Game/ArtLab/Batch01/Textures/T_{index}_{suffix}"
        tex=u.load_asset(key)
        if not tex:
            raise RuntimeError(key)
        node=s.node(u.MaterialExpressionTextureSample,-1100)
        node.set_editor_property("texture",tex)
        node.set_editor_property("sampler_type",getattr(u.MaterialSamplerType,"SAMPLERTYPE_"+sampler))
        node.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if not u.MaterialEditingLibrary.connect_material_expressions(uv,"",node,"UVs"):
            raise RuntimeError(key)
        results.append(node)
    return results


def samples(s, surveyed=False):
    primary=s.uv_math(NOISE+"""
float2 q=Loc.yx*.01;
float2 w=float2(f.N(q*.65),f.N(q*.51+71.));
return (q+.65*w+float2(.22*sin(q.y*1.4),.31*cos(q.x*1.2)))/2.;
""",Loc=s.pos)
    grass=scan(s,"02",primary)
    scale="return P.yx/float2(200.,400.);" if surveyed else "return P.yx/float2(156.,312.);"
    gravel=scan(s,"01",s.uv_math(scale,P=s.pos))
    soil=scan(s,"03",s.uv_math("return P.yx/200.;",P=s.pos))
    return grass,gravel,soil


def margin(s,grass,gravel,soil,base,normal,rough):
    # The last metre around each unsealed union is common to both graphs.
    # Its shape comes from relaxed surface distances, never a painted decal.
    m=s.coord(3)
    shoulder = """
// Negative mask on both sides of a surveyed public verge. Keep the
// lip weights identical even when the adjacent base materials differ.
if (M.y<0.) {
    float run=f.N(p*.61);
    float torn=(run-.55)*.25+.14*(f.N(p*4.7)-.5)+.12*(f.N(p*18.)-.5);
    float depth=M.x+torn+.25*fleck;
    float turf=1.-smoothstep(-.065,.124,depth);
    float fines=smoothstep(.012,.216,depth)*(1.-turf);
    return float3(fines,turf,smoothstep(.02,.83,-M.y));
}
""" if ROADSIDE else ""
    w=s.math("Verge continuity",NOISE+"""
float2 p=P.xy*.01;
float scatter=.35*(f.N(p*2.17)-.5)+.16*(f.N(p*11.)-.5);
float fleck=clamp((G.r-.22)*1.06-(A.g-.19)*1.55,-.23,.23);
"""+shoulder+"""
float d=M.x+scatter+fleck;
float gravel=smoothstep(.03,.54,d);
float live=1.-smoothstep(-.54,.10,d);
return float3(gravel,live,smoothstep(.01,.89,M.y));
""",3,-670,P=s.pos,M=m,A=grass[0],G=gravel[0])
    for i,(slot,body,other) in enumerate([
        ("BASE_COLOR","return lerp(Base.rgb,gravel*G.rgb*float3(.51,.45,.37)+live*A.rgb*float3(.92,1.26,.83)+dust*S.rgb*float3(.41,.335,.249),W.z);",base),
        ("NORMAL","return normalize(lerp(Base.xyz,(G.yxz*gravel+A.yxz*live+S.yxz*dust)*float3(.78,.78,1.),W.z));",normal),
        ("ROUGHNESS","return lerp(Base.r,clamp(.05+G.r*gravel+A.r*live+S.r*dust,.74,.978),W.z);",rough)
    ]):
        s.output(slot,s.math("Worn pasture lip", """
float gravel=W.x, live=W.y, dust=saturate(1.-gravel-live);
"""+body,1 if i==2 else 3,Base=other,A=grass[i],G=gravel[i],S=soil[i],W=w))
    s.output("SPECULAR",s.math("Dry finish","return .13+0.*M.x;",1,M=m))


def worn_seal(s):
    # Two uninterrupted projections of the same aggregate. Derivatives stay
    # valid at patch boundaries because weights mix samples, never UVs.
    q=s.uv_math(NOISE+"""
float2 p=P.yx*.01;
return (p+.39*float2(f.N(p*.59),f.N(p*.54+13.)))*.5;
""",P=s.pos)
    alt=s.uv_math("""
return float2(.8*Q.x+.6*Q.y,-.6*Q.x+.8*Q.y)*1.071+float2(.23,.61);
""",Q=q)
    weight=s.math("Resurfacing patches",NOISE+"""
float2 p=P.xy*.01;
return .13+.74*smoothstep(.26,.74,.62*f.N(p*.69)+.38*f.N(p*2.17+37.));
""",1,-820,P=s.pos)
    a,n,r=scan(s,"08",q)
    b,k,t=scan(s,"08",alt)
    # Rotate the second tangent normal back into the first yx frame.
    color=s.math("Broken fracture network","return lerp(A.rgb,B.rgb,W);",A=a,B=b,W=weight)
    normal=s.math("Coherent grain","""
float3 v=float3(.8*B.x-.6*B.y,.6*B.x+.8*B.y,B.z);
return normalize(lerp(A.xyz,v,W));
""",A=n,B=k,W=weight)
    rough=s.math("Patch finish","return lerp(A.r,B.r,W);",1,A=r,B=t,W=weight)
    return color,normal,rough


def lane(surface):
    s=surface("RoadsideLane" if ROADSIDE else "Farm3ELane")
    lane,boundary=s.coord(1),s.coord(2)
    grass,(stone,relief,dry),soil=samples(s)
    a,n,r=worn_seal(s) if ROADSIDE else scan(s,"08",s.uv_math("return P.yx*.005;",P=s.pos))
    wave = ("float wave=1.6*(f.N(p*.29)-.5)+.6*(f.N(p*1.42)-.5);" if ROADSIDE else
            "float wave=.55*sin(dot(p,float2(.62,.19)))+.45*cos(dot(p,float2(.17,-.78)));")
    width = "1.97,2." if ROADSIDE else "2.46,2.50"
    terminal = """
// Only loose terminal pieces carry the sweep's signed wear encoding.
if (Edge.y<-.5) worn=saturate(-1.-Edge.y);
// The terminal asphalt carries surveyed retreat distance. Loose fines
// scatter back over the last few decimetres without extending the seal.
if (Edge.y<-.1 && Edge.y>-.5) {
    float gritEnd=Edge.x+.095*jitter+.085*grit;
    seal*=smoothstep(.015,.36+.12*wave,gritEnd);
}
""" if ROADSIDE else ""
    wear = s.math("Tracked grit and shared contact edge", NOISE+"""
float2 p=World.xy*.01;
"""+wave+"""
float grit=clamp((G.r-.20)*2.9+(F.r-.21)*1.4,-.65,.65);
float loose=saturate(.51+grit+.19*wave);
float jitter=.036*sin(4.7*p.x+2.9*p.y)+.021*cos(9.6*p.y-5.2*p.x)+.064*grit+.073*(f.N(p*6.7)-.5);
float foot=min(.105,.012+.42*fwidth(Edge.x));
float seal=smoothstep(-foot,foot,Edge.x+jitter);
float x=abs(Lane.x+.048*wave);
float tyre=abs(x-(Lane.y>2.7 ? .53*Lane.y : 0.));
// Width goes to zero across unstationed junction triangles. Never turn
// an interpolated partial width into a wedge of dirt across the seal.
float regular=smoothstep("""+width+""",Lane.y);
float worn=(1.-smoothstep(.06,.43,abs(tyre-.81)+.08*grit))*regular;
float drive=1.-smoothstep(-.85,-.05,Lane.y);
float tread=1.-smoothstep(.07,.53,abs(Lane.x-.81+.13*wave)+.08*grit);
worn=lerp(worn,.84*tread,drive);
"""+terminal+"""
float rim=regular*smoothstep(3.65,3.99,Edge.x)*smoothstep(-.27,.035,x-Lane.y+.09*wave+jitter);
float spill=1.-smoothstep(.02,.27+.15*loose+.12*worn,abs(Edge.x));
seal*=1.-saturate((.13+.39*loose)*rim+.46*spill*smoothstep(.45,.9,loose));
return float3(seal,worn,loose);
""",3,-730,World=s.pos,G=stone,F=soil[0],Edge=boundary,Lane=lane)
    # Suppress the high-contrast pale shoulder stripe. Compacted aggregate
    # inherits some asphalt fines on the inside, soil and grass on the outside.
    finish = """
float shoulder=saturate(max(0.,E.y));
float soil=saturate(.14+.33*damp+.17*(1.-W.y)+.35*shoulder+.20*(f.N(p*.51)-.5));
float3 seal=Pav.rgb*(1.02+.21*dust-.095*W.y);
float3 looseGround=lerp(stone,substrate,soil);
if (E.y<-.5) looseGround*=1.-.34*smoothstep(.27,.84,W.y);
looseGround=lerp(looseGround,looseGround*float3(.50,.56,.61)+.32*seal,shoulder);
return lerp(looseGround,seal,W.x);
""" if ROADSIDE else """
float soil=saturate(.14+.33*damp+.17*(1.-W.y)+.35*E.y+.20*(f.N(p*.51)-.5));
float3 seal=Pav.rgb*(1.06+.18*dust-.11*W.y);
return lerp(lerp(stone,substrate,soil),seal,W.x);
"""
    base=s.math("Compacted limestone and bitumen",NOISE+"""
float2 p=P.xy*.01;
float dust=f.N(p*float2(.40,2.2));
float fleck=saturate((Grv.g-.185)*5.6);
float3 mixstone=lerp(float3(.64,.526,.418),float3(.43,.378,.314),saturate(dust*.64+W.y*.68));
float3 stone=Grv.rgb*mixstone*(.78+.38*fleck);
float3 substrate=Soil.rgb*float3(.46,.365,.274)*(.76+.43*dust);
float use=saturate(-Lane.y);
float damp=use*(.55+.45*f.N(p*.34));
stone*=1.-damp*(.21+.19*W.y);
"""+finish,P=s.pos,Grv=stone,Soil=soil[0],Pav=a,W=wear,E=boundary,Lane=lane)
    normal=s.math("Aggregate normal","""
float3 n=lerp(lerp(G.yxz,S.yxz,.24),A.yxz,W.x);
n.xy*=1.+(1.-W.x)*(.47-.69*W.y);
return normalize(n);
""",A=n,G=relief,S=soil[1],W=wear)
    rough=s.math("Dry tyre response","return clamp(lerp(lerp(G.r,S.r,.24)+.07-.11*W.y,A.r+.075,W.x),.74,.978);",
                 1,G=dry,A=r,W=wear,S=soil[2])
    margin(s,grass,(stone,relief,dry),soil,base,normal,rough)
    s.save()


def field(s,native,crowns,weights,roots,normal,rough,finish=None):
    grass,gravel,soil=samples(s, surveyed=bool(finish))
    leaves=scan(s,"07",s.uv_math("return P.yx/400.;",P=s.pos))
    rotated,=scan(s,"02",s.uv_math("float2 p=P.xy*.01;return float2(dot(p,float2(.794,.608)),dot(p,float2(-.608,.794)))*.628+.31;",P=s.pos),1)
    blend=s.math("Land use and litter","""
float farmyard=1.-smoothstep(.05,.85,abs(Owner.y-6.));
float protection=saturate(Trees.x+Shade.y+smoothstep(.50,.91,Use.x)*(1.-farmyard));
return float3(saturate(Owner.x),saturate(.86*Shade.x*(1.-farmyard)+.77*Root.r),1.-protection);
""",3,-670,Trees=crowns,Shade=weights,Root=roots,Use=s.coord(1),Owner=s.coord(2))
    base=s.math("Harvest and grazing",NOISE+"""
float2 p=P.xy*.01;
float2 q=p+float2(43.,11.);
float slow=f.F(q*.062);
float tufts=f.N(p*.84+2.);
float field=B.x;
float drift=f.N(float2(p.x*.068,p.y*.19));
float bend=p.y+.16*p.x+1.57*sin(p.x*.095+1.6)+.56*drift;
float pass=f.N(float2(p.x*.043,bend*.52));
float strip=f.N(float2(p.x*.28,bend*4.05));
float forage=saturate(.48+(slow-.5)*1.5+.21*(pass-.5)+.34*(tufts-.5));
float3 tint=lerp(float3(.81,1.44,.82),float3(1.71,1.62,1.02),field*(.19+forage*.72));
float3 scanned=lerp(Veg.rgb,Rotated.rgb,.25+.5*tufts);
scanned=lerp(scanned,max(scanned,float3(.10,.084,.036)),.69*field);
float3 hay=scanned*tint*(.85+.30*f.N(p*2.7)+.12*(f.N(p*6.7)-.5))*(.88+.23*tufts+field*(.135*(pass-.5)+.115*(strip-.5)+.19*(drift-.5)));
return lerp(Native.rgb,lerp(hay,Litter.rgb*.53,B.y)*(1.-.46*Root.r),B.z);
""",Veg=grass[0],Rotated=rotated,Litter=leaves[0],B=blend,Native=native,P=s.pos,Root=roots)
    n=s.math("Mown normals","return normalize(lerp(N.xyz,lerp(G.yxz*float3(.45,.45,1.),L.yxz,B.y),B.z));",
             G=grass[1],L=leaves[1],B=blend,N=normal)
    r=s.math("Field matte","return lerp(R.r,clamp(lerp(G.r+.035,L.r,B.y),.74,.978),B.z);",1,
             G=grass[2],L=leaves[2],B=blend,R=rough)
    if ROADSIDE:
        # Unassigned flats (0) dominate the view home. Follow a broad
        # curved cut there without assigning them the hay parcel's stubble.
        runs=s.math("Mowing turns and green pockets",NOISE+"""
float2 p=P.xy*.01;
float openLand=max(1.-smoothstep(.02,.72,abs(Owner.y)),saturate(Owner.x));
float flatWeight=1.-smoothstep(.03,.29,Use.y);
float strength=openLand*flatWeight*B.z*(1.-B.y);
float bend=p.y+.17*p.x+5.6*sin(.038*p.x+.9)+1.3*sin(.068*p.y)+1.7*f.N(p*.034);
float angle=1.15*bend+.58*f.N(p*.09);
float rows=sin(angle)*(1.-smoothstep(.61,2.9,fwidth(angle)));
float cut=sin(11.3*bend+.42*sin(p.x*.91))*(1.-smoothstep(.43,2.6,fwidth(11.3*bend)));
float dry=saturate(.48+1.12*(f.N(p*.051)-.5)+.76*(f.N(p*.24+43.)-.5)+.07*rows);
return float3(strength,dry,rows*(.13+.48*f.N(p*.064))+cut*.33);
""",3,-610,P=s.pos,Owner=s.coord(2),Use=s.coord(1),B=blend)
        base=s.math("Clipped green into tawny pasture","""
float3 tint=lerp(float3(.68,1.07,.69),float3(1.42,1.21,.91),M.y);
return Base.rgb*lerp(float3(1.,1.,1.),tint*(1.+.17*M.z),M.x);
""",Base=base,M=runs)
        n=s.math("Bent grass nap","""
float2 nap=float2(.012,.037)*(M.z*M.x);
return normalize(float3(N.xy*(1.+.52*M.x)+nap,N.z));
""",N=n,M=runs)
        r=s.math("Cut finish","return lerp(R.r,clamp(R.r+.052*M.z+.04*(M.y-.5),.68,.99),M.x);",1,R=r,M=runs)
    if finish:
        base,n,r=finish(s,blend,grass,soil,leaves,base,n,r)
    margin(s,grass,gravel,soil,base,n,r)
