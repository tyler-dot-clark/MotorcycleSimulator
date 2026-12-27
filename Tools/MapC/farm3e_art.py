"""Build local county variants of the ArtLab zinc-gate Farm3E surface graphs.
Positions in cm enter the shader once. The yx projection and yxz normal swizzle
are paired. All material weights come from the actual county mesh.
"""
import unreal as u


def build(surface, ground):
    lane(surface)
    ground(field)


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


def samples(s):
    primary=s.uv_math(NOISE+"""
float2 q=Loc.yx*.01;
float2 w=float2(f.N(q*.65),f.N(q*.51+71.));
return (q+.65*w+float2(.22*sin(q.y*1.4),.31*cos(q.x*1.2)))/2.;
""",Loc=s.pos)
    grass=scan(s,"02",primary)
    gravel=scan(s,"01",s.uv_math("return P.yx/float2(156.,312.);",P=s.pos))
    soil=scan(s,"03",s.uv_math("return P.yx/200.;",P=s.pos))
    return grass,gravel,soil


def margin(s,grass,gravel,soil,base,normal,rough):
    # The last metre around each unsealed union is common to both graphs.
    # Its shape comes from relaxed surface distances, never a painted decal.
    m=s.coord(3)
    w=s.math("Verge continuity",NOISE+"""
float2 p=P.xy*.01;
float scatter=.35*(f.N(p*2.17)-.5)+.16*(f.N(p*11.)-.5);
float fleck=clamp((G.r-.22)*1.06-(A.g-.19)*1.55,-.23,.23);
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


def lane(surface):
    s=surface("Farm3ELane")
    lane,boundary=s.coord(1),s.coord(2)
    grass,(stone,relief,dry),soil=samples(s)
    a,n,r=scan(s,"08",s.uv_math("return P.yx*.005;",P=s.pos))
    wear = s.math("Tracked grit and shared contact edge", NOISE+"""
float2 p=World.xy*.01;
float wave=.55*sin(dot(p,float2(.62,.19)))+.45*cos(dot(p,float2(.17,-.78)));
float grit=clamp((G.r-.20)*2.9+(F.r-.21)*1.4,-.65,.65);
float loose=saturate(.51+grit+.19*wave);
float jitter=.036*sin(4.7*p.x+2.9*p.y)+.021*cos(9.6*p.y-5.2*p.x)+.064*grit+.073*(f.N(p*6.7)-.5);
float foot=min(.105,.012+.42*fwidth(Edge.x));
float seal=smoothstep(-foot,foot,Edge.x+jitter);
float x=abs(Lane.x+.048*wave);
float tyre=abs(x-(Lane.y>2.7 ? .53*Lane.y : 0.));
// Width goes to zero across unstationed junction triangles. Never turn
// an interpolated partial width into a wedge of dirt across the seal.
float regular=smoothstep(2.46,2.50,Lane.y);
float worn=(1.-smoothstep(.06,.43,abs(tyre-.81)+.08*grit))*regular;
float drive=1.-smoothstep(-.85,-.05,Lane.y);
float tread=1.-smoothstep(.07,.53,abs(Lane.x-.81+.13*wave)+.08*grit);
worn=lerp(worn,.84*tread,drive);
float rim=regular*smoothstep(3.65,3.99,Edge.x)*smoothstep(-.27,.035,x-Lane.y+.09*wave+jitter);
float spill=1.-smoothstep(.02,.27+.15*loose+.12*worn,abs(Edge.x));
seal*=1.-saturate((.13+.39*loose)*rim+.46*spill*smoothstep(.45,.9,loose));
return float3(seal,worn,loose);
""",3,-730,World=s.pos,G=stone,F=soil[0],Edge=boundary,Lane=lane)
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
float soil=saturate(.14+.33*damp+.17*(1.-W.y)+.35*E.y+.20*(f.N(p*.51)-.5));
float3 seal=Pav.rgb*(1.06+.18*dust-.11*W.y);
return lerp(lerp(stone,substrate,soil),seal,W.x);
""",P=s.pos,Grv=stone,Soil=soil[0],Pav=a,W=wear,E=boundary,Lane=lane)
    normal=s.math("Aggregate normal","""
float3 n=lerp(lerp(G.yxz,S.yxz,.24),A.yxz,W.x);
n.xy*=1.+(1.-W.x)*(.47-.69*W.y);
return normalize(n);
""",A=n,G=relief,S=soil[1],W=wear)
    rough=s.math("Dry tyre response","return clamp(lerp(lerp(G.r,S.r,.24)+.07-.11*W.y,A.r+.075,W.x),.74,.978);",
                 1,G=dry,A=r,W=wear,S=soil[2])
    margin(s,grass,(stone,relief,dry),soil,base,normal,rough)
    s.save()


def field(s,native,crowns,weights,roots,normal,rough):
    grass,gravel,soil=samples(s)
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
    margin(s,grass,gravel,soil,base,n,r)
