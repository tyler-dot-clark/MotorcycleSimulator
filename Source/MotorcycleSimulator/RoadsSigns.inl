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

    // Reflective regulatory plates. The dark galvanized reverse has no legend.
    static void ControlPlate(const MapCPlaces::FSite& B,bool GiveWay)
    {
        const FLinearColor Metal(.26f,.27f,.28f),White(.94f,.93f,.88f),Red(.413f,.0025f,.005f);
        Channel(B,0,-.18,2.38);
        const int32 Corners=GiveWay ? 3:8,Sides=Corners*5;
        const FVector Hub=B.At(-.012,0,2.22),Rear=.010*B.T;
        // Octagon measured across flats. The yield triangle points down.
        auto Edge=[&](int32 I,double Scale)
        {
            // Fillet the cut aluminium corners. Use the same curve at each
            // inset to keep adjacent borders joined at every distance.
            auto Vertex=[&](int32 J)
            {
                const double A=(GiveWay ? -.5:.125)*UE_DOUBLE_PI+J*(2.*UE_DOUBLE_PI/Corners);
                return (GiveWay ? .702:.495)*Scale*(B.R*FMath::Cos(A)+FVector::UpVector*FMath::Sin(A));
            };
            const int32 K=(I%Sides)/5;
            const double U=(I%5)*.25,Trim=GiveWay ? .085:.050;
            const FVector V=Vertex(K);
            return Hub+V+Trim*(FMath::Square(1.-U)*(Vertex(K-1)-V)+U*U*(Vertex(K+1)-V));
        };
        for (int32 I=0;I<Sides;++I)
        {
            const auto A=Edge(I,1.),C=Edge(I+1,1.);
            B.S.Tri(Hub+Rear,A+Rear,C+Rear,Metal);
            B.S.Quad(A,C,C+Rear,A+Rear,Metal);
        }
        TGuardValue<bool> Sheet(B.S.Impl.bSignSheet,true);
        for (int32 I=0;I<Sides;++I)
        {
            const double Inner=GiveWay ? .688:.964;
            const auto A=Edge(I,Inner),C=Edge(I+1,Inner);
            B.S.Quad(Edge(I+1,1.),Edge(I,1.),A,C,Red);
            if (GiveWay) B.S.Tri(Hub,C,A,White);
            else
            {
                const auto L=Edge(I,.901),R=Edge(I+1,.901);
                B.S.Quad(C,A,L,R,White);
                B.S.Tri(Hub,R,L,Red);
            }
        }
        Bolt(B,-.015,0,GiveWay ? 2.482:2.534);
        Bolt(B,-.015,0,GiveWay ? 1.933:1.906);
        CountyRoads::Label(B.S,B.R,B.At(-.017,0,GiveWay ? 2.322:2.22),
            GiveWay ? TEXT("YIELD"):TEXT("STOP"),GiveWay ? .132:.242,GiveWay ? .478:.681,GiveWay ? Red:White);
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
        int32 Stops=0,Yields=0,Triangles=0;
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
            ControlPlate({S,P,T,FVector(-T.Y,T.X,0.)},GiveWay);
            if (GiveWay) ++Yields;
            else ++Stops;
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 controls stop=%d yield=%d paint=%d"),Stops,Yields,Triangles);
    }

    static void Build(FFlintScene& S)
    {
        SightCells.Reset();
        if (!Saddle::Layer()) return;
        Reflectors(&S.Owner());
        Controls(S);
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("RoadsSigns.txt"))) || !Rows.Num())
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
            for (int32 I=0;I<Posts;++I)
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
                ++Labels;
            }
            ++Built;
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 signs=%d expected=%d labels=%d"),Built,Rows.Num(),Labels);
        if (Built!=Rows.Num()) UE_LOG(LogTemp,Error,TEXT("Roads01 incomplete sign coverage"));
    }
}
