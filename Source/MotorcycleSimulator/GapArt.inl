// Assembly SHA256 6342a18b4b178597d289b58337e8b9795089d75ba4cc352470814d78a2f6225d
// Private one-run candidate. Metres in the reflected (east, south, up) district frame.
// Compiled after HalfMoon.inl. All placement is done once at startup, while the
// world contact index is still available. Visual geometry never drives wheel grip.
namespace GapArt
{
    struct FArt
    {
        const TCHAR* Name;
        const TCHAR* Folder;
        int32 Triangles;
        int32 Lods;
    };
    static constexpr FArt Kitchen={TEXT("Kitchen"),TEXT("/Game/ASSET01/FC_SG_002_r02/A02/"),16424,1};
    static constexpr FArt Hatch={TEXT("Hatch"),TEXT("/Game/ASSET01/FC_SG_002_r02/A02/"),36,1};
    static constexpr FArt Shutter={TEXT("Shutter"),TEXT("/Game/ASSET01/FC_SG_002_r02/A02/"),132,1};
    static constexpr FArt Board={TEXT("Board"),TEXT("/Game/ASSET01/FC_SG_005_r01/A02/"),3232,1};
    static constexpr FArt Bay={TEXT("Bay"),TEXT("/Game/ASSET01/FC_SG_006_r01/A02/"),56232,1};
    static constexpr FArt H9Seats={TEXT("H9Seats"),TEXT("/Game/ASSET01/FC_SG_003_r01/A01/"),18972,1};
    static constexpr FArt M8Seats={TEXT("M8Seats"),TEXT("/Game/ASSET01/FC_SG_003_r01/A01/"),720,1};
    static constexpr FArt PorchProps={TEXT("PorchProps"),TEXT("/Game/ASSET01/FC_SG_012_r01/A01/"),17228,1};
    static constexpr FArt BootSteel={TEXT("BootSteel"),TEXT("/Game/ASSET01/FC_SG_012_r01/A01/"),120,1};
    static constexpr FArt YardTools={TEXT("YardTools"),TEXT("/Game/ASSET01/FC_SG_012_r01/A01/"),1764,1};
    static constexpr FArt Camp={TEXT("Camp"),TEXT("/Game/ASSET01/FC_SG_007_r01/A01/"),81904,3};
    static constexpr FArt Lease={TEXT("Lease"),TEXT("/Game/ASSET01/FC_SG_008_r01/A01/"),6656,1};
    static constexpr FArt LeaseBoard={TEXT("LeaseBoard"),TEXT("/Game/ASSET01/FC_SG_008_r01/A01/"),19988,1};
    static constexpr FArt NorthPosts={TEXT("NorthPosts"),TEXT("/Game/ASSET01/FC_SG_008_r01/A01/"),84,1};
    static constexpr FArt NorthArm={TEXT("NorthArm"),TEXT("/Game/ASSET01/FC_SG_008_r01/A01/"),1220,1};
    static constexpr FArt SouthPosts={TEXT("SouthPosts"),TEXT("/Game/ASSET01/FC_SG_008_r01/A01/"),84,1};
    static constexpr FArt SouthArm={TEXT("SouthArm"),TEXT("/Game/ASSET01/FC_SG_008_r01/A01/"),1220,1};
    static constexpr FArt ClockHouse={TEXT("ClockHouse"),TEXT("/Game/ASSET01/FC_SG_009_r01/A01/"),37456,3};
    static constexpr FArt BlueRung={TEXT("BlueRung"),TEXT("/Game/ASSET01/FC_SG_009_r01/A01/"),5324,1};
    static constexpr FArt LongRoof={TEXT("LongRoof"),TEXT("/Game/ASSET01/FC_SG_010_r01/A01/"),59660,3};
    static constexpr FArt Cookhouse={TEXT("Cookhouse"),TEXT("/Game/ASSET01/FC_SG_011_r01/A01/"),154772,3};
    static constexpr FArt Facilities={TEXT("Facilities"),TEXT("/Game/ASSET01/FC_SG_013_r01/A01/"),74652,1};
    static constexpr FArt PanelA0={TEXT("PanelA0"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),420,1};
    static constexpr FArt PanelA1={TEXT("PanelA1"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),408,1};
    static constexpr FArt PanelA2={TEXT("PanelA2"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),408,1};
    static constexpr FArt PanelB0={TEXT("PanelB0"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),420,1};
    static constexpr FArt PanelB1={TEXT("PanelB1"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),408,1};
    static constexpr FArt PanelB2={TEXT("PanelB2"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),408,1};
    static constexpr FArt GatePostA={TEXT("GatePostA"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),72,1};
    static constexpr FArt GateLeafA={TEXT("GateLeafA"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),252,1};
    static constexpr FArt GatePostB={TEXT("GatePostB"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),72,1};
    static constexpr FArt GateLeafB={TEXT("GateLeafB"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),252,1};
    static constexpr FArt SpectatorRail={TEXT("SpectatorRail"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),144,1};
    static constexpr FArt Latch={TEXT("Latch"),TEXT("/Game/ASSET01/FC_SG_014_r01/A01/"),744,1};
    static constexpr FArt Pickup={TEXT("Pickup"),TEXT("/Game/ASSET01/FC_SG_015_r01/A01/"),26048,1};
    static constexpr FArt Trailer={TEXT("Trailer"),TEXT("/Game/ASSET01/FC_SG_015_r01/A01/"),25416,1};
    static constexpr FArt Tracker={TEXT("Tracker"),TEXT("/Game/ASSET01/FC_SG_015_r01/A01/"),36816,1};
    static constexpr FArt Tank={TEXT("Tank"),TEXT("/Game/ASSET01/FC_SG_015_r01/A01/"),3196,1};
    static constexpr FArt Bank={TEXT("Bank"),TEXT("/Game/ASSET01/FC_SG_016_r01/A01/"),1612,1};
    static constexpr FArt Horn={TEXT("Horn"),TEXT("/Game/ASSET01/FC_SG_016_r01/A01/"),452,1};
    static constexpr FArt SpareBlank={TEXT("SpareBlank"),TEXT("/Game/ASSET01/FC_SG_016_r01/A01/"),244,1};
    static constexpr FArt StoredPanel={TEXT("StoredPanel"),TEXT("/Game/ASSET01/FC_SG_016_r01/A01/"),260,1};
    static constexpr FArt FinishFlag={TEXT("FinishFlag"),TEXT("/Game/ASSET01/FC_SG_016_r01/A01/"),612,1};
    static constexpr FArt HaulerGate={TEXT("HaulerGate"),TEXT("/Game/ASSET01/FC_FN_018_r01/A01/"),592,1};
    static constexpr FArt HaulerLeafA={TEXT("HaulerLeafA"),TEXT("/Game/ASSET01/FC_FN_018_r01/A01/"),2132,1};
    static constexpr FArt HaulerLeafB={TEXT("HaulerLeafB"),TEXT("/Game/ASSET01/FC_FN_018_r01/A01/"),2036,1};

    struct FFrame
    {
        FVector At;
        double Yaw;
        FVector P(double X,double Y,double Z) const
        {
            return At+FRotator(0,Yaw,0).RotateVector(FVector(X,Y,Z));
        }
        FFrame Offset(double X,double Y,double Z=0.,double Spin=0.) const
        {
            return {P(X,Y,Z),Yaw+Spin};
        }
    };

    static void Block(FFlintScene& S,const FFrame& A,double X,double Y,double Z,FVector Size,ECountyLayer Mat=ECountyLayer::Wood)
    {
        S.Obstacle(A.P(X,Y,Z),Size,A.Yaw,Mat);
    }

    struct FBuild
    {
        FFlintScene& S;
        TMap<const FArt*,UStaticMesh*> Loaded;
        TMap<const FArt*,UInstancedStaticMeshComponent*> Fence;
        int32 NumMounted=0,Missing=0,HeightMiss=0,NumPanels=0;
        explicit FBuild(FFlintScene& In):S(In) {}

        double Z(double X,double Y,double Hint)
        {
            FireTowerData::Hit Hit;
            if (FireTower::Data().Query(X,Y,Hit) && FMath::IsFinite(Hit.Z)) return Hit.Z;
            if (++HeightMiss<=5) UE_LOG(LogTemp,Warning,TEXT("GapArt terrain missing %.2f %.2f"),X,Y);
            return Hint;
        }
        FFrame Grounded(double X,double Y,double Hint,double Yaw=0.)
        {
            return {FVector(X,Y,Z(X,Y,Hint)),Yaw};
        }

        UStaticMesh* Resolve(const FArt& Item)
        {
            if (auto* Existing=Loaded.Find(&Item)) return *Existing;
            const FString Base=Item.Folder;
            const FString Name=FString(TEXT("SM_"))+Item.Name;
            const FString AssetPath=Base+Name+TEXT(".")+Name;
            const FString Finish=Base+TEXT("M_Finish.M_Finish");
            UStaticMesh* Model=nullptr;
            if (FPackageName::DoesPackageExist(Base+Name) && FPackageName::DoesPackageExist(Base+TEXT("M_Finish")))
                Model=LoadObject<UStaticMesh>(nullptr,*AssetPath);
            if (!Model || Model->GetNumLODs()!=Item.Lods || Model->GetNumTriangles(0)!=Item.Triangles ||
                Model->GetStaticMaterials().Num()!=1 || GetPathNameSafe(Model->GetMaterial(0))!=Finish)
            {
                ++Missing;
                Model=nullptr;
                UE_LOG(LogTemp,Warning,TEXT("GapArt skipped bad binding %s"),*AssetPath);
            }
            else UE_LOG(LogTemp,Display,TEXT("GapArt bound %s triangles=%d lod=%d finish=%s"),
                        *AssetPath,Item.Triangles,Item.Lods,*Finish);
            Loaded.Add(&Item,Model);
            return Model;
        }

        bool Put(const FArt& Item,const FFrame& Frame,double Range,bool Shadows=true)
        {
            auto* Model=Resolve(Item);
            if (!Model) return false;
            auto* Part=S.Impl.Part<UStaticMeshComponent>();
            Part->SetStaticMesh(Model);
            Part->SetRelativeLocationAndRotation(Frame.At*100.,FRotator(0.,Frame.Yaw,0.));
            Part->SetCullDistance(float(Range*100.));
            Part->SetCastShadow(Shadows);
            Part->SetVisibleInRayTracing(false);
            Part->ComponentTags.Add(TEXT("GapArt"));
            Part->RegisterComponent();
            UE_LOG(LogTemp,Display,TEXT("GapArt mount %s at=%.4f,%.4f,%.4f yaw=%.3f live=%d"),
                   Item.Name,Frame.At.X,Frame.At.Y,Frame.At.Z,Frame.Yaw,int32(Part->IsRegistered()));
            ++NumMounted;
            return true;
        }

        // Stretch only the horizontal set-out of each kit panel. The end post
        // belongs to each forward panel, so there is no duplicate at a joint.
        void Panel(const FArt& Item,FVector A,FVector B,double Y0,double Y1,bool Public=false)
        {
            const FVector D=B-A;
            auto* Model=Resolve(Item);
            if (!Model)
            {
                TGuardValue<ECountyLayer> Paint(S.Layer,ECountyLayer::Wood);
                S.Beam(A+FVector(0,0,.6),B+FVector(0,0,.6),.17,1.2,{.18f,.103f,.055f});
            }
            else
            {
                auto*& Group=Fence.FindOrAdd(&Item);
                if (!Group)
                {
                    Group=S.Impl.Part<UInstancedStaticMeshComponent>();
                    Group->SetStaticMesh(Model);
                    Group->SetCastShadow(Public);
                    Group->SetVisibleInRayTracing(false);
                    Group->SetCullDistances(0,Public ? 23500 : 36000);
                    Group->ComponentTags.Add(TEXT("GapArt"));
                }
                const FVector Span=D/(Y1-Y0);
                const FQuat Align=FRotationMatrix::MakeFromYZ(Span,FVector::UpVector).ToQuat();
                // Catch convex and concave changes on the bank below each foot.
                double Sink=.012;
                for (double T:{.2,.4,.6,.8})
                {
                    const FVector Point=A+D*T;
                    Sink=FMath::Max(Sink,Point.Z-Z(Point.X,Point.Y,Point.Z)+.011);
                }
                const FVector P=A-Span*Y0-Align.RotateVector(FVector(Public ? -3.199:0.,0.,Sink));
                Group->AddInstance(FTransform(Align,100.*P,FVector(1.,Span.Size(),1.)));
                ++NumPanels;
            }
            const double H=Public ? 1.12:1.76;
            S.Obstacle((A+B)*.5+FVector(0.,0.,H*.5-.025),{D.Size2D()+.024,.13,H+.05},D.Rotation().Yaw,
                Public ? ECountyLayer::Wood:ECountyLayer::Metal);
        }
    };

    static void CircuitFence(FBuild& B)
    {
        auto& S=B.S;
        const FFrame East=B.Grounded(5976.,4295.,261.387,180.);
        const FFrame A=East.Offset(-.119,3.126), C=East.Offset(-.119,-3.126);
        B.Put(GatePostA,A,235.,false);
        B.Put(GatePostB,C,235.,false);
        if (FParse::Param(FCommandLine::Get(),TEXT("ValleyLife")))
        {
            // Park the leaves against their hinge posts, swung towards the inside.
            // Each obstruction follows its own frame. No latch across the opening.
            const FFrame North=A.Offset(0,0,0,90.), South=C.Offset(0,0,0,-90.);
            B.Put(GateLeafA,North,280.);
            B.Put(GateLeafB,South,280.);
            Block(S,North,0.,-1.48,.92,{.19,3.25,1.84},ECountyLayer::Metal);
            Block(S,South,0., 1.48,.92,{.19,3.25,1.84},ECountyLayer::Metal);
        }
        else
        {
            const bool LeafA=B.Put(GateLeafA,A,280.),LeafB=B.Put(GateLeafB,C,280.);
            B.Put(Latch,East,120.,false);
            if (!LeafA || !LeafB)
                S.Box(East.P(-.12,0.,.83),{.17,6.35,1.3},{.25f,.055f,.037f},East.Yaw);
            Block(S,East,-.12,0.,.92,{.16,6.32,1.84},ECountyLayer::Metal);
        }

        // H2 stadium perimeter. Start each run at the true gate post and wrap
        // both halves to the west pole.
        constexpr double R=52.,Half=44.035,GateEnd=3.152;
        const double Arc=R*UE_DOUBLE_PI*.5,End=2.*(Arc+Half);
        const int32 Count=FMath::RoundToInt((End-GateEnd)/2.564);
        for (int32 Side:{-1,1})
        {
            FVector Start=East.P(0.,-Side*GateEnd,0.);
            for (int32 I=0;I<Count;++I)
            {
                const double D=GateEnd+(End-GateEnd)*(I+1)/Count;
                const double T=D<=Arc ? D/R : (D-2.*Half)/R;
                double X=0.,Y=R;
                if (D<=Arc || D>Arc+2.*Half)
                {
                    X=(D<=Arc ? Half:-Half)+R*FMath::Cos(T);
                    Y=R*FMath::Sin(T);
                }
                else X=Half+Arc-D;
                FVector Next(5880.+X,4295.+Side*Y,0.);
                Next.Z=B.Z(Next.X,Next.Y,261.42);
                const bool North=Side<0;
                const FArt& Item=I==0 ? (North ? PanelA0:PanelB0) :
                    I%2 ? (North ? PanelA1:PanelB1) : (North ? PanelA2:PanelB2);
                const double Begin=I==0 ? GateEnd : (I%2 ? 5.756 : 8.320);
                const double Stop=I==0 ? 5.756 : Begin+2.564;
                B.Panel(Item,Start,Next,-Side*Begin,-Side*Stop);
                Start=Next;
            }
        }
        // A second timber rail runs in front of the eleven bays. Its feet
        // follow the bank rather than floating on the stand datum.
        for (int32 K=-4;K<4;++K)
        {
            const FVector Left=B.Grounded(5882.+K*6.5,4234.,262.).At;
            const FVector Right=B.Grounded(5882.+(K+1)*6.5,4234.,262.).At;
            B.Panel(SpectatorRail,Left,Right,-10.52,-4.014,true);
        }
        for (const auto& Pair:B.Fence)
        {
            Pair.Value->RegisterComponent();
            UE_LOG(LogTemp,Display,TEXT("GapArt boundary %s panels=%d live=%d"),
                   Pair.Key->Name,Pair.Value->GetInstanceCount(),int32(Pair.Value->IsRegistered()));
        }
    }
    static void Returns(FBuild& B,const FFrame& Gate,double HalfWidth,int32 Count)
    {
        auto& S=B.S;
        TGuardValue<ECountyLayer> Timber(S.Layer,ECountyLayer::Wood);
        for (double Side:{-1.,1.})
        {
            FVector Last=Gate.P(0.,Side*HalfWidth,0.);
            for (int32 I=1;I<=Count;++I)
            {
                // On the lease side the first section steps behind the tag board.
                const bool BoardSide=Side<0. && HalfWidth<3.;
                FVector End=Gate.P(BoardSide ? .64+.16*I:.15*I,Side*(HalfWidth+I*2.58),0.);
                End.Z=B.Z(End.X,End.Y,Gate.At.Z);
                S.Box(End+FVector(0,0,.58),{.15,.15,1.4},{.117f,.07f,.042f},Gate.Yaw);
                for (double H:{.38,.77,1.112})
                    S.Beam(Last+FVector(0,0,H),End+FVector(0,0,H),.059,.133,{.193f,.128f,.085f});
                S.Obstacle((Last+End)*.5+FVector(0,0,.736),{(End-Last).Size2D()+.054,.139,.91},(End-Last).Rotation().Yaw,ECountyLayer::Wood);
                Last=End;
            }
        }
    }

    static void StaffGates(FBuild& B)
    {
        auto& S=B.S;
        const FFrame Work=B.Grounded(6038.345,4137.8726,261.355,98.722);
        const bool Posts=B.Put(HaulerGate,Work,320.);
        const bool A=B.Put(HaulerLeafA,Work.Offset(0,2.95),320.);
        const bool C=B.Put(HaulerLeafB,Work.Offset(0,-2.95),320.);
        if (!Posts || !A || !C)
            S.Box(Work.P(0,0,.71),{.176,6.65,1.22},{.28f,.069f,.033f},Work.Yaw);
        Block(S,Work,0.,0.,.75,{.23,6.55,1.56},ECountyLayer::Metal);
        Returns(B,Work,3.22,3);
        const FFrame CampGate=B.Grounded(5710.7208,3726.4694,264.517,10.984);
        if (!B.Put(Lease,CampGate,184.))
            S.Box(CampGate.P(0,0,.68),{.185,5.3,1.24},{.30f,.053f,.03f},CampGate.Yaw);
        Block(S,CampGate,0.,0.,.75,{.218,5.36,1.57},ECountyLayer::Metal);
        if (B.Put(LeaseBoard,CampGate,152.))
            Block(S,CampGate,-.027,-4.238,1.09,{.24,2.071,2.18});
        Returns(B,CampGate,2.61,2);
    }

    static void Branch(FBuild& B,FFrame Mid,const FArt& Fixed,const FArt& Moving,bool Closed)
    {
        auto& S=B.S;
        // SG008 authored parked rails go through the post. Rotate the same
        // leaf about the intact hinge the opposite way towards the approach.
        // The closed (local -Y) and parked (-X) arcs stay west of that post.
        const FFrame Axis=Mid.Offset(-.17,2.41,1.);
        const FFrame Arm=Axis.Offset(0.,0.,0.,Closed ? -90.:-180.);
        if (B.Put(Fixed,Axis,205.))
            for (double Side:{-1.,1.})
                Block(S,Mid,0.,Side*2.42,.68,{.24,.24,1.38},ECountyLayer::Metal);
        if (!B.Put(Moving,Arm,224.))
        {
            S.Box(Arm.P(2.42,0.,0.),{4.88,.116,.313},{.29f,.056f,.034f},Arm.Yaw);
        }
        Block(S,Arm,2.42,0.,-.081,{4.88,.115,.471},ECountyLayer::Metal);
        Block(S,Arm,2.42,0.,.267,{1.34,.107,.483},ECountyLayer::Metal);
        if (Closed)
        {
            TGuardValue<ECountyLayer> Steel(S.Layer,ECountyLayer::Metal);
            S.Box(Arm.P(2.42,0.,.255),{1.35,.132,.505},{.229f,.024f,.016f},Arm.Yaw);
            for (double Side:{-1.,1.})
                S.Text(Arm.P(2.42,Side*.073,.255),Arm.Yaw+Side*90.,.234,TEXT("CLOSED"),{.92f,.82f,.63f},1.21);
        }
    }

    static void Mile(FBuild& B,bool Closed)
    {
        auto& S=B.S;
        Branch(B,B.Grounded(5812.5594,3505.2893,267.302,-100.967),NorthPosts,NorthArm,Closed);
        Branch(B,B.Grounded(5817.2471,3546.9533,266.713,-270.955),SouthPosts,SouthArm,Closed);
        const FFrame Bus=B.Grounded(5760.,3692.,264.7428);
        if (B.Put(Camp,Bus,340.))
        {
            Block(S,Bus,0.,0.,1.42,{7.85,4.43,2.84});
            for (double Side:{-1.,1.})
            {
                Block(S,Bus,Side*9.174,0.,1.654,{10.63,2.39,2.64},ECountyLayer::Metal);
                for (double End:{-1.,1.})
                    Block(S,Bus,Side*3.44,End*2.784,1.704,{.165,.165,3.41});
            }
        }
        // Retire only the Lost Mile stand, including its four solid steps.
        if (FParse::Param(FCommandLine::Get(),TEXT("Valley02"))) return;
        const FFrame Empty=B.Grounded(5805.,3875.5927,264.6957,-180.);
        if (B.Put(M8Seats,Empty,255.))
            for (int32 R=0;R<4;++R)
            {
                const double H=.485+R*.294;
                Block(S,Empty,0.,-R*.934,H*.5,{9.99,.923,H});
            }
    }

    // Both lower woods anchors retain their authored offsets. Fit individual
    // feet to the real downhill apron without adding a new access path.
    static void Lower(FBuild& B)
    {
        auto& S=B.S;
        const FFrame Blind{{4463.69,5209.88,B.Z(4463.69,5214.88,267.02)},0.};
        if (B.Put(BlueRung,Blind,235.))
        {
            TGuardValue<ECountyLayer> Wood(S.Layer,ECountyLayer::Wood);
            for (double X:{-.768,.768})
                for (double Y:{4.232,5.768})
                {
                    const FVector Base=Blind.P(X,Y,0.);
                    const double Below=FMath::Max(0.,Base.Z-B.Z(Base.X,Base.Y,Base.Z));
                    if (Below>.004)
                        S.Box(Base-FVector(0.,0.,Below*.5),{.146,.146,Below+.041},{.121f,.087f,.047f});
                    Block(S,Blind,X,Y,1.735-Below*.5,{.155,.155,3.5+Below});
                }
            Block(S,Blind,-.921,5.,1.375,{.146,.634,2.751});
            Block(S,Blind,0.,5.,2.384,{1.708,1.753,.895});
        }
        const FFrame Clock{{4538.3723,4921.8614,B.Z(4536.81,4921.8,266.98)},-180.};
        if (B.Put(ClockHouse,Clock,260.))
        {
            Block(S,Clock,1.664,0.,1.285,{3.39,3.82,2.574});
            TGuardValue<ECountyLayer> Footing(S.Layer,ECountyLayer::Concrete);
            S.Box(Clock.P(1.666,0.,-.15),{3.305,3.674,.34},{.124f,.111f,.089f},Clock.Yaw);
        }
    }

    static void Hollow(FBuild& B)
    {
        auto& S=B.S;
        const FFrame Roof=B.Grounded(6116.,2987.,252.0297,-24.);
        if (B.Put(LongRoof,Roof,490.))
        {
            // Shallow timber deck over the levelled footprint. Preserve the two
            // cross aisles and all fourteen concrete feet of the seven bents.
            TGuardValue<ECountyLayer> Wood(S.Layer,ECountyLayer::Wood);
            S.Box(Roof.P(0.,0.,-.089),{30.52,7.285,.188},{.157f,.102f,.071f},Roof.Yaw);
            double MaxFoot=0.;
            for (int32 I=-3;I<=3;++I)
                for (double Side:{-1.,1.})
                {
                    const FVector Base=Roof.P(5.*I,Side*3.88,0.);
                    const double Diff=Base.Z-B.Z(Base.X,Base.Y,Base.Z);
                    MaxFoot=FMath::Max(MaxFoot,FMath::Abs(Diff));
                    if (Diff>.003)
                    {
                        TGuardValue<ECountyLayer> Concrete(S.Layer,ECountyLayer::Concrete);
                        S.Box(Base-FVector(0,0,Diff*.5),{.47,.47,Diff+.03},{.22f,.201f,.174f},Roof.Yaw);
                    }
                    Block(S,Roof,5.*I,Side*3.88,1.729,{.214,.214,3.46});
                    Block(S,Roof,5.*I,Side*3.88,.12,{.473,.474,.244},ECountyLayer::Concrete);
                }
            for (int32 I=0;I<12;++I)
            {
                const double X=(I-5.5)*1.961+(I<4 ? -.96:I>7 ? .96:0.);
                Block(S,Roof,X,0.,.406,{1.93,1.806,.816});
            }
            UE_LOG(LogTemp,Display,TEXT("GapArt L3 feet=14 maxDelta=%.5fm"),MaxFoot);
        }
        const FFrame Shed=B.Grounded(6142.5534,2985.7257,251.5389);
        if (B.Put(Cookhouse,Shed,320.))
        {
            Block(S,Shed,1.986,0.,1.372,{3.97,3.354,2.741});
            Block(S,Shed,-.655,0.,.114,{1.442,1.359,.221});
        }
    }
    static void WorkYard(FBuild& B,bool Rig)
    {
        auto& S=B.S;
        const FFrame BayAt=B.Grounded(5995.,4243.9,261.3703,-90.);
        // The visual scale is 5 mm above the single grade contact. The UE
        // mesh's imported convexes stay disabled. Reuse the verified 19 sites.
        if (B.Put(Bay,BayAt.Offset(0.,0.,.005),390.))
        {
        Block(S,BayAt,0.0,8.9,1.27,{0.36,0.36,2.54});
        Block(S,BayAt,0.0,5.65,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,0.0,2.55,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,0.0,-2.55,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,0.0,-5.65,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,3.9,8.9,1.27,{0.36,0.36,2.54});
        Block(S,BayAt,3.9,5.65,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,3.9,2.55,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,3.9,-2.55,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,3.9,-5.65,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,7.8,8.9,1.27,{0.36,0.36,2.54});
        Block(S,BayAt,7.8,5.65,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,7.8,2.55,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,7.8,-2.55,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,7.8,-5.65,1.86,{0.36,0.36,3.72});
        Block(S,BayAt,7.85975,-0.0,2.987039,{0.2435,11.3,5.974077});
        Block(S,BayAt,3.9,-5.699,2.0675,{7.8,0.238,4.135});
        Block(S,BayAt,0.5635,2.921,0.6795,{0.206,0.328,1.359});
        Block(S,BayAt,1.632056,6.531887,1.115962,{3.284888,0.444226,2.231923});
        }
        B.Put(YardTools,B.Grounded(6004.,4255.,261.37),105.,false);
        if (Rig)
        {
            // One stationary QA assembly within H13. Restore the original
            // hitch and payload pivots. Keep H12, H23, H24 and H25 clear.
            const FFrame Tow=B.Grounded(5995.,4271.,261.38);
            if (B.Put(Pickup,Tow,260.))
                Block(S,Tow,-.729,0.,.92,{5.68,2.09,1.8},ECountyLayer::Metal);
            if (B.Put(Trailer,Tow.Offset(2.105,0.,.472),260.))
                Block(S,Tow,4.347,0.,.41,{2.92,2.06,.76},ECountyLayer::Metal);
            if (B.Put(Tracker,Tow.Offset(2.862,2.482),140.))
                Block(S,Tow,2.862,2.482,.60,{2.06,.68,1.2},ECountyLayer::Metal);
            if (B.Put(Tank,Tow.Offset(-.711,2.737),140.))
                Block(S,Tow,-.711,2.737,.8,{2.402,1.21,1.6},ECountyLayer::Metal);
        }
    }

    static void Tuesday(FBuild& B,bool ClosedHatch)
    {
        auto& S=B.S;
        const FFrame Window=B.Grounded(5871.326,4182.,261.435);
        const FFrame Scorer=B.Grounded(5919.652,4226.,261.412);
        if (B.Put(Kitchen,Window,515.))
        {
            Block(S,Window,8.035,0.,1.67,{9.93,7.25,3.36});
            Block(S,Window,.252,0.,1.411,{.156,7.165,2.82});
            for (double End:{-1.,1.})
                Block(S,Window,1.677,End*3.54,1.42,{2.833,.144,2.86});
            B.Put(ClosedHatch ? Shutter:Hatch,Window,213.);
            if (!ClosedHatch)
                B.Put(PorchProps,Window.Offset(3.09955,.529,1.199,90.),78.,false);
        }
        if (B.Put(Board,Scorer,355.))
        {
            Block(S,Scorer,0.,0.,1.204,{3.704,5.038,2.476});
            Block(S,Scorer,2.819,-1.766,.61,{1.956,1.21,1.241});
        }
        const FFrame Seat=B.Grounded(5882.,4229.03,262.533);
        if (B.Put(H9Seats,Seat,578.))
        {
            for (int32 R=0;R<9;++R)
            {
                const double H=.485+R*.294;
                Block(S,Seat,0.,-R*.934,H*.5,{54.93,.921,H});
            }
            for (int32 I=0;I<12;++I)
            {
                const double X=FMath::Clamp(-27.5+I*5.,-27.398,27.398);
                for (double Y:{.92,-8.98})
                    Block(S,Seat,X,Y,2.58,{.167,.167,5.165});
            }
        }
        const FFrame Wash=B.Grounded(5934.129,4204.,261.407);
        if (B.Put(Facilities,Wash,285.))
        {
            Block(S,Wash,0.,0.,1.238,{11.2,5.303,2.47},ECountyLayer::Concrete);
            for (double Side:{-1.,1.})
                Block(S,Wash,-6.585,Side*2.317,1.,{.144,1.917,2.037});
        }

        // H5 angled bay markers on grade, stopping short of both H15 and
        // the H21 throat. No raised parking blocks in the recovery strips.
        {
            TGuardValue<ECountyLayer> Paint(S.Layer,ECountyLayer::Concrete);
            for (int32 I=0;I<=10;++I)
            {
                if (I==7) continue;
                const double X=5814.+I*2.20;
                const FVector A=B.Grounded(X,4197.57,261.42).At;
                const FVector C=B.Grounded(X+1.02,4195.53,261.42).At;
                S.Beam(A+FVector(0,0,.012),C+FVector(0,0,.012),.071,.007,{.438f,.38f,.245f});
            }
        }
        B.Put(BootSteel,B.Grounded(5837.75,4196.96,261.48),61.,false);
        UE_LOG(LogTemp,Display,TEXT("GapArt H7 to H10 deltaM=%s shutter=%d"),
               *(Scorer.At-Window.At).ToString(),int32(ClosedHatch));
    }

    static void Fittings(FBuild& B,bool LightTest)
    {
        auto& S=B.S;
        // Keep the northeast kitchen sight fan empty. Blank spare on the
        // workshop side of the hut. SG005 already contains the stored 27.
        const FFrame Spare=B.Grounded(5922.66,4228.72,261.42,-180.);
        if (B.Put(SpareBlank,Spare,132.))
            Block(S,Spare,0.,0.,1.08,{.14,.14,2.18});
        const FFrame Speaker=B.Grounded(5853.41,4229.46,262.53,-90.);
        if (B.Put(Horn,Speaker,228.))
            Block(S,Speaker,0.,0.,1.57,{.151,.151,3.21});
        for (int32 I=0;I<4;++I)
        {
            const FFrame Light=I<2 ? B.Grounded(I==0 ? 5851.:5913.,4239.15,262.,-90.) :
                B.Grounded(I==2 ? 5851.:5913.,4350.61,261.45,90.);
            if (!B.Put(Bank,Light,566.)) continue;
            Block(S,Light,0.,0.,4.905,{.315,.315,9.87},ECountyLayer::Metal);
            if (LightTest && I==0 && CountyFixtures::Enabled())
            {
                CountyFixtures::FCircuit Test(S,{5.8f,4.77f,3.13f},.08f);
                for (double H:{8.533,9.668})
                    for (int32 L=-2;L<=2;++L)
                        Test.Panel(Light.P(-.686,L*.762,H-.234),{.062,.372,.364},Light.Yaw);
            }
        }
    }

    static void Place(FFlintScene& S)
    {
        const TCHAR* Args=FCommandLine::Get();
        if (!FApp::IsGame() || GIsEditor || !FParse::Param(Args,TEXT("Expansion03")) ||
            !FParse::Param(Args,TEXT("GapCombined"))) return;
        const bool Survey=FParse::Param(Args,TEXT("CountyTest"));
        const bool Close=Survey && FParse::Param(Args,TEXT("GapClosed"));
        const bool Rig=Survey && FParse::Param(Args,TEXT("GapRig"));
        const bool Shut=Survey && FParse::Param(Args,TEXT("GapShutHatch"));
        const bool Lights=Survey && FParse::Param(Args,TEXT("GapBank"));
        FBuild B(S);
        Tuesday(B,Shut);
        CircuitFence(B);
        WorkYard(B,Rig);
        Fittings(B,Lights);
        StaffGates(B);
        Mile(B,Close);
        Hollow(B);
        Lower(B);
        S.Owner().Tags.AddUnique(TEXT("GapArt"));
        UE_LOG(LogTemp,Display,TEXT("GapArt complete assets=%d mounted=%d panels=%d missing=%d heightMiss=%d closed=%d rig=%d shut=%d bank=%d"),
               B.Loaded.Num(),B.NumMounted,B.NumPanels,B.Missing,B.HeightMiss,int32(Close),int32(Rig),int32(Shut),int32(Lights));
    }
}
