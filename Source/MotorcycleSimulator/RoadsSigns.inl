// Included in FlintScene after MapCPlaces. Coordinates and sizes in ESU metres.
// Only the active Roads 01 bake contributes to this index, rebuilt before woods.
namespace RoadsSigns
{
    struct FSight
    {
        FVector2D Eye, Sight;
        double Width;
    };
    static TMap<FIntPoint,TArray<FSight>> SightCells;
    static int32 Cell(double Value) { return FMath::FloorToInt(Value/32.); }

    bool Obstructs(double X,double Y,double Radius)
    {
        const auto* Views=SightCells.Find(FIntPoint(Cell(X),Cell(Y)));
        if (!Views) return false;
        for (const FSight& V:*Views)
        {
            const FVector2D Delta=FVector2D(X,Y)-V.Eye;
            const double Alpha=FMath::Clamp(FVector2D::DotProduct(Delta,V.Sight)/V.Sight.SizeSquared(),0.,1.);
            const double Gap=Alpha*V.Width+.12+FMath::Clamp(Radius,0.,1.4);
            if ((Delta-V.Sight*Alpha).SizeSquared()<Gap*Gap) return true;
        }
        return false;
    }

    static void ClearSight(FVector2D Eye,FVector2D Panel,double Half)
    {
        const double Margin=Half+1.6;
        for (int32 I=Cell(FMath::Min(Eye.X,Panel.X)-Margin);I<=Cell(FMath::Max(Eye.X,Panel.X)+Margin);++I)
            for (int32 J=Cell(FMath::Min(Eye.Y,Panel.Y)-Margin);J<=Cell(FMath::Max(Eye.Y,Panel.Y)+Margin);++J)
                SightCells.FindOrAdd(FIntPoint(I,J)).Add(FSight{Eye,Panel-Eye,Half});
    }

    // One matte sheet per destination. Make the keyline and face from adjacent
    // triangles so the border cannot z-fight with the face at shallow angles.
    static void Guide(const MapCPlaces::FSite& B,double Z,double W,double H,FLinearColor Green,FLinearColor Ink)
    {
        constexpr double Radius=.073;
        const FVector Face=B.At(-.022,0,Z);
        auto Rim=[&](int32 I,double Inset)
        {
            const int32 Quadrant=(I%20)/5;
            const double Angle=(Quadrant+(I%5)*.25)*UE_DOUBLE_PI*.5;
            const double Y=(Quadrant==0 || Quadrant==3 ? 1.:-1.)*(W*.5-Radius);
            const double V=(Quadrant<2 ? 1.:-1.)*(H*.5-Radius);
            return Face+B.R*(Y+FMath::Cos(Angle)*(Radius-Inset))+
                FVector::UpVector*(V+FMath::Sin(Angle)*(Radius-Inset));
        };
        const FVector Rear=.012*B.T;
        const FLinearColor Zinc(.32f,.34f,.35f);
        for (int32 I=0;I<20;++I)
        {
            const auto A=Rim(I,0),C=Rim(I+1,0);
            B.S.Tri(Face+Rear,A+Rear,C+Rear,Zinc);
            B.S.Quad(A,C,C+Rear,A+Rear,Zinc);
        }
        TGuardValue<bool> Sheet(B.S.Impl.bSignSheet,true);
        for (int32 I=0;I<20;++I)
        {
            const auto A=Rim(I,.012),C=Rim(I+1,.012);
            const auto L=Rim(I,.033),R=Rim(I+1,.033);
            B.S.Quad(Rim(I+1,0),Rim(I,0),A,C,Green);
            B.S.Quad(C,A,L,R,Ink);
            B.S.Tri(Face,R,L,Green);
        }
    }

    // A folded galvanized channel, with dark punched slots and turned lips.
    // The same procedural section handles all small holes, no actor per detail.
    static void Channel(const MapCPlaces::FSite& B,double Y,double Foot,double Top)
    {
        const auto Steel=ECountyLayer::Metal;
        const double Mid=(Foot+Top)*.5,H=Top-Foot;
        B.Box(.013,Y,Mid,{.008,.055,H},{.21f,.235f,.246f},Steel);
        for (double Side:{-1.,1.})
        {
            B.Box(.032,Y+Side*.028,Mid,{.043,.006,H},{.33f,.36f,.37f},Steel);
            B.Box(.054,Y+Side*.034,Mid,{.006,.016,H},{.41f,.43f,.44f},Steel);
        }
        for (double Z=Top-.08;Z>Foot+.12;Z-=.0635)
        {
            const FVector P=B.At(.006,Y,Z),U=FVector::UpVector*.010,R=B.R*.006;
            B.S.Quad(P-U-R,P+U-R,P+U+R,P-U+R,{.025f,.032f,.031f});
        }
    }

    static void Bolt(const MapCPlaces::FSite& B,double X,double Y,double Z)
    {
        const FVector At=B.At(X,Y,Z);
        for (int32 I=0;I<6;++I)
        {
            auto Corner=[&](int32 J)
            {
                const double T=J*UE_DOUBLE_PI/3.;
                return At+.014*(B.R*FMath::Cos(T)+FVector::UpVector*FMath::Sin(T));
            };
            B.S.Tri(At-.005*B.T,Corner(I+1),Corner(I),{.265f,.28f,.29f});
        }
    }

    static void Arrow(const MapCPlaces::FSite& B,FVector At,TCHAR Direction,FLinearColor Ink)
    {
        const FVector Along=Direction=='S' ? FVector::UpVector : (Direction=='R' ? B.R : -B.R);
        const FVector Across=FVector::CrossProduct(B.T,Along);
        auto P=[&](double A,double C){return At+A*Along+C*Across;};
        B.S.Quad(P(-.18,.033),P(.095,.033),P(.095,-.033),P(-.18,-.033),Ink);
        B.S.Quad(P(.095,0),P(.008,.12),P(.067,.12),P(.18,0),Ink);
        B.S.Quad(P(.095,0),P(.18,0),P(.067,-.12),P(.008,-.12),Ink);
    }

    // Simulate headlamp return only on sign sheeting. The normal beam has
    // a sharp vertical cutoff below the legends. Channel 1 is private to
    // the sign batches. No local pools, shadow maps, fog or pavement fill.
    static void Reflectors(AActor* Owner)
    {
        FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(Owner,
            [Owner,Beam=TWeakObjectPtr<USpotLightComponent>(),Return=TWeakObjectPtr<USpotLightComponent>()]
            (UWorld* World,ELevelTick,float) mutable
        {
            if (World!=Owner->GetWorld() || !World->GetFirstPlayerController()) return;
            const float Dusk=CountyClock::Darkness(World);
            APawn* Pawn=World->GetFirstPlayerController()->GetPawn();
            if (!Pawn || Dusk<=0.f)
            {
                if (Return.IsValid() && Return->IsVisible()) Return->SetVisibility(false);
                return;
            }
            if (!Beam.IsValid() || Beam->GetOwner()!=Pawn || !Return.IsValid())
            {
                if (Return.IsValid()) Return->DestroyComponent();
                Beam.Reset();
                TInlineComponentArray<USpotLightComponent*> Lights(Pawn);
                for (USpotLightComponent* Spot:Lights)
                    if (Spot->LightFunctionMaterial && (!Beam.IsValid() || Spot->AttenuationRadius<Beam->AttenuationRadius))
                        Beam=Spot;
                if (!Beam.IsValid()) return;
                auto* Light=NewObject<USpotLightComponent>(Owner);
                Light->SetupAttachment(Beam.Get());
                Light->SetMobility(EComponentMobility::Movable);
                Light->SetLightingChannels(false,true,false);
                Light->SetCastShadows(false);
                Light->SetVolumetricScatteringIntensity(0.f);
                Light->SetSpecularScale(0.f);
                Light->SetIntensityUnits(ELightUnits::Unitless);
                Light->SetUseInverseSquaredFalloff(false);
                Light->SetLightFalloffExponent(1.35f);
                Light->SetAttenuationRadius(8900.f);
                Light->SetInnerConeAngle(17.f);
                Light->SetOuterConeAngle(36.f);
                Light->SetLightColor({1.f,.955f,.875f});
                Light->SetIntensity(0.f);
                Light->RegisterComponent();
                Return=Light;
                UE_LOG(LogTemp,Display,TEXT("Roads01 sign return channel 1 paired with %s"),*Beam->GetName());
            }
            const bool Active=Beam->IsVisible() && Beam->Intensity>0.f;
            if (Return->IsVisible()!=Active) Return->SetVisibility(Active);
            Return->SetIntensity(Dusk*FMath::Min(.85f,Beam->Intensity*.38f));
        });
    }

    // Upright block capitals. Coordinates in millimetres on the face.
    // Keep the square ends on S/T/P while rounding the bowls and counters.
    static void StopLegend(const MapCPlaces::FSite& B,FLinearColor Ink)
    {
        using V=FVector2D;
        auto At=[&](V P){return B.At(-.017,P.X*.001,2.22+P.Y*.001);};
        auto Bar=[&](double X,double Y,double W,double H)
        {
            B.S.Quad(At({X,Y}),At({X,Y+H}),At({X+W,Y+H}),At({X+W,Y}),Ink);
        };
        // S, with a continuous tangent at each connection.
        auto Curve=[&](V A,V C,V D,V E)
        {
            V L=A,R=A;
            for (int32 I=0;I<=10;++I)
            {
                const double U=I*.1,F=1.-U;
                const V P=A*(F*F*F)+C*(3.*U*F*F)+D*(3.*F*U*U)+E*(U*U*U);
                const V Tangent=((C-A)*(F*F)+(D-C)*(2.*F*U)+(E-D)*(U*U)).GetSafeNormal();
                const V N=V(-Tangent.Y,Tangent.X)*20.;
                if (I) B.S.Quad(At(L),At(P+N),At(P-N),At(R),Ink);
                L=P+N;
                R=P-N;
            }
        };
        Curve({-227,70},{-227,140},{-347,146},{-347,64});
        Curve({-347,64},{-347,-14},{-223,24},{-223,-61});
        Curve({-223,-61},{-223,-146},{-352,-140},{-352,-63});
        Bar(-180,99,148,40);
        Bar(-126,-139,40,238);
        // O and the bowl of P.
        auto Arc=[&](V Center,double W,double H,int32 Count,double Start)
        {
            auto Point=[&](int32 I,double Inset)
            {
                const double A=Start+I*UE_DOUBLE_PI/20.;
                return At(Center+V((W-Inset)*FMath::Cos(A),(H-Inset)*FMath::Sin(A)));
            };
            for (int32 I=0;I<Count;++I)
                B.S.Quad(Point(I+1,0),Point(I,0),Point(I,40),Point(I+1,40),Ink);
        };
        Arc({82,0},87,143,40,0.);
        Bar(208,-139,40,278);
        Bar(248,99,44,40);
        Bar(248,-23,44,40);
        Arc({292,58},81,81,20,-UE_DOUBLE_PI*.5);
    }

    // The outer white edge follows a constant offset around the corner.
    // The white centre of YIELD is a separate, more tightly rounded triangle.
    static void ControlPlate(const MapCPlaces::FSite& B,bool GiveWay,bool Backed)
    {
        const FLinearColor Metal(.26f,.27f,.28f),White(.94f,.93f,.88f),Red(.355f,.0015f,.006f);
        const double Height=GiveWay ? 2.31:2.22;
        // Match each face independently. New districts may have no legacy back.
        const double Top=Height+(GiveWay ? .306:.403);
        if (!Backed) Channel(B,0,-.18,Top);
        B.S.Obstacle(B.At(Backed ? .1427 : .032,0.,Top*.5),FVector(.062,.082,Top),B.T.Rotation().Yaw,ECountyLayer::Metal);
        const int32 Corners=GiveWay ? 3:8,Steps=GiveWay ? 12:4,Sides=Corners*(Steps+1);
        const FVector Hub=B.At(-.012,0,Height),Rear=.010*B.T;
        auto Edge=[&](int32 I,int32 Ring)
        {
            const double Step=2.*UE_DOUBLE_PI/Corners;
            const double A=(GiveWay ? -.5:.125)*UE_DOUBLE_PI+(I/(Steps+1))*Step;
            const double Theta=A+Step*(double(I%(Steps+1))/Steps-.5);
            const double Radius=GiveWay ? (Ring==2 ? .038:Ring==1 ? .041:.063) : (Ring==0 ? .026:.010);
            const double Center=GiveWay ? (Ring==2 ? .241:.602) : (Ring==0 ? .467:.452);
            auto Unit=[&](double T){return B.R*FMath::Cos(T)+FVector::UpVector*FMath::Sin(T);};
            return Hub+Center*Unit(A)+Radius*Unit(Theta);
        };
        for (int32 I=0;I<Sides;++I)
        {
            const auto A=Edge(I,0),C=Edge(I+1,0);
            B.S.Tri(Hub+Rear,A+Rear,C+Rear,Metal);
            B.S.Quad(A,C,C+Rear,A+Rear,Metal);
        }
        TGuardValue<bool> Sheet(B.S.Impl.bSignSheet,true);
        for (int32 I=0;I<Sides;++I)
        {
            const auto A=Edge(I,1),C=Edge(I+1,1);
            B.S.Quad(Edge(I+1,0),Edge(I,0),A,C,White);
            if (GiveWay)
            {
                const auto L=Edge(I,2),R=Edge(I+1,2);
                B.S.Quad(C,A,L,R,Red);
                B.S.Tri(Hub,R,L,White);
            }
            else B.S.Tri(Hub,C,A,Red);
        }
        Bolt(B,-.015,0,Height+(GiveWay ? .268:.368));
        Bolt(B,-.015,0,Height-(GiveWay ? .478:.368));
        if (GiveWay)
            CountyRoads::Label(B.S,B.R,B.At(-.017,0,Height+.048),TEXT("YIELD"),.112,.313,Red);
        else StopLegend(B,White);
    }

    static void Controls(FFlintScene& S)
    {
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("RoadsControls.txt"))))
        {
            UE_LOG(LogTemp,Error,TEXT("Roads01 missing priority controls"));
            return;
        }
        TGuardValue<ECountyLayer> Material(S.Layer,ECountyLayer::Base);
        TGuardValue<bool> Shadows(S.bCastLandscapeShadows,false);
        int32 Stops=0,Yields=0,Triangles=0,Matched=0;
        TArray<FVector2D> Supports;
        TArray<FString> Registry;
        if (FParse::Param(FCommandLine::Get(),TEXT("Valley02")) &&
            FFileHelper::LoadFileToStringArray(Registry,*(Saddle::Directory()/TEXT("Valley.txt"))))
        {
            for (const FString& Row:Registry)
            {
                if (!Row.StartsWith(TEXT("place SIGN-8-"))) continue;
                TArray<FString> W;
                if (Row.ParseIntoArrayWS(W)==9 && W[2].Contains(TEXT("/FC_RD_008_")) &&
                    LoadObject<UStaticMesh>(nullptr,*W[2]))
                    Supports.Emplace(FCString::Atod(*W[3]),FCString::Atod(*W[4]));
            }
        }
        for (const FString& Row:Rows)
        {
            TArray<FString> F;
            const int32 Count=Row.ParseIntoArrayWS(F);
            auto V=[&](int32 J){return FCString::Atod(*F[J]);};
            if (Count==10 && F[0]==TEXT("P"))
            {
                auto Mark=[&](int32 K){return FVector(V(K),V(K+1),V(K+2)+.005);};
                S.Tri(Mark(1),Mark(4),Mark(7),FLinearColor(.78f,.764f,.683f));
                ++Triangles;
                continue;
            }
            FireTowerData::Hit Ground;
            if (Count!=7 || (F[0]!=TEXT("STOP") && F[0]!=TEXT("YIELD")) ||
                !FireTower::Data().Query(V(1),V(2),Ground))
            {
                UE_LOG(LogTemp,Error,TEXT("Roads01 invalid or unsupported traffic control"));
                continue;
            }
            const bool GiveWay=F[0]==TEXT("YIELD");
            const FVector P(V(1),V(2),Ground.Z),T(V(3),V(4),0.);
            ClearSight({V(5),V(6)},{P.X,P.Y},.65);
            S.Reserve(P,1.);
            const int32 Index=GiveWay ? INDEX_NONE : Supports.IndexOfByPredicate([&](const FVector2D& Q)
            {
                return FVector2D::DistSquared(Q,FVector2D(P.X+.1427*T.X,P.Y+.1427*T.Y))<.01;
            });
            const bool Backed=Index!=INDEX_NONE;
            if (Backed) { ++Matched; Supports.RemoveAtSwap(Index); }
            ControlPlate({S,P,T,FVector(-T.Y,T.X,0.)},GiveWay,Backed);
            if (GiveWay) ++Yields;
            else ++Stops;
        }
        UE_LOG(LogTemp,Display,TEXT("Control supports registered=%d channels=%d unpaired=%d"),Matched,Stops+Yields-Matched,Supports.Num());
        UE_LOG(LogTemp,Display,TEXT("Roads01 controls stop=%d yield=%d paint=%d"),Stops,Yields,Triangles);
    }

    static void Build(FFlintScene& S)
    {
        SightCells.Reset();
        if (!Saddle::Layer()) return;
        Reflectors(&S.Owner());
        Controls(S);
        // W16 has a full clear shoulder. Mark the outside of the skew box
        // at the road limits and keep the ditch and outlets unobstructed.
        if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
        {
            const auto* Route=Saddle::ByRoad(75);
            if (Route && Route->bFourLane)
            for (double Station:{1435.,1452.})
            {
                const auto Axis=FireTower::Data().At(Route->Begin+Station);
                for (double Side:{-9.35,9.35})
                {
                    const double X=Axis.X-Side*Axis.TY,Y=Axis.Y+Side*Axis.TX;
                    FireTowerData::Hit BaseHit;
                    if (!FireTower::Data().Query(X,Y,BaseHit)) continue;
                    const double Azimuth=FVector(Axis.TX,Axis.TY,0.).Rotation().Yaw;
                    S.Box({X,Y,BaseHit.Z+.42},{.085,.12,1.28},{.69f,.69f,.62f},Azimuth,true,ECountyLayer::Wood);
                    S.Box({X,Y,BaseHit.Z+.901},{.089,.127,.212},{.03f,.03f,.026f},Azimuth);
                    S.Box({X,Y,BaseHit.Z+.922},{.098,.085,.074},{.94f,.86f,.61f},Azimuth);
                    UE_LOG(LogTemp,Display,TEXT("W16 marker %.2f %.2f %.4f %.4f %.4f"),Station,Side,X,Y,BaseHit.Z);
                }
            }
        }
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")) ? TEXT("HR/Blades.txt") : TEXT("RoadsSigns.txt")))) || !Rows.Num())
        {
            UE_LOG(LogTemp,Error,TEXT("Roads01 missing signs"));
            return;
        }
        const FLinearColor Ink(.98f,.98f,.91f),Green(.005f,.119f,.067f);
        int32 Built=0,Labels=0;
        for (const FString& Row:Rows)
        {
            TArray<FString> Parts,Fields;
            if (Row.ParseIntoArray(Parts,TEXT("|"),false)<2 || Parts.Num()>4 || Parts[0].ParseIntoArrayWS(Fields)!=9)
                continue;
            auto N=[&](int32 K){ return FCString::Atod(*Fields[K]); };
            FVector P(N(0),N(1),N(2));
            const FVector T=FVector(N(3),N(4),0.).GetSafeNormal();
            const FVector2D Eye(N(7),N(8)),Panel(P.X,P.Y);
            const double W=N(5),Font=N(6);
            const int32 Count=Parts.Num()-1;
            bool Valid=!P.ContainsNaN() && !T.ContainsNaN() && !T.IsNearlyZero() && !Eye.ContainsNaN() &&
                (Panel-Eye).SizeSquared()>100. && (Panel-Eye).SizeSquared()<2500. &&
                W>=1.8 && W<=4.4 && Font>.12 && Font<=.4;
            for (int32 I=1;I<=Count;++I)
                Valid=Valid && Parts[I].Len()>1 && Parts[I].Len()<=48 &&
                    (Parts[I][0]=='L' || Parts[I][0]=='S' || Parts[I][0]=='R' || Parts[I][0]=='N');
            FireTowerData::Hit Ground;
            if (!Valid || !FireTower::Data().Query(P.X,P.Y,Ground)) continue;
            P.Z=Ground.Z;
            ClearSight(Eye,Panel,W*.5);
            S.Reserve(P,W*.5+.2);
            const MapCPlaces::FSite B{S,P,T,FVector::CrossProduct(FVector::UpVector,T)};
            const bool Blade=Parts[1][0]=='N';
            const double Pitch=Blade ? .39:.525;
            const double Base=Blade ? 1.92:1.57,Height=Count*Pitch+.065;
            const int32 Posts=W<2.4 ? 1:2;
            // Follow the actual ground independently at each end on sloping banks.
            const bool Paired=FParse::Param(FCommandLine::Get(),TEXT("Valley02")) &&
                Count==2 && !Blade && W>=2.8 && W<=3.19;
            for (int32 I=0;!Paired && I<Posts;++I)
            {
                const double Y=Posts==1 ? 0.:(I==0 ? -.31:.31)*W;
                const FVector Leg=B.At(.013,Y,0.);
                const double Foot=FireTower::Data().Query(Leg.X,Leg.Y,Ground) ? Ground.Z-P.Z-.15:-.42;
                const double Top=Base+Height-.055;
                Channel(B,Y,Foot,Top);
            }
            for (int32 I=1;I<=Count;++I)
            {
                const double Z=Base+(Count-I+.5)*Pitch+.0325;
                const TCHAR Direction=Parts[I][0];
                const double Side=Blade ? 0.:(Direction=='R' ? 1.:-1.);
                B.Box(0,0,Z,{.019,W-.19,.058},{.32f,.34f,.34f},ECountyLayer::Metal);
                Guide(B,Z,W,Blade ? .42:Pitch-.018,Green,Ink);
                TGuardValue<bool> Sheet(S.Impl.bSignSheet,true);
                for (int32 J=0;J<Posts;++J)
                {
                    const double Y=Posts==1 ? 0.:(J==0 ? -.31:.31)*W;
                    for (double Offset:{-1.,1.}) Bolt(B,-.025,Y,Z+Offset*(Blade ? .155:.195));
                }
                if (Side!=0.) Arrow(B,B.At(-.029,Side*(W*.5-.334),Z),Direction,Ink);
                const double LetterHeight=FMath::Min(Pitch*.79,Font*1.45);
                S.Text(B.At(-.031,-Side*.259,Z),(-T).Rotation().Yaw,LetterHeight,
                    Parts[I].Mid(1),Ink,W-(Blade ? .16:.8));
                if (Blade && ((Parts[I]==TEXT("NTerrace Rd") && FParse::Param(FCommandLine::Get(),TEXT("TerraceMilk"))) ||
                    (FParse::Param(FCommandLine::Get(),TEXT("WestBank01")) && Count==1 && P.X<-7800.)))
                {
                    // A single road-name blade, readable in both directions.
                    // Rivet a return face to the back of the same steel channel.
                    const MapCPlaces::FSite Back{S,B.At(.061,0.,0.),-T,-B.R};
                    Guide(Back,Z,W,.42,Green,Ink);
                    for (double D:{-.155,.155}) Bolt(Back,-.025,0.,Z+D);
                    S.Text(Back.At(-.031,0.,Z),T.Rotation().Yaw,LetterHeight,Parts[I].Mid(1),Ink,W-.16);
                }
                ++Labels;
            }
            ++Built;
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 signs=%d expected=%d labels=%d"),Built,Rows.Num(),Labels);
        if (Built!=Rows.Num()) UE_LOG(LogTemp,Error,TEXT("Roads01 incomplete sign coverage"));
    }
}
