// Inside LivingCountyArt. The baked graph owns anchors and sag in metres.
// Each conductor uses shared ring positions at segment boundaries. Quads enter
// the existing 160 m landscape batches, without collision or shadow casters.
static void Conductor(FFlintScene& S,FVector Start,FVector End,double Sag,bool bDrop,FLinearColor Wire)
{
    const int32 Steps=bDrop ? 8 : 12;
    const double Radius=bDrop ? .019 : .0155;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,End-Start).GetSafeNormal()*Radius;
    const FVector Up=FVector::UpVector*Radius;
    const FVector Ring[]={Side,Up,-Side,-Up,Side};
    FVector Previous=Start;
    for (int32 I=1;I<=Steps;++I)
    {
        const double U=double(I)/Steps;
        const FVector Next=FMath::Lerp(Start,End,U)-FVector(0,0,4.*Sag*U*(1.-U));
        for (int32 J=0;J<4;++J)
            S.Quad(Previous+Ring[J],Previous+Ring[J+1],Next+Ring[J+1],Next+Ring[J],Wire);
        Previous=Next;
    }
}

static void BuildPower(FFlintScene& S,const Saddle::FPowerNetwork& Network,const Ranch01::FPlan& Plan)
{
    using namespace MapCPlaces;
    const FLinearColor Wire(.038f,.035f,.031f),FirPole(.181f,.118f,.071f);
    const FVector Up=FVector::UpVector;
    TGuardValue<ECountyLayer> Finish(S.Layer,ECountyLayer::Metal);
    TGuardValue<bool> Cast(S.bCastLandscapeShadows,false);
    int32 Primary=0,Drops=0,Poles=0,Transformers=0;
    double Run=0.;
    TMap<int32,FVector> Taps;
    for (const auto& Edge:Network.Spans)
    {
        const auto& A=Network.Nodes[Edge.A];
        const auto& B=Network.Nodes[Edge.B];
        if (Edge.bDrop)
        {
            const auto* Home=B.Kind==3 ? Plan.Find(B.Seed) : nullptr;
            const FVector End=Home ? Home->Service : B.P+Up*B.H;
            const FVector Direction=(End-A.P).GetSafeNormal2D();
            if (B.Kind==3 || !Taps.Contains(Edge.A)) Taps.Add(Edge.A,Direction);
            const double Sag=Home && Home->Sag>0. ? Home->Sag:Edge.Sag;
            if (B.Kind==4 && B.Seed==0x564C01u)
            {
                if (B.Arm.Z>.001) S.Rod(End-B.Arm,End,.029,Zinc);
            }
            else if (!Home)
            {
                S.Rod(B.P+Up*1.18,End,.045,Zinc);
                S.Box(B.P+Up*1.53,{.27,.23,.49},Slate,Direction.Rotation().Yaw);
            }
            else UE_LOG(LogTemp,Display,TEXT("Ranch01 drop site=%s endM=%s sagM=%.3f"),Home->Delivery->Site,*End.ToString(),Sag);
            Conductor(S,A.P+Up*8.3,End,Sag,true,Wire);
            ++Drops;
        }
        else
        {
            const double Pair=FVector::DotProduct(A.Arm,B.Arm)<0. ? -1. : 1.;
            for (double Offset:{-.46,.46})
                Conductor(S,A.P+Up*A.H+A.Arm*Offset,B.P+Up*B.H+B.Arm*(Offset*Pair),Edge.Sag,false,Wire);
            ++Primary;
            Run+=FVector::Dist2D(A.P,B.P);
        }
    }
    for (int32 I=0;I<Network.Nodes.Num();++I)
    {
        const auto& Node=Network.Nodes[I];
        if (Node.IsMast()) continue;
        ++Poles;
        const FVector P=Node.P;
        const FVector Top=P+Up*Node.H;
        const bool bTransformer=Node.Kind==1 || Node.Kind==5;
        S.Layer=ECountyLayer::Wood;
        // Same crash group and buried depth as the historic kind 10 pole.
        S.Cylinder(P+Up*((Node.H-.23)*.5),bTransformer ? .145 : .112,Node.H+.29,FirPole,true);
        S.Box(Top-Up*.25,{1.18,.17,.15},FirPole,Node.Arm.Rotation().Yaw);
        S.Layer=ECountyLayer::Metal;
        // RD015 includes the two pins, insulators and braces on cans.
        if (!bTransformer || !FParse::Param(FCommandLine::Get(),TEXT("Valley02")))
        for (double Side:{-.46,.46})
            S.Cylinder(Top-Up*.08+Node.Arm*Side,.078,.23,Glass);
        if (!bTransformer) continue;
        ++Transformers;
        // The crossarm follows the through line. Only the can faces the service.
        const FVector* Tap=Taps.Find(I);
        const FVector Facing=Tap ? *Tap : FVector::CrossProduct(Node.Arm,Up);
        const FVector Can=P+Facing*.43;
        S.Cylinder(Can+Up*7.45,.303,.96,Zinc);
        for (double Z:{7.02,7.88})
        {
            S.Cylinder(Can+Up*Z,.336,.062,Slate);
            S.Box(P+Facing*.2+Up*Z,{.41,.146,.09},Slate,Facing.Rotation().Yaw);
        }
        const double Side=FVector::DotProduct(Facing,Node.Arm)<0. ? -.46 : .46;
        S.Rod(Can+Up*7.92,Top+Node.Arm*Side,.026,Wire);
        S.Rod(Can+Up*7.92,P+Up*8.3,.019,Wire);
    }
    UE_LOG(LogTemp,Display,TEXT("Living012 built poles=%d transformers=%d primaries=%d drops=%d runM=%.1f wireSegments=%d wood=%s metal=%s"),
        Poles,Transformers,Primary,Drops,Run,24*Primary+8*Drops,
        *GetPathNameSafe(S.Impl.Layers[int32(ECountyLayer::Wood)]),*GetPathNameSafe(S.Impl.Layers[int32(ECountyLayer::Metal)]));
}
