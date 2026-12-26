"""Private generated materials. Invoke CreateCountyArt.py -Farm3EOnly.
No ArtLab packages. All scans already ship in the project's County folder.
"""


def build(surface):
    lane(surface)
    field(surface)


def lane(surface):
    s = surface("Farm3ELane")
    lane = s.coord(1)  # signed offset and half-width, metres
    boundary = s.coord(2)  # signed distance to seam, loose substrate class
    a, n, r = s.scan("asphalt_04", s.uv_math("return P.xy*.00372;", P=s.pos))
    b, = s.scan("asphalt_02", s.uv_math("return float2(.8*P.x+.6*P.y,.8*P.y-.6*P.x)*.00129;", P=s.pos), ("diff",))
    stone, relief, dry = s.scan("gravel_ground_01", s.uv_math(
        "return float2(.96*P.x+.28*P.y,.96*P.y-.28*P.x)/float2(156.,312.);", P=s.pos))
    fines, = s.scan("gravel_ground_01", s.uv_math(
        "return float2(.41*P.x-.912*P.y,.41*P.y+.912*P.x)*.00355;", P=s.pos), ("diff",))
    wear = s.math("Tracked grit and shared contact edge", """
float2 p=World.xy*.01;
float wave=.55*sin(dot(p,float2(.62,.19)))+.45*cos(dot(p,float2(.17,-.78)));
float grit=clamp((G.r-.20)*2.9+(F.r-.21)*1.4,-.65,.65);
float loose=saturate(.51+grit+.19*wave);
float jitter=.037*sin(4.7*p.x+2.9*p.y)+.022*cos(9.6*p.y-5.2*p.x)+.084*grit;
float foot=min(.09,.009+.54*fwidth(Edge.x));
float seal=smoothstep(-foot,foot,Edge.x+jitter);
float x=abs(Lane.x+.048*wave);
float tyre=abs(x-(Lane.y>2.7 ? .53*Lane.y : 0.));
float worn=(1.-smoothstep(.06,.43,abs(tyre-.81)+.08*grit))*step(.5,Lane.y);
float rim=step(.5,Lane.y)*smoothstep(-.27,.035,x-Lane.y+.09*wave+jitter);
float spill=1.-smoothstep(.02,.27+.15*loose+.12*worn,abs(Edge.x));
seal*=1.-saturate((.21+.54*loose)*rim+.59*spill*smoothstep(.58,.97,loose));
return float3(seal,worn,loose);
""", 3, -730, World=s.pos, G=stone, F=fines, Edge=boundary, Lane=lane)
    s.output("BASE_COLOR", s.math("Sun faded seal and packed stone", """
float2 p=P.xy*.01;
float age=.5+.23*sin(p.x*.137+p.y*.081)+.17*cos(p.y*.43-p.x*.13)+.1*sin(p.y*1.76+p.x*1.02);
float3 fine=clamp(4.75*A.rgb,.35,1.57);
float3 coarse=clamp(9.6*B.rgb,.26,1.72);
float3 seal=float3(.068,.067,.068)*fine*lerp(1.,coarse,.22+.41*age)*(.88+.27*age-.12*W.y);
float3 pigment=pow(max(C.rgb,.001),2.2);
float3 warm=lerp(float3(.20,.154,.106),pigment,smoothstep(0.,1.5,-E.x));
float3 grit=clamp(G.rgb*2.68+F.rgb*.65,.35,1.65);
float3 stone=warm*(.33+.67*grit)*(.88+.17*age+.18*W.z-.14*W.y);
stone*=lerp(1.,float3(.84,.735,.59),saturate(E.y));
return lerp(stone,seal,W.x);
""", P=s.pos, W=wear, C=s.tint, A=a, B=b, G=stone, F=fines, E=boundary))
    s.output("NORMAL", s.math("Compacted aggregate", """
float2 q=G.xy-float2(.400,-.396);
float2 v=float2(.96*q.x-.28*q.y,.28*q.x+.96*q.y);
return normalize(float3(lerp(v*(.83-.38*W.y),N.xy*(.71-.18*W.y),W.x),1.));
""", W=wear, G=relief, N=n))
    s.output("ROUGHNESS", s.math("Dry tyre response",
             "return clamp(lerp(.66+.28*G.r,.485+.40*A.r,W.x)-.068*W.y+.041*(W.z-.5),.51,.97);",
             1, G=dry, A=r, W=wear))
    s.save()


def field(surface):
    s = surface("Farm3EField")
    # Domain warp in metres. Fine blades, independent cut sample, moisture,
    # shade and distant soil have different phases and spatial frequencies.
    uv = s.uv_math("""
float2 p=P.xy*.01;
return (p+float2(.23*sin(.94*p.y+.28*p.x),.31*cos(.57*p.x-.38*p.y)))*.5;
""", P=s.pos)
    a, n, r = s.scan("leafy_grass", uv)
    b, = s.scan("leafy_grass", s.uv_math("return float2(.794*P.x+.608*P.y,.794*P.y-.608*P.x)*.00628;",P=s.pos), ("diff",))
    c, = s.scan("leafy_grass", s.uv_math("return P.xy*.00056;", P=s.pos), ("diff",))
    litter, k, t = s.scan("leaves_forest_ground",s.uv_math("return float2(.6*P.x-.8*P.y,.8*P.x+.6*P.y)*.0025;",P=s.pos))
    mask = s.math("Parcel, growth and soil", """
float2 p=P.xy*.01;
float moist=saturate(.53+.21*sin(.084*p.x+.14*p.y)+.14*cos(.36*p.x-.09*p.y)+1.4*(C.g-.19));
float shade=saturate(Use.x+.35*(B.g-.18)+.45*Use.y);
float hay=saturate(Owner.x)*(1.-smoothstep(.38,.78,shade));
return float3(moist,shade,hay);
""",3,-725,P=s.pos,B=b,C=c,Use=s.coord(1),Owner=s.coord(2))
    s.output("BASE_COLOR",s.math("Missed edges, cut oats and leaf mould", """
float2 p=P.xy*.01;
float3 c=pow(max(Tint.rgb,.001),2.2);
float drift=dot(p,float2(.22,.94))+1.32*sin(p.x*.071)+.57*W.x;
float rake=sin(drift*1.81+.39*cos(drift*.43))*.051+.035*sin(.87*drift+.27);
float3 scanned=lerp(A.rgb,B.rgb,.28+.43*W.x);
float3 growth=clamp(.42+3.19*scanned,.54,1.53);
float3 green=c*growth*lerp(float3(1.08,.94,.75),float3(.69,.88,.69),W.x);
float3 straw=lerp(c,float3(.232,.219,.076),.36)*growth*(.97+rake+.18*(W.x-.5));
float3 bed=c*clamp(.48+3.34*D.rgb,.48,1.31)*float3(.89,.84,.77);
return lerp(lerp(green,straw,W.z),bed,smoothstep(.23,.96,W.y));
""", Tint=s.tint,P=s.pos,A=a,B=b,W=mask,D=litter))
    s.output("NORMAL",s.math("Short fibre response",
             "return normalize(float3(lerp(A.xy*.41,B.xy*.53,W.y),1.));", A=n,B=k,W=mask))
    s.output("ROUGHNESS",s.math("Pasture finish",
             "return clamp(.65+.31*lerp(A.r,B.r,W.y)-.06*W.x,.72,.97);",1,A=r,B=t,W=mask))
    s.save()
