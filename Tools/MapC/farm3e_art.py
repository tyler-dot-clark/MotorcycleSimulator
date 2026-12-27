"""Private generated materials. Invoke CreateCountyArt.py -Farm3EOnly.
No ArtLab packages. All scans already ship in the project's County folder.
"""


def build(surface, ground):
    lane(surface)
    ground(field)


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
float jitter=.058*sin(4.7*p.x+2.9*p.y)+.033*cos(9.6*p.y-5.2*p.x)+.109*grit;
float foot=min(.09,.009+.54*fwidth(Edge.x));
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
seal*=1.-saturate((.21+.54*loose)*rim+.46*spill*smoothstep(.45,.9,loose));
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
float3 stone=warm*(.21+.79*grit)*(.84+.22*age+.21*W.z-.22*W.y);
stone*=lerp(1.,float3(.67,.72,.71),saturate(E.y));
float shoulder=saturate(-Track.y)*(1.-smoothstep(.0,.24+.28*W.z,Track.x));
stone=lerp(stone,float3(.082,.078,.035)*grit,shoulder*smoothstep(.19,.95,W.z));
return lerp(stone,seal,W.x);
""", P=s.pos, W=wear, C=s.tint, A=a, B=b, G=stone, F=fines, E=boundary,Track=lane))
    s.output("NORMAL", s.math("Compacted aggregate", """
float2 q=G.xy-float2(.400,-.396);
float2 v=float2(.96*q.x-.28*q.y,.28*q.x+.96*q.y);
return normalize(float3(lerp(v*(.83-.38*W.y),N.xy*(.71-.18*W.y),W.x),1.));
""", W=wear, G=relief, N=n))
    s.output("ROUGHNESS", s.math("Dry tyre response",
             "return clamp(lerp(.66+.28*G.r,.485+.40*A.r,W.x)-.068*W.y+.041*(W.z-.5),.51,.97);",
             1, G=dry, A=r, W=wear))
    s.save()


def field(s, native, crowns, weights, roots):
    # Domain warp in metres. Fine blades, independent cut sample, moisture,
    # shade and distant soil have different phases and spatial frequencies.
    uv = s.uv_math("""
float2 p=P.xy*.01;
return (p+float2(.23*sin(.94*p.y+.28*p.x),.31*cos(.57*p.x-.38*p.y)))*.5;
""", P=s.pos)
    a, = s.scan("leafy_grass", uv, ("diff",))
    b, = s.scan("leafy_grass", s.uv_math("return float2(.794*P.x+.608*P.y,.794*P.y-.608*P.x)*.00628;",P=s.pos), ("diff",))
    c, = s.scan("leafy_grass", s.uv_math("return P.xy*.00056;", P=s.pos), ("diff",))
    mask = s.math("Parcel, growth and soil", """
float2 p=P.xy*.01;
float moist=saturate(.53+.21*sin(.084*p.x+.14*p.y)+.14*cos(.36*p.x-.09*p.y)+1.4*(C.g-.19));
float shade=saturate(Use.x+.35*(B.g-.18)+.45*Use.y);
float hay=saturate(Owner.x)*(1.-smoothstep(.38,.78,shade));
return float3(moist,shade,hay);
""",3,-725,P=s.pos,B=b,C=c,Use=s.coord(1),Owner=s.coord(2))
    return s.math("Missed edges and cut oats over native canopy and banks", """
float2 p=P.xy*.01;
float3 c=pow(max(Tint.rgb,.001),2.2);
float drift=dot(p,float2(.22,.94))+1.32*sin(p.x*.071)+.57*W.x;
float rake=sin(drift*1.81+.39*cos(drift*.43))*.095+.051*sin(.87*drift+.27);
float3 scanned=lerp(A.rgb,B.rgb,.28+.43*W.x);
float3 growth=clamp(.42+3.19*scanned,.54,1.53);
float sward=smoothstep(.17,.79,W.x+.18*sin(p.y*.42+1.57*cos(.51*p.x))+.34*(B.g-.23));
float3 green=c*growth*lerp(float3(.99,.92,.71),float3(.36,.68,.49),sward);
float3 straw=lerp(c,float3(.218,.202,.064),.36)*growth*(.89+rake+.28*(W.x-.5));
straw*=lerp(float3(1.,1.,1.),float3(.54,.81,.52),sward*sward);
float available=(1.-smoothstep(.32,.9,W.y))*(1.-saturate(Shade.x+Shade.y+Root.r+Trees.x));
float3 sod=lerp(green*float3(.58,.70,.47),straw*.72,W.z);
float3 contact=lerp(Native.rgb,sod,.71)*lerp(.95,.63,sward);
return lerp(Native.rgb,contact,available);
""", Tint=s.tint,P=s.pos,A=a,B=b,W=mask,Native=native,Trees=crowns,Shade=weights,Root=roots)
