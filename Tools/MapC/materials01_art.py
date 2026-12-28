"""Opt-in Map C surfaces. Invoked by CreateCountyArt with -Materials01Only -Roadside01."""
from pathlib import Path
import runpy
import unreal as u

ROOT = "/Game/ArtLab/Materials01"
ART = runpy.run_path(str(Path(__file__).with_name("farm3e_art.py")))
M = u.MaterialEditingLibrary


def inputs():
    library = u.EditorAssetLibrary
    for name in ("Grit", "Repair", "Weather"):
        key = ROOT+"/T_"+name
        if not library.does_asset_exist(key):
            file = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/"Saved/Materials01/Inputs"/("T_"+name+".png")
            if not file.is_file():
                raise FileNotFoundError(file)
            job = u.AssetImportTask()
            job.set_editor_property("filename",file.as_posix())
            job.set_editor_property("destination_path",ROOT)
            job.set_editor_property("automated",True)
            job.set_editor_property("save",False)
            u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
            tex = library.load_asset(key)
            tc = u.TextureCompressionSettings
            tex.set_editor_property("compression_settings",tc.TC_MASKS if name=="Weather" else tc.TC_DEFAULT)
            tex.set_editor_property("srgb",name!="Weather")
            if not library.save_loaded_asset(tex,False):
                raise RuntimeError(key)
        tex = library.load_asset(key)
        if not tex or tex.get_editor_property("srgb") != (name!="Weather"):
            raise RuntimeError(key)


def layer(s,name,uv):
    sample = s.node(u.MaterialExpressionTextureSample,-1090)
    sample.set_editor_property("texture",u.load_asset(ROOT+"/T_"+name))
    sample.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    sampler = u.MaterialSamplerType
    sample.set_editor_property("sampler_type",sampler.SAMPLERTYPE_MASKS if name=="Weather" else sampler.SAMPLERTYPE_COLOR)
    if not M.connect_material_expressions(uv,"",sample,"UVs"):
        raise RuntimeError(name)
    if name=="Weather":
        return sample
    # A custom node connected to the default sample output only receives RGB.
    alpha=s.node(u.MaterialExpressionComponentMask,-870)
    for channel in "rgba":
        alpha.set_editor_property(channel,channel=="a")
    if not M.connect_material_expressions(sample,"RGBA",alpha,""):
        raise RuntimeError("coverage "+name)
    return sample,alpha


def noise(s,scale):
    return layer(s,"Weather",s.uv_math(f"return P.xy/{scale*100}.0;",P=s.pos))


def lane(s,comparison):
    grass,gravel,soil=ART["samples"](s,surveyed=True)
    broad,local=noise(s,138),noise(s,13)
    # No discontinuous UVs in the travel scans. Keep their derivatives and
    # normal transforms paired even as the fraction of exposed stone varies.
    uv=s.uv_math("return P.yx*.005+(M.gb-.5)*.105;",P=s.pos,M=local)
    pavement,pn,pr=ART["scan"](s,"08",uv)
    alt=s.uv_math("return float2(.8*P.x+.6*P.y,.8*P.y-.6*P.x)/"+("300.;" if comparison else "400.;"),P=s.pos)
    chip,cn,cr=s.scan("asphalt_02" if comparison else "asphalt_04",alt)
    gravel_uv=s.uv_math("return P.xy/300.;",P=s.pos)
    stones,sn,sr=s.scan("gravel_ground_01",gravel_uv)
    lane_uv,edge=s.coord(1),s.coord(2)
    # #11 is a linear deposit concentrated at the last rows of the map.
    # Tile along a verge, never across a road or around the whole yard.
    grit,ga=layer(s,"Grit",s.uv_math("""
float run=dot(P.xy,float2(.78,.626))*.01;
float rim=L.y>1.97 ? abs(abs(L.x)-L.y) : 1.;
float d=min(rim,abs(E.x))+.105*(N.g-.5)+.13*(N.r-.5);
return float2(.5*run+.22*N.r,clamp(.936-1.75*d,.08,.965));
""",P=s.pos,N=local,L=lane_uv,E=edge))
    # Nonrepeating repairs. The rectangle lies entirely inside its cell,
    # including at the maximum rotation. Gate by physical pavement below.
    loc=s.math("Maintenance footprint",ART["NOISE"]+"""
float2 p=P.xy/680.;
float2 id=floor(p);
float choose=f.H(id+21.);
float2 q=(frac(p)-.5)*6.8+(float2(f.H(id),f.H(id+13.))-.5)*3.;
float a=6.28318*f.H(id-7.);
float2 uv=float2(dot(q,float2(cos(a),sin(a))),dot(q,float2(-sin(a),cos(a))));
uv=uv*float2(.5,1.)*lerp(.88,1.38,f.H(id+31.));
float edge=max(abs(uv.x),abs(uv.y));
return float3(saturate(uv+.5),step(.61,choose)*(1.-smoothstep(.44,.495,edge)));
""",3,-1270,P=s.pos)
    repair,ra=layer(s,"Repair",s.uv_math("return Q.xy;",Q=loc))
    wear=s.math("Crown, travelled paths and surveyed throat","""
float flow=.18*(B.b-.5)+.085*(M.r-.5);
float x=abs(L.x+flow);
float track=abs(x-(L.y>2.7 ? L.y*.52 : 0.));
float regular=smoothstep(1.97,2.,L.y);
float granular=clamp((G.g-.285)*1.8+(Stone.g-.24)*1.15,-.35,.36);
float tyre=1.-smoothstep(.045,.48,abs(track-.80)+.17*granular+.095*(M.g-.5));
float use=regular*tyre;
if(L.y<-.05) use=(1.-smoothstep(.08,.55,abs(L.x-.81+flow)))*smoothstep(.05,.85,-L.y);
if(E.y<-.5) use=saturate(-1.-E.y);
float chip=.16*(M.g-.5)+.085*(M.b-.5)+.16*granular;
float foot=clamp(.012+.42*fwidth(E.x),.012,.105);
float seal=smoothstep(-foot,foot,E.x+chip);
if(E.y<-.1 && E.y>-.5) seal*=smoothstep(.02,.31,E.x+chip);
// Class 3 shoulders share a lateral datum with the sealed edge. Evaluate
// one continuous seal weight there. Never extend this onto Farm Lane.
float side=abs(L.x)-L.y+chip+.36*flow;
float lip=regular*smoothstep(3.65,3.99,E.x)*smoothstep(-.38,.05,side);
float through=regular*max(smoothstep(3.8,4.,E.x),saturate(E.y));
seal=lerp(seal,1.-smoothstep(-.16,.075,side),through);
float join=1.-smoothstep(.02,.40,abs(E.x)+chip);
float dust=saturate(max(lip,join)*(.51+.43*granular+.44*(M.r-.5)));
float border=max(join,regular*smoothstep(-.35,.055,side));
return float3(seal*(1.-.38*dust),use,max(border,saturate(E.y)));
""",3,-740,B=broad,M=local,L=lane_uv,E=edge,G=gravel[0],Stone=stones)
    marks=s.math("Patches, fines and loose chips","""
float m=Q.z*Mask*smoothstep(.73,1.,W.x);
float spill=saturate(1.2*W.z+(.30-.22*W.y)*(1.-W.x));
float gravel=Grit*spill*smoothstep(.44,.71,N.r+.49*(N.b-.5));
float loose=saturate(.50+.31*(N.r-.5)+.38*(N.g-.5)+.31*W.z-.36*W.y);
return float3(m,gravel,loose);
""",3,-640,Q=loc,Mask=ra,Grit=ga,W=wear,N=local)
    # Match the bulk reflectance of the two competing chip sources.
    gain=".41" if comparison else ".19"
    base=s.math("Summer seal and crusher run","""
float3 chips=C.rgb*GAIN;
float3 exposed=max(.012,(chips-.044)*1.67+.044);
float3 tar=lerp(min(A.rgb*1.54,.135),exposed,.31+.47*M.r);
float fade=smoothstep(.19,.83,B.r+.4*(B.g-.5));
float3 dry=tar*(.80+.45*fade+.235*(M.g-.5)-.16*W.y);
dry=lerp(dry,dry*.24+Repair.rgb*float3(.42,.52,.69),D.x);
float3 fines=G.rgb*float3(.53,.55,.55);
float3 gravel=lerp(fines,Stone.rgb*float3(.62,.70,.84),D.z);
float earth=saturate(.13+.26*(B.g-.5)+.16*(M.r-.5)+.52*W.z+.14*W.y);
float3 loose=lerp(gravel,Soil.rgb*float3(.60,.65,.68),earth);
loose*=1.02-.245*W.y+.22*(B.b-.5)+.23*(M.b-.5);
loose*=1.-.16*saturate(-L.y)-.20*W.z;
float3 color=lerp(loose,dry,W.x);
return lerp(color,Grit.rgb*.88,D.y*.94);
""".replace("GAIN",gain),A=pavement,C=chip,G=gravel[0],Stone=stones,Soil=soil[0],Grit=grit,
                Repair=repair,W=wear,D=marks,M=local,B=broad,L=lane_uv)
    n=s.math("Projected aggregate relief","""
float2 chip=float2(.8*C.x-.6*C.y,.6*C.x+.8*C.y);
float2 pavement=A.yx*.78+chip*.41;
float2 gravel=lerp(G.yx,(S.xy-float2(.443,-.440)),D.z);
gravel=lerp(gravel,Earth.yx,.16+.25*W.z)*(1.38-.57*W.y);
return normalize(float3(lerp(gravel,pavement,W.x)*(1.-.20*D.x),1.));
""",A=pn,C=cn,S=sn,G=gravel[1],Earth=soil[1],D=marks,W=wear)
    rough=s.math("Dry wheel polish","""
float road=.71+.55*(A.r-.829)+.19*(C.r-.62)+.115*(M.g-.5)-.087*W.y+.036*D.x;
float gravel=lerp(G.r,.57+.32*S.r,D.z)+.055-.078*W.y;
return clamp(lerp(gravel,road,W.x)+.06*W.z,.57,.965);
""",1,A=pr,C=cr,G=gravel[2],S=sr,M=local,W=wear,D=marks)
    ART["margin"](s,grass,gravel,soil,base,n,rough)
    s.save()


def field(s,blend,grass,soil,leaves,base,n,r):
    m=noise(s,34)
    weights=s.math("Shelter and farmyard wear","""
float shelter=saturate(B.y*1.12+.42*B.z*smoothstep(.19,.63,U.x));
float yard=1.-smoothstep(.09,.55,abs(Owner.y-6.));
float patch=smoothstep(.32,.78,M.r+.4*(M.g-.5)+.24*(M.b-.5));
float earth=saturate(.43*shelter+.49*yard+.105*B.x)*patch;
return float3(earth,saturate(shelter*(1.-yard)*(.14+.62*M.g)),B.z*(.6+.4*B.x));
""",3,B=blend,U=s.coord(1),Owner=s.coord(2),M=m)
    color=s.math("Worn earth below the stems","""
float3 turf=Base.rgb*(1.+W.z*(.34*(M.g-.5)+.19*(M.b-.5)));
float3 loam=Soil.rgb*float3(.39,.42,.37);
return lerp(lerp(turf,loam,W.x),Leaves.rgb*1.08,W.y);
""",Base=base,Soil=soil[0],Leaves=leaves[0],M=m,W=weights)
    normal=s.math("Litter relief","return normalize(lerp(lerp(N.xyz,S.yxz,W.x),L.yxz,W.y));",
                  N=n,S=soil[1],L=leaves[1],W=weights)
    return color,normal,r


def strip(s,wear,c,n,r,g,gn,gr):
    m=noise(s,13)
    grit,alpha=layer(s,"Grit",s.uv_math("""
float2 lip=Extent.xy-abs(L.xy);
return float2((L.x+L.y)*.5,clamp(.95-1.25*min(lip.x,lip.y),.06,.96));
""",L=s.coord(1),Extent=s.coord(2)))
    s.output("BASE_COLOR",s.math("Chalk and aggregate","""
float3 slab=C.rgb*float3(.52,.51,.61)*(.83+.32*M.r-.24*W.z);
float3 dust=G.rgb*float3(.68,.74,.84);
float3 finish=lerp(slab,dust,saturate(W.x+.19*smoothstep(.54,.83,M.g)));
return lerp(finish,Grit.rgb,saturate(Alpha*(W.x+.18*M.b)))*(1.-W.y);
""",C=c,G=g,W=wear,M=m,Grit=grit,Alpha=alpha))
    s.output("NORMAL",s.math("Cement grain","return normalize(float3(lerp(N.xy*.75,(G.xy-float2(.443,-.440))*.84,W.x),1.));",
                             N=n,G=gn,W=wear))
    s.output("ROUGHNESS",s.math("Parking wear","return clamp(.39+.45*lerp(R.r,G.r,W.x)-.09*W.z+.08*(M.b-.5),.58,.95);",
                                1,R=r,G=gr,W=wear,M=m))


def build(surface,ground,kickstand):
    if not ART["ROADSIDE"]:
        raise ValueError("Materials 01 requires -Roadside01")
    inputs()
    command=u.SystemLibrary.get_command_line()
    lane(surface("Lane",folder=ROOT),"-Chip02" in command)
    if "-LaneOnly" not in command:
        def cover(*args):
            ART["field"](*args,finish=field)
        ground(cover,surface("Field",folder=ROOT))
        kickstand(surface("Strip",folder=ROOT),strip)
