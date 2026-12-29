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

    // CountyRoads::Arrow adapted to the smaller rural panels. Separate geometry
    // keeps the arrow readable with the project text font at every distance.
    static void Arrow(const MapCPlaces::FSite& B,FVector At,TCHAR Direction,FLinearColor Ink)
    {
        const FVector Along=Direction=='S' ? FVector::UpVector : (Direction=='R' ? B.R : -B.R);
        const FVector Across=FVector::CrossProduct(B.T,Along);
        B.S.Quad(At-.188*Along-.035*Across,At+.035*Along-.035*Across,
            At+.035*Along+.035*Across,At-.188*Along+.035*Across,Ink);
        B.S.Tri(At-.124*Across,At+.19*Along,At+.124*Across,Ink);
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

    static void Build(FFlintScene& S)
    {
        SightCells.Reset();
        if (!Saddle::Layer()) return;
        Reflectors(&S.Owner());
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("RoadsSigns.txt"))) || !Rows.Num())
        {
            UE_LOG(LogTemp,Error,TEXT("Roads01 missing signs"));
            return;
        }
        const FLinearColor Ink(.98f,.98f,.91f),Green(.008f,.135f,.077f),Steel(.31f,.34f,.35f);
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
            const double Base=Blade ? 1.92:1.57,Height=Count*Pitch+.065,Center=Base+Height*.5;
            const int32 Posts=W<2.4 ? 1:2;
            // Follow the actual ground independently at each end on sloping banks.
            for (int32 I=0;I<Posts;++I)
            {
                const double Y=Posts==1 ? 0.:(I==0 ? -.31:.31)*W;
                const FVector Leg=B.At(.087,Y,0.);
                const double Foot=FireTower::Data().Query(Leg.X,Leg.Y,Ground) ? Ground.Z-P.Z-.15:-.42;
                const double Top=Base+Height-.055;
                B.Box(.087,Y,(Top+Foot)*.5,{.075,.075,Top-Foot},Steel,ECountyLayer::Metal);
            }
            B.Box(.023,0.,Center,{.041,W,Height},Steel,ECountyLayer::Metal);
            TGuardValue<bool> Sheet(S.Impl.bSignSheet,true);
            B.Box(-.009,0.,Center,{.023,W,Height},Ink);
            B.Box(-.03,0.,Center,{.021,W-.053,Height-.053},Green);
            for (int32 I=1;I<=Count;++I)
            {
                const double Z=Base+(Count-I+.5)*Pitch+.0325;
                const TCHAR Direction=Parts[I][0];
                const double Side=Blade ? 0.:(Direction=='R' ? 1.:-1.);
                if (I>1) B.Box(-.05,0.,Z+Pitch*.5,{.012,W-.14,.015},Ink);
                if (Side!=0.) Arrow(B,B.At(-.062,Side*(W*.5-.334),Z),Direction,Ink);
                const double LetterHeight=FMath::Min(Pitch*.79,Font*1.45);
                S.Text(B.At(-.069,-Side*.259,Z),(-T).Rotation().Yaw,LetterHeight,
                    Parts[I].Mid(1),Ink,W-(Blade ? .16:.8));
                ++Labels;
            }
            ++Built;
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 signs=%d expected=%d labels=%d"),Built,Rows.Num(),Labels);
        if (Built!=Rows.Num()) UE_LOG(LogTemp,Error,TEXT("Roads01 incomplete sign coverage"));
    }
}
