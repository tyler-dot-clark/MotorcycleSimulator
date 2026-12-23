// Isolated Development tests. This code never runs on the rider's shortcut.
const bool bNightAudit=FParse::Param(FCommandLine::Get(),TEXT("SaddleNight")) &&
    FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
int32 NightShots=0;
void NightImage(AMotorcyclePawn& Bike,UBikeVisuals& Rig,double S,int32 Sign,int32 Mode)
{
    auto* PC=Bike.GetWorld()->GetFirstPlayerController();
    PC->PlayerCameraManager->UpdateCamera(0.f);
    const auto& V=PC->PlayerCameraManager->GetCameraCacheView();
    auto* Low=Rig.LowBeam.Get();
    auto* High=Rig.HighBeam.Get();
    const auto K=FireTower::Data().At(S);
    const FVector Eye=V.Location*.01,Source=Low->GetComponentLocation()*.01;
    const auto Axis=Low->GetComponentRotation();
    const auto Look=V.Rotation;
    const auto File=FString::Printf(TEXT("Night_%04d_%d"),NightShots++,Mode);
    Check(!FScreenshotRequest::IsScreenshotRequested() && PC->GetViewTarget()==&Bike,TEXT("night view"),S);
    Check(Low->IsVisible()==(Mode!=0) && High->IsVisible()==(Mode>=2) &&
        Axis.Equals(High->GetComponentRotation(),.001) && Axis.Equals(Rig.Steering->GetComponentRotation(),.001) &&
        Low->GetComponentLocation().Equals(High->GetComponentLocation(),.001),TEXT("night beam mount"),S);
    UE_LOG(LogTemp,Display,TEXT("Night image %s s=%.4f dir=%d mode=%d eye=%.5f,%.5f,%.5f look=%.5f,%.5f,%.5f,%.3f lamp=%.5f,%.5f,%.5f axis=%.5f,%.5f,%.5f actor=%.3f body=%.3f fork=%.3f grade=%.4f low=%d high=%d cone=%.1f,%.1f channel=%d speed=%.3f hour=%.4f frame=%llu"),
        *File,S,Sign,Mode,Eye.X,Eye.Y,Eye.Z,Look.Pitch,Look.Yaw,Look.Roll,V.FOV,Source.X,Source.Y,Source.Z,
        Axis.Pitch,Axis.Yaw,Axis.Roll,Bike.GetActorRotation().Pitch,Rig.GetComponentRotation().Pitch,
        Rig.Steering->GetComponentRotation().Pitch,Sign*(FireTower::Data().At(S+1.).Z-K.Z),int32(Low->IsVisible()),int32(High->IsVisible()),
        Low->OuterConeAngle,High->OuterConeAngle,int32(Low->LightingChannels.bChannel0),
        Bike.TestRide().GetSignedSpeedKmh()/3.6,CountyClock::Hour(Bike.GetWorld()),GFrameCounter);
    FScreenshotRequest::RequestScreenshot(File,false,false);
}

void NightAudit(AMotorcyclePawn& Bike)
{
    if (Frame<60) return;
    const auto Args=FCommandLine::Get();
    auto* Rig=Bike.FindComponentByClass<UBikeVisuals>();
    const auto& Setup=CountyGraphics::Current();
    if (!Rig || !Rig->HighBeam || Frame>20000 || Failures)
    {
        Check(false,TEXT("night test aborted")); Finish(); return;
    }
    if (FParse::Param(Args,TEXT("NightDrive")))
    {
        if (Saddle::IsNetwork()) { Check(false,TEXT("NightDrive requires R07")); Finish(); return; }
        NightDrive(Bike,*Rig); return;
    }
    constexpr double Stops[]={4505.,4830.,3194.,2400.,4600.,4520.,4554.,4900.};
    constexpr double Block[]={323.54,155.,455.,625.,940.,2060.};
    constexpr int32 Order[]={2,1,0,3,4,5};
    const bool Details=FParse::Param(Args,TEXT("NightDetails"));
    const bool Sunset=FParse::Param(Args,TEXT("NightCycle"));
    const bool Idle=FParse::Param(Args,TEXT("NightIdle"));
    const int32 Count=Sunset ? 1 : Details ? 6:3;
    if (Frame==60)
    {
        Bike.SetActorTickEnabled(false);
        if (Sunset) Check(Setup.Cycle!=0,TEXT("night cycle active"));
        else Check(Setup.Light==3 && !Setup.Cycle && FMath::Abs(CountyClock::Hour(Bike.GetWorld())-22.)<.001,TEXT("fixed night"));
        if (Details)
        {
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationOverviewTargets"))->Set(
                TEXT("BaseColor,WorldNormal,PreTonemapHDRColor,SceneDepth"),ECVF_SetByConsole);
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.BufferVisualizationDumpFrames"))->Set(1,ECVF_SetByConsole);
        }
    }
    const int32 Index=NightShots/Count;
    if (Index>=(Sunset ? 5 : (Details || Idle) ? 2:Saddle::IsNetwork() ? UE_ARRAY_COUNT(Block):UE_ARRAY_COUNT(Stops)))
    {
        if (!FScreenshotRequest::IsScreenshotRequested())
        {
            UE_LOG(LogTemp,Display,TEXT("Night complete shots=%d"),NightShots);
            Finish();
        }
        return;
    }
    const bool Inbound=Saddle::IsPilot() && Index>=3 && FParse::Param(FCommandLine::Get(),TEXT("FarmNightReturn"));
    constexpr double HymnalStops[]={340.,820.,240.,720.,900.,1100.};
    const double S=Saddle::IsHymnal() ? (Saddle::ByRoad(3) ? HymnalStops[Index] : 100.+Index*67.) : Inbound ? Saddle::ByRoad(202)->Begin+(Index==3 ? 128. : Index==4 ? 317. : 541.)
        : Saddle::IsPilot() && Index>=3 ? Saddle::ByRoad(202)->Begin+(Index==3 ? 24. : Index==4 ? 213. : FParse::Param(Args,TEXT("FarmNightNearby")) ? 455. : 483.)
        : Saddle::IsNetwork() ? Block[Index] : Stops[Sunset ? 0:Index];
    const int32 Sign=Saddle::IsNetwork() ? (Index<2 || Inbound ? -1:1) : !Sunset && Index==4 ? -1:1;
    const int32 Mode=Order[NightShots%Count];
    if (Wait==0)
    {
        if (!(NightShots%Count))
        {
            FTransform Pose;
            if (!FireTower::Spawn(S,Sign,Pose)) { Check(false,TEXT("night spawn"),S); Finish(); return; }
            if (Sunset) CountyClock::Seek(Bike.GetWorld(),18.+Index);
            Bike.TestRide().Park(Pose);
            if (Idle) Bike.TestRide().Manual.Reset();
            Check(Bike.TestRide().Shaft().bRunning==Idle,TEXT("night ignition state"),S);
            Bike.UpdateView(0.f,0.f);
            Bike.UpdateEnvironment();
        }
        if (Details)
        {
            Rig->LowBeam->SetLightFunctionMaterial(Mode==3 ? nullptr:Rig->LowMask.Get());
            Rig->HighBeam->SetLightFunctionMaterial(Mode==3 ? nullptr:Rig->HighMask.Get());
            Bike.GetWorld()->GetGameViewport()->EngineShowFlags.SetMaterialNormal(Mode!=4);
            auto* Gravel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Gravel.M_Gravel"));
            auto* Matte=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            Check(Gravel && Matte,TEXT("comparison surfaces"));
            int32 Replaced=0;
            for (TActorIterator<AActor> It(Bike.GetWorld());It;++It)
            {
                TInlineComponentArray<UProceduralMeshComponent*> Parts(*It);
                for (auto* C:Parts)
                {
                    if (C->GetMaterial(0)!=Gravel && !C->ComponentHasTag(TEXT("NightGravel"))) continue;
                    C->ComponentTags.AddUnique(TEXT("NightGravel"));
                    C->SetMaterial(0,Mode==5 ? Matte:Gravel);
                    if (++Replaced==1) UE_LOG(LogTemp,Display,TEXT("Night receiver %s twoSided=%d channel=%d matte=%d flat=%d noMask=%d"),
                        *C->GetMaterial(0)->GetName(),int32(C->GetMaterial(0)->IsTwoSided()),int32(C->LightingChannels.bChannel0),Mode==5,Mode==4,Mode==3);
                }
            }
            Check(Replaced>0,TEXT("night gravel"));
        }
    }
    Rig->SetLighting(Mode>=2,0,false,1.f/60,Mode>0);
    if (++Wait>=28)
    {
        NightImage(Bike,*Rig,S,Sign,Mode);
        Wait=0;
    }
}
// Normal manual input and fixed wheel solver, one 60 Hz game step per image.
// Stills are diagnostic only, deliberately outside wall-time benchmarks.
void NightDrive(AMotorcyclePawn& Bike,UBikeVisuals& Rig)
{
    auto& D=Course;
    auto& C=D.Input;
    auto& R=Bike.TestRide();
    const auto Args=FCommandLine::Get();
    auto* PC=CastChecked<ARiderController>(Bike.GetController());
    const int32 Sign=Dir;
    const double Start=Sign==1 ? 4440.:5030.,Goal=Sign==1 ? 5030.:4440.;
    const bool Menu=FParse::Param(Args,TEXT("NightMenu"));
    if (Frame==60)
    {
        Bike.SetActorTickEnabled(false);
        FTransform Pose;
        if (!FireTower::Spawn(Start,Sign,Pose)) { Check(false,TEXT("night launch")); Finish(); return; }
        R.Reset(Pose);
        R.Manual.Reset();
        C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
        C.Sequence=1;
        C.SampleTimeSeconds=FPlatformTime::Seconds();
        D.Events.Accept(C,C.SampleTimeSeconds,true);
        NextRoadFrame=Start;
        Bike.UpdateView(0.f,0.f);
        Bike.UpdateEnvironment();
    }
    auto Pause=[&] {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Pressed,1.f));
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Released,0.f));
    };
    if (Menu && Frame<100)
    {
        if (Frame==60) Pause();
        if (Frame==80)
        {
            auto Look=CountyGraphics::Current();
            Check(PC->Experience && PC->Experience->Screen==FPlayerExperience::EScreen::Pause &&
                Look.Light==0 && !Look.Cycle,TEXT("night pause in daylight"));
            Look.Light=3;
            Check(CountyGraphics::Apply(Look),TEXT("night menu settings application"));
        }
        if (Frame==99) Pause();
        return;
    }
    if (!D.Ticks)
    {
        PC->bHighBeam=true;
        const auto Look=CountyGraphics::Current();
        Check(!Bike.bRecover && Look.Light==3 && !Look.Cycle && FMath::Abs(CountyClock::Hour(Bike.GetWorld())-22.)<.001,
            TEXT("night drive fixed"));
        UE_LOG(LogTemp,Display,TEXT("Night drive sign=%d menu=%d clock=%.4f"),Sign,Menu,CountyClock::Hour(Bike.GetWorld()));
    }
    const double S=R.CountyPose.D;
    const double V=R.GetSignedSpeedKmh()/3.6;
    const double T=D.Ticks/60.;
    const auto& Mesh=FireTower::Data();
    double Target=13.1;
    for (double I=0;I<=60;I+=5.)
    {
        const auto A=Mesh.At(S+Sign*I-5.),B=Mesh.At(S+Sign*I+5.);
        Target=FMath::Min(Target,FMath::Sqrt(2.25/(FMath::Abs(A.TX*B.TY-A.TY*B.TX)/10.+.0001)+4.*I));
    }
    if (Sign<0)
    {
        // Brake earlier downhill for the tight bend. Avoid a rapid switch
        // from lean input to measured bars while still rolling into it.
        Target=FMath::Min(Target,FMath::Sqrt(21.+1.45*FMath::Max(0.,S-4500.)));
    }
    const double Ahead=FMath::Clamp(V*1.5,3.4,17.);
    const auto Look=StudyPoint(Mesh,S+Sign*Ahead,.36*Sign)-Bike.GetActorLocation()*.01;
    const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
    C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
    C.bMeasuredBars=V<5. || (Sign<0 && S<4510. && V<6.8);
    C.Steer=C.bMeasuredBars ? 0.f : float(FMath::Clamp(FMath::Atan(Curve*V*V/9.81)/.59,-.38,.38));
    if (D.Ticks==10) D.Events.Buttons(2,FPlatformTime::Seconds());
    if (D.Ticks==15) D.Events.Buttons(0,FPlatformTime::Seconds());
    if (!D.Index && V>9.5) D.Index=D.Ticks;
    const int32 Shift=D.Ticks-D.Index;
    if (D.Index && Shift==4) D.Events.Buttons(1,FPlatformTime::Seconds());
    const bool Up=D.Index && Shift<20;
    C.Clutch=Up ? float(FMath::Clamp((20.-Shift)/10.,0.,1.)):
        float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),FMath::Clamp(.55-.10*FMath::Max(0.,V-1.5),.0,.55)));
    C.Throttle=(Up || T<.4) ? 0.f:float(FMath::Clamp(.12+(Target-V)*.15,0.,.41));
    C.RearBrake=T<1.2 ? .2f:float(FMath::Clamp((V-Target-.15)*.36,0.,.38));
    const float Distance=R.Advance(1.f/60,C,&D.Events);
    Bike.TrackRecovery();
    ++D.Ticks;
    D.Peak=FMath::Max(D.Peak,V);
    Bike.UpdateView(1.f/60,Distance);
    Bike.UpdateEnvironment();
    Check(R.CountyPose.bValid && R.Shaft().bRunning && !R.IsFallen() && (T<7. || V>.1) && T<155.,TEXT("night powered"),S,V);
    if (Failures) { Finish(); return; }
    if ((R.CountyPose.D-NextRoadFrame)*Sign>=0 && T>.5)
    {
        NightImage(Bike,Rig,R.CountyPose.D,Sign,2);
        UE_LOG(LogTemp,Display,TEXT("Night motion s=%.3f v=%.3f gear=%d rpm=%.1f bar=%.3f"),R.CountyPose.D,V,R.GetGear(),R.GetRpm(),R.Balance().BarRad);
        NextRoadFrame+=Sign*13.;
    }
    if ((R.CountyPose.D-Goal)*Sign>=0)
    {
        Check(NightShots>=45 && D.Peak>8.,TEXT("night coverage"));
        UE_LOG(LogTemp,Display,TEXT("Night complete shots=%d end=%.2f peak=%.3f"),NightShots,R.CountyPose.D,D.Peak);
        Finish();
    }
}
