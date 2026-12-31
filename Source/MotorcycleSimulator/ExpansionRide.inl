#include "HalfMoonProbe.inl"
// Inside the editor-only FFireTowerVerification. Only the virtual rider
// sees these directions. Paging receives the same pose and velocity as play.
struct FExpansionRun
{
    struct FSweep
    {
        int32 Leg;
        double Low, High;
        int32 Samples=0, AtStart=0, AtStop=0;
        double FrontMin=1.e9, RearMin=1.e9, FrontMax=-1.e9, RearMax=-1.e9, LeastLoad=1.e9;
    };
    TArray<FSweep> Sweeps;
    double TravelM=0.;
    bool Warm=false;
    FTransform Start=FTransform::Identity;
    TArray<FVergePass> Stops;
    int32 StopIndex=0, Settle=0, Waiting=0;
    int32 LastCell=INDEX_NONE, Cycles=0, Released=0;
    TFunction<bool()> Reject;
};
FExpansionRun DistrictRun;

void RecordExpansion(const FCountyPosition& Site,float TravelCm,const FWheelState& Tires)
{
    auto& Circuit=DistrictRun;
    Circuit.TravelM+=TravelCm*.01;
    // Do not assign junction pavement to the incoming lane by persistence.
    if (!Site.bValid || Site.Node!=INDEX_NONE || !Site.RoadId) return;
    const int32 Leg=Site.RoadId*Site.Direction;
    if (Circuit.Sweeps.IsEmpty() || Circuit.Sweeps.Last().Leg!=Leg ||
        Site.D<Circuit.Sweeps.Last().Low-3. || Site.D>Circuit.Sweeps.Last().High+3.)
        Circuit.Sweeps.Add(FExpansionRun::FSweep{Leg,Site.D,Site.D});
    auto& Range=Circuit.Sweeps.Last();
    Range.Low=FMath::Min(Range.Low,Site.D);
    Range.High=FMath::Max(Range.High,Site.D);
    for (const auto& Span:ExpansionBridge::Spans())
    {
        if (Span.Road!=Site.RoadId || Site.D<Span.Start-2. || Site.D>Span.Stop+2.) continue;
        ++Range.Samples;
        Range.AtStart+=int32(FMath::Abs(Site.D-Span.Start)<=2.);
        Range.AtStop+=int32(FMath::Abs(Site.D-Span.Stop)<=2.);
        Range.FrontMin=FMath::Min(Range.FrontMin,Tires.Front.CompressionM*1000.);
        Range.FrontMax=FMath::Max(Range.FrontMax,Tires.Front.CompressionM*1000.);
        Range.RearMin=FMath::Min(Range.RearMin,Tires.Rear.CompressionM*1000.);
        Range.RearMax=FMath::Max(Range.RearMax,Tires.Rear.CompressionM*1000.);
        Range.LeastLoad=FMath::Min3(Range.LeastLoad,Tires.Front.LoadN,Tires.Rear.LoadN);
    }
}

void ReportExpansionTravel()
{
    for (const auto& Range:DistrictRun.Sweeps)
    {
        UE_LOG(LogTemp,Display,TEXT("Expansion swept signedRoad=%d low=%.3f high=%.3f"),Range.Leg,Range.Low,Range.High);
        if (Range.Samples)
            UE_LOG(LogTemp,Display,TEXT("Expansion suspension signedRoad=%d samples=%d start=%d stop=%d frontMm=%.3f/%.3f rearMm=%.3f/%.3f minLoadN=%.2f"),
                Range.Leg,Range.Samples,Range.AtStart,Range.AtStop,Range.FrontMin,Range.FrontMax,Range.RearMin,Range.RearMax,Range.LeastLoad);
    }
    UE_LOG(LogTemp,Display,TEXT("Expansion traveled route=%d warm=%d meters=%.3f"),Lap.Route,int32(DistrictRun.Warm),DistrictRun.TravelM);
    DistrictRun.Sweeps.Reset();
    DistrictRun.TravelM=0.;
}

bool ExpansionPlan()
{
    auto& L=Lap;
    if (L.Capture || L.Wood || Visit.Active) return false;
    // First-Loop/rides.csv signs in runtime station order. The R2 split of
    // 62 goes through 201 first on the way OUT. No Hymnal substitution.
    switch (L.Route)
    {
    case 12: L.Legs={-19,20,68,69,-5,18,19}; break;
    case 13: L.Legs={-19,-18,5,-69,-68,-20,19}; break;
    case 14: L.Legs={-19,-201,-62,-21,22,63,-63,-22,-61,68,69,
                     23,66,67,24,-73,-66,-23,-5,18,19}; break;
    case 15: L.Legs={-19,20,68,69,23,66,67,24,-169,-168,-167,-166,-165,-6,-5,18,19}; break;
    case 16:
        L.Legs={-19,20};
        for (int32 I=0;I<10;++I) L.Legs.Append({68,-68});
        L.Legs.Append({-20,19});
        break;
    case 17: L.Legs={-19,20,68,69,23,66,67,25,-74,-169,-168,-167,-166,-165,-6,-5,18,19}; break;
    // Marquee Lane is one-way. No reverse use on the Old Post return.
    case 18: L.Legs={-19,-18,5,6,165,171,167,168,169,74,-25,-67,-66,-23,-69,-68,-20,19}; break;
    // Inject a delayed read externally, then turn while it is in flight.
    case 19: L.Legs={-19,20,68,-68,-20,19}; break;
    case 20: L.Legs={-19,20,68,69,23,66,67,25,71,72,-72,-71,-74,
                     -169,-168,-167,-166,-165,-6,-5,18,19}; break;
    // Saddle Gap from home, in each direction. Keep 20's ridge U-turn.
    case 23:
    case 21: L.Legs={-19,20,68,69,23,66,67,25,71,72,79,-163,-28,-27,-78,-26,4,18,19}; break;
    case 24:
    case 22: L.Legs={-19,-18,-4,26,78,27,28,163,-79,-72,-71,-25,-67,-66,-23,-69,-68,-20,19}; break;
    default: return false;
    }
    // Reject a missing branch, a clipped stub or a bad sign before riding.
    const bool FullCircuit=L.Route>=21 && L.Route<=24;
    double ReferenceM=0.;
    int32 Previous=FullCircuit ? 25 : INDEX_NONE;
    for (const int32 Leg:L.Legs)
    {
        const auto* Piece=Saddle::ByRoad(FMath::Abs(Leg));
        if (!Piece || Piece->Length<20. || (FMath::Abs(Leg)==72 && (Piece->Length<4015. || Piece->HalfWidth<3.25)) ||
            (Previous!=INDEX_NONE && Previous!=(Leg>0 ? Piece->A : Piece->B)))
        {
            UE_LOG(LogTemp,Error,TEXT("Expansion disconnected route=%d leg=%d previous=%d"),L.Route,Leg,Previous);
            return false;
        }
        ReferenceM+=Piece->Length;
        Previous=Leg>0 ? Piece->B : Piece->A;
    }
    if (FullCircuit && (!FParse::Param(FCommandLine::Get(),TEXT("Expansion03")) ||
        Previous!=25 || L.Legs.Num()!=19 || !FMath::IsNearlyEqual(ReferenceM,41365.278,.05))) return false;
    return true;
}

void ExpansionProgress(AMotorcyclePawn& Bike,double Progress)
{
    auto& Circuit=DistrictRun;
    const auto& Site=Bike.TestRide().CountyPose;
    if (Circuit.LastCell!=Site.SurfaceOwner)
    {
        Circuit.LastCell=Site.SurfaceOwner;
        UE_LOG(LogTemp,Display,TEXT("Expansion powered route=%d warm=%d signedRoad=%d progress=%.2f station=%.2f cell=%d generation=%d bytes=%llu"),
            Lap.Route,int32(Circuit.Warm),int32(Site.RoadId)*Site.Direction,Progress,Site.D,Circuit.LastCell,
            Saddle::Generation(Circuit.LastCell),Saddle::CellBytes(Circuit.LastCell));
    }
    if (Lap.Route==19)
    {
        Check(!Saddle::Generation(2005) && !Saddle::CellBytes(2005),TEXT("reversed before publication"),Progress);
        return;
    }
    if (Lap.Route!=16 || Site.RoadId!=68 || !Site.Recovery) return;
    // Check an unambiguous, fully loaded interior and a settled interval
    // back in the home cell, well outside the unload band. No manual evicts.
    if (Site.Direction>0 && Site.D>670. && Site.D<720. && Circuit.Cycles==Circuit.Released)
    {
        ++Circuit.Cycles;
        FTransform Target;
        Check(Circuit.LastCell==2005 && Saddle::Generation(2005)==Circuit.Cycles && Saddle::CellBytes(2005) &&
            (!Circuit.Reject || Circuit.Reject()) && FireTower::RecoveryTarget(Site,Target),TEXT("powered reconstructed support"),Progress);
        Circuit.Reject=[Source=Site] { FTransform T; return !FireTower::RecoveryTarget(Source,T); };
    }
    // The circuit releases at 355 m from page 2005. Station 195 is
    // still inside that band (332 m), station 150 clears it before the U.
    const double CheckAt=FParse::Param(FCommandLine::Get(),TEXT("Expansion03")) ? 150. : 195.;
    if (Site.Direction<0 && Site.D<CheckAt && Circuit.Cycles>Circuit.Released)
    {
        ++Circuit.Released;
        Check(!Saddle::Generation(2005) && !Saddle::CellBytes(2005) && Circuit.Reject && Circuit.Reject(),
              TEXT("powered release and invalidated recovery"),Progress);
        UE_LOG(LogTemp,Display,TEXT("Expansion powered cycle=%d progress=%.2f station=%.2f bytes=%llu processBytes=%llu dropped=%d"),
            Circuit.Released,Progress,Site.D,Saddle::CellBytes(2005),uint64(FPlatformMemory::GetStats().UsedPhysical),
            int32(Bike.TestRide().Clock.DroppedSteps()-Lap.Dropped));
    }
}

bool RepeatExpansion(AMotorcyclePawn& Bike)
{
    auto& Circuit=DistrictRun;
    if (Circuit.Warm || Lap.Route==16 || !FParse::Param(FCommandLine::Get(),TEXT("ExpansionRepeat"))) return false;
    UE_LOG(LogTemp,Display,TEXT("Expansion repeat route=%d from Workshop after continuous return"),Lap.Route);
    Circuit.Warm=true;
    Circuit.LastCell=INDEX_NONE;
    Bike.TestRide().Park(Circuit.Start);
    Bike.TrackRecovery();
    Course=FStudyRoute{};
    Lap=FMapCLap{};
    Frame=0;
    return true;
}

bool ParseExpansionStops(const FString& List,TArray<FVergePass>& Out) const
{
    TArray<FString> Entries;
    List.ParseIntoArray(Entries,TEXT("+"),false);
    if (Entries.IsEmpty() || Entries.Num()>36) return false;
    for (const auto& Entry:Entries)
    {
        FString Id,Station;
        FVergePass Pass{};
        if (!Entry.Split(TEXT(":"),&Id,&Station) || !LexTryParseString(Pass.SignedRoad,*Id) ||
            !LexTryParseString(Pass.LocalM,*Station) || Pass.SignedRoad==0 || Pass.SignedRoad<=-10000 ||
            Pass.SignedRoad>=10000 || !FMath::IsFinite(Pass.LocalM)) return false;
        Out.Add(Pass);
    }
    return true;
}

// Independent 82 m route-11 probes in one process. Repositioning and
// warmup are outside each timing ledger. Allow the same test on the
// original home district to compare identical stations and conditions.
bool StageExpansionPace(AMotorcyclePawn& Bike)
{
    if (ExpansionPasses.IsEmpty())
    {
        if (Frame!=8) return false;
        const auto Args=FCommandLine::Get();
        FString List;
        if (!FParse::Value(Args,TEXT("ExpansionPace="),List)) return false;
        int32 RouteId=0;
        if (!Saddle::IsPilot() || !FParse::Value(Args,TEXT("MapCRoute="),RouteId) || RouteId!=11 ||
            !FParse::Param(Args,TEXT("MapCReal")) || FParse::Param(Args,TEXT("MapCShots")) ||
            LightingPace() || !ParseExpansionStops(List,ExpansionPasses))
        { Check(false,TEXT("ExpansionPace requires route 11, real time and signed road:station pairs")); Finish(); return true; }
        for (const auto& Item:ExpansionPasses)
        {
            const auto* Piece=Saddle::ByRoad(FMath::Abs(Item.SignedRoad));
            const double EndM=Item.LocalM+(Item.SignedRoad>0 ? 82. : -82.);
            if (Piece && Item.LocalM>=0. && Item.LocalM<=Piece->Length && (EndM<0. || EndM>Piece->Length))
            {
                const auto* Next=Through155(*Piece,Item.SignedRoad);
                if (Next && (EndM<0. ? -EndM : EndM-Piece->Length)<=Next->Length) continue;
            }
            if (!Piece || Item.LocalM<0. || Item.LocalM>Piece->Length || EndM<0. || EndM>Piece->Length)
            { Check(false,TEXT("ExpansionPace outside road"),Item.SignedRoad,Item.LocalM); Finish(); return true; }
        }
        ExpansionHour=CountyClock::Hour(Bike.GetWorld());
        FParse::Value(Args,TEXT("AfterDarkHour="),ExpansionHour);
        Bike.SetActorTickEnabled(false);
        Saddle::EndSurvey();
    }
    auto& Circuit=DistrictRun;
    const auto Pass=VergePass();
    if (++Circuit.Waiting>2400)
    { Check(false,TEXT("ExpansionPace settle timeout"),Pass.SignedRoad,Pass.LocalM); Finish(); return true; }
    // Hold the requested hour while parked. Once measured, the normal
    // rider clock advances with each real-time delta when cycling is on.
    if (Circuit.Waiting==1) CountyClock::Seek(Bike.GetWorld(),ExpansionHour);
    const auto* Road=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
    const auto P=StudyPoint(FireTower::Data(),Road->Begin+Pass.LocalM);
    // The previous probe's last recovery pose still belongs to the pawn.
    // Pin it until normal riding publishes the new one.
    if (!Saddle::PinCells(P,Bike.GetSafePose().GetLocation()*.01)) { Circuit.Settle=0; return true; }
    if (Circuit.Settle>=180 && Saddle::ExpansionSettled())
    {
        UE_LOG(LogTemp,Display,TEXT("ExpansionPace pass=%d road=%d station=%.2f parked=%d waited=%d settled=1 hour=%.6f"),
            VergePassIndex,Pass.SignedRoad,Pass.LocalM,Circuit.Settle,Circuit.Waiting,CountyClock::Hour(Bike.GetWorld()));
        return false;
    }
    FTransform Pose;
    if (!FireTower::SpawnOn(Road->Edge,Pass.LocalM,Pass.SignedRoad>0 ? 1:-1,Pose))
    { Check(false,TEXT("ExpansionPace missing support"),Pass.SignedRoad,Pass.LocalM); Finish(); return true; }
    Bike.TestRide().Park(Pose);
    Bike.UpdateView(1.f/60,0.f);
    Bike.UpdateEnvironment();
    ++Circuit.Settle;
    return true;
}

// Standalone survey only. Use the complete crash shape and the streamed
// surface under H8 without moving the powered pawn off the road.
#include "GapProbe.inl"
void CheckHalfMoon(AMotorcyclePawn& Bike)
{
    const bool Active=!FParse::Param(FCommandLine::Get(),TEXT("NoHalfMoon"));
    const bool Blade=Active && !FParse::Param(FCommandLine::Get(),TEXT("NoHalfMoonBlade"));
    FireTowerData::Hit Ground;
    if (!FireTower::Data().Query(5868.,4176.,Ground))
    {
        Check(false,TEXT("H8 contact page unavailable"));
        return;
    }
    const FVector Base(5868.,4176.,Ground.Z);
    int32 Posts=0,Arms=0,Blocked=0,Clear=0;
    const FString Root=TEXT("/Game/ASSET01/FC_SG_001_r01/A02/");
    for (TActorIterator<AActor> It(Bike.GetWorld());It;++It)
    {
        if (!It->ActorHasTag(TEXT("HalfMoonH8"))) continue;
        for (auto* Component:It->GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("HalfMoonH8")))
        {
            auto* Part=CastChecked<UStaticMeshComponent>(Component);
            const FString Path=GetPathNameSafe(Part->GetStaticMesh());
            Posts+=int32(Path==Root+TEXT("SM_Sign.SM_Sign"));
            Arms+=int32(Path==Root+TEXT("SM_Blade.SM_Blade"));
            Check(Part->IsRegistered() && Part->GetComponentLocation().Equals(Base*100.,1.) &&
                  Part->GetComponentScale().Equals(FVector::OneVector,.001) &&
                  Part->GetComponentQuat().Equals(FQuat::Identity,.001) &&
                  Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("H8 visual transform and channels"));
            auto* Finish=Part->GetMaterial(0);
            Check(Finish && GetPathNameSafe(Finish->GetMaterial())==Root+TEXT("M_Finish.M_Finish"),
                  TEXT("H8 loaded finish"));
        }
    }
    Check(Posts==int32(Active) && Arms==int32(Blade),TEXT("H8 independent assemblies"),Posts,Arms);
    for (int32 I=0;I<4;++I)
    {
        const FRotator Facing(0.,90.*I,0.);
        const FVector Along=Facing.Vector(),Side(-Along.Y,Along.X,0.);
        for (double Offset:{-1.5,0.,1.5})
        {
            const FVector Mid=Base+Side*Offset+FVector::UpVector*.96;
            FCrashBody::FSnapshot From,To;
            From.VisualRoot=FTransform(Facing,100.*(Mid-Along*2.));
            To.VisualRoot=FTransform(Facing,100.*(Mid+Along*2.));
            int32 Probe=INDEX_NONE;
            FHitResult Hit;
            const bool Found=FCrashBody::Sweep(Bike,From,To,Hit,Probe);
            if (Found) ++Blocked; else ++Clear;
            Check(Found==(Active && Offset==0.) && (!Found || (Probe!=INDEX_NONE &&
                  !Hit.bStartPenetrating && Hit.Normal.Dot(Along)<-.25)),TEXT("H8 motorcycle sweep"),I,Offset);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("H8 survey posts=%d blades=%d blocked=%d clear=%d grade=%.3f"),
        Posts,Arms,Blocked,Clear,double(Ground.Z));
}

TSharedPtr<MotionStudy::FRecorder,ESPMode::ThreadSafe> MotionRecorder;
int32 PoweredShot=0;
// Parked visual evidence only. No timing, powered or traversal credit.
bool ExpansionPhotos(AMotorcyclePawn& Bike)
{
    auto& Circuit=DistrictRun;
    if (Circuit.Stops.IsEmpty())
    {
        if (Frame!=8) return false;
        FString List;
        if (!FParse::Value(FCommandLine::Get(),TEXT("ExpansionStops="),List)) return false;
        Check(ParseExpansionStops(List,Circuit.Stops),TEXT("one to 36 signed road:station pairs"));
        Bike.SetActorTickEnabled(false);
        Saddle::EndSurvey();
    }
    if (Failures || ++Circuit.Waiting>1600)
    { Check(Circuit.Waiting<=1600,TEXT("view settle timeout"),Circuit.StopIndex); Finish(); return true; }
    auto Pass=Circuit.Stops[Circuit.StopIndex];
    FString Motion;
    const bool bMotionSurvey=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("MotionSpeeds="),Motion);
    const int32 Shot=Circuit.Settle-240;
    float SpeedMph=0.f;
    int32 TestMode=0;
    if (bMotionSurvey)
    {
        TArray<FString> Entries;
        Motion.ParseIntoArray(Entries,TEXT("+"));
        if (Entries.Num()!=Circuit.Stops.Num()) { Check(false,TEXT("motion plan")); Finish(); return true; }
        FString Rate,Mode;
        Entries[Circuit.StopIndex].Split(TEXT(":"),&Rate,&Mode);
        SpeedMph=FCString::Atof(*Rate);
        TestMode=FCString::Atoi(*Mode);
        Pass.LocalM+=FMath::Clamp(Shot-12,-70,12)*(Pass.SignedRoad<0?-1.:1.)*(SpeedMph*.44704/60.);
        if (!MotionRecorder)
        {
            MotionRecorder=MakeShared<MotionStudy::FRecorder,ESPMode::ThreadSafe>();
            MotionRecorder->Begin(Bike.GetWorld()->GetGameViewport());
            FApp::SetFixedDeltaTime(1./60.);
            FApp::SetUseFixedTimeStep(true);
        }
        if (!Circuit.Settle)
        {
            auto Int=[](const TCHAR* K,int32 V){if(auto* Var=IConsoleManager::Get().FindConsoleVariable(K))Var->Set(V,ECVF_SetByConsole);};
            if (FParse::Param(FCommandLine::Get(),TEXT("MotionVariants")))
            {
                Int(TEXT("r.AntiAliasingMethod"),(TestMode==1 || TestMode==11 || TestMode==13 || TestMode==15)?0:2);
                if (auto* W=IConsoleManager::Get().FindConsoleVariable(TEXT("r.TemporalAACurrentFrameWeight")))
                    W->Set(TestMode==2?.16f:.04f,ECVF_SetByConsole);
                Int(TEXT("r.TemporalAA.Quality"),TestMode==3?3:2);
                // Diagnostic process only. Compare individual temporal layers
                // on a matched moving foreground and shaded background.
                if (FParse::Param(FCommandLine::Get(),TEXT("VisibilityAB")))
                {
                    auto Scalar=[](const TCHAR* Key,float Value)
                    {
                        if (auto* Setting=IConsoleManager::Get().FindConsoleVariable(Key))
                            Setting->Set(Value,ECVF_SetByConsole);
                    };
                    Scalar(TEXT("r.AOHistoryWeight"), TestMode==16 ? 0.f : .85f);
                    Scalar(TEXT("r.AOHistoryDistanceThreshold"), TestMode==17 ? 3.f : 30.f);
                    Int(TEXT("r.SSR.Quality"),TestMode==18 ? 0 : 2);
                }
            }
        }
    }
    const auto* Road=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
    if (!Road || Pass.LocalM<0. || Pass.LocalM>Road->Length)
    { Check(false,TEXT("station outside road"),Pass.SignedRoad,Pass.LocalM); Finish(); return true; }
    const auto P=StudyPoint(FireTower::Data(),Road->Begin+Pass.LocalM);
    if (!Saddle::PinCells(P,P)) return true;
    FTransform Pose;
    if (!FireTower::SpawnOn(Road->Edge,Pass.LocalM,Pass.SignedRoad>0 ? 1:-1,Pose))
    { Check(false,TEXT("view missing support"),Pass.SignedRoad,Pass.LocalM); Finish(); return true; }
    // Optional A/B witness at the original survey offset. Keep production
    // spawns and the ordinary rider-height outer lane views independent.
    int32 FromIndex=0;
    if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("Match011From="),FromIndex) &&
        Circuit.StopIndex>=FromIndex && (Road->bFourLane || Road->bSharedExit))
    {
        const auto K=FireTower::Data().At(Road->Begin+Pass.LocalM);
        const double Side=(Pass.SignedRoad>0 ? 1.:-1.)*(Road->bFourLane ? 1.065:.6);
        FVector Point(K.X-K.TY*Side,K.Y+K.TX*Side,K.Z);
        FireTowerData::Hit Ground;
        if (!FireTower::Data().Query(Point.X,Point.Y,Ground) || Ground.Road!=Road->Road)
        { Check(false,TEXT("matched view support")); Finish(); return true; }
        Point.Z=Ground.Z+.96;
        Pose.SetLocation(Point*100.);
    }
    // Park sideways for the entrance and beam review. Rotate both
    // headlamps and the mirrors with the bike, only on the photo rig.
    float SurveyYaw=0.f;
    FString Samples;
    const bool Survey=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("LightViews="),Samples);
    if (Survey)
    {
        TArray<FString> Angles;
        Samples.ParseIntoArray(Angles,TEXT("+"));
        FString Angle,Mode;
        if (Angles.Num()!=Circuit.Stops.Num() || !Angles[Circuit.StopIndex].Split(TEXT(":"),&Angle,&Mode))
        { Check(false,TEXT("one light view per stop")); Finish(); return true; }
        SurveyYaw=FCString::Atof(*Angle);
        if (bMotionSurvey && SurveyYaw!=0.f)
            SurveyYaw*=FMath::Sin(FMath::Clamp(float(Shot-12)*.07f,-1.57f,1.57f));
        // The rider tick is disabled on this rig. Advance the real lighting
        // clock at a deterministic step, independent of screenshot readback.
        if (!Circuit.Settle)
        {
            if (Mode==TEXT("Day")) CountyGraphics::PreviewLight(0);
            else if (Mode==TEXT("Golden")) CountyGraphics::PreviewLight(1);
            else if (Mode!=TEXT("Keep"))
            {
                const double H=FCString::Atod(*Mode);
                if (!Mode.IsNumeric() || H<0. || H>=24. || !CountyGraphics::Current().Cycle)
                { Check(false,TEXT("invalid clock survey")); Finish(); return true; }
                CountyClock::Seek(Bike.GetWorld(),H);
            }
        }
        float Rate=1.f;
        FParse::Value(FCommandLine::Get(),TEXT("SurveyRate="),Rate);
        CountyClock::Advance(Bike.GetWorld(),FMath::Clamp(Rate,1.f,60.f)/60.f);
        if (Circuit.Settle==139)
        {
            CountySky::RecordSurveyLight();
            UE_LOG(LogTemp,Display,TEXT("LightView yaw=%.2f glance=%.2f cycle=%d"),
                Pose.Rotator().Yaw,SurveyYaw,CountyGraphics::Current().Cycle);
        }
    }
    if (Survey || FParse::Value(FCommandLine::Get(),TEXT("ExpansionLook="),SurveyYaw))
    {
        const double Yaw=FMath::DegreesToRadians(FMath::Clamp(SurveyYaw,-90.f,90.f));
        Pose.SetRotation(Pose.GetRotation()*FQuat(FVector::UpVector,Yaw));
    }
    if (Saddle::Roads01() && FParse::Param(FCommandLine::Get(),TEXT("RoadsParkingView")))
    {
        // Repeatable helmet-height rig on the generated entrance, aisle and
        // parking trace. Station still owns the streaming neighbourhood.
        TArray<FString> Rows;
        TArray<FVector> Route;
        TArray<FVector> AisleEyes;
        FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("ParkingProbe.txt")));
        for (const FString& Row:Rows)
        {
            TArray<FString> Fields;
            const int32 Count=Row.ParseIntoArrayWS(Fields);
            if (Count==5 && Fields[0]==TEXT("S"))
            {
                const FVector Center(FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]),0.);
                const FVector Head(FCString::Atod(*Fields[3]),FCString::Atod(*Fields[4]),0.);
                AisleEyes.Add(Center+(Center-Head).GetSafeNormal2D()*6.);
            }
            if (Count==3 && Fields[0]==TEXT("R"))
                Route.Emplace(FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]),0.);
        }
        // Optional regular bay numbers, one facing down each parking aisle.
        FString Bays;
        const bool RearRows=FParse::Value(FCommandLine::Get(),TEXT("RoadsRowBays="),Bays);
        if (RearRows)
        {
            Route.Reset();
            TArray<FString> Ids;
            Bays.ParseIntoArray(Ids,TEXT("+"));
            for (const auto& Id:Ids)
            {
                const int32 Index=FCString::Atoi(*Id)-1;
                if (!AisleEyes.IsValidIndex(Index))
                { Check(false,TEXT("unknown parking bay")); Finish(); return true; }
                Route.Add(AisleEyes[Index]);
            }
        }
        const int32 Point=(RearRows ? Circuit.StopIndex : Circuit.StopIndex/2)+1;
        FireTowerData::Hit Hit;
        if (!Route.IsValidIndex(Point) || !FireTower::Data().Query(Route[Point].X,Route[Point].Y,Hit))
        { Check(false,TEXT("parking photo missing support")); Finish(); return true; }
        const FVector Forward=(Route[Point]-Route[Point-1]).GetSafeNormal2D();
        Pose=FTransform(Forward.Rotation()+FRotator(0.,FMath::Clamp(SurveyYaw,-90.f,90.f),0.),
                        (Route[Point]+FVector::UpVector*(Hit.Z+.96))*100.);
    }
    float Lift=0.f;
    if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("DistrictLiftM="),Lift))
    {
        Pose.AddToTranslation(FVector(0.,0.,100.*FMath::Clamp(Lift,0.f,60.f)));
        Pose.SetRotation(FRotator(-21.,Pose.Rotator().Yaw,0.).Quaternion());
    }
    // Matched moving foreground over a textured surface. Poses are
    // deterministic in this CountyTest-only observer, never in a live ride.
    const bool bFollowSurvey=bMotionSurvey && (TestMode>=10 && TestMode<=18);
    const FTransform LaneForSurvey=Pose;
    const bool bOrbitSurvey=bFollowSurvey && TestMode>=12;
    const FVector SurveyCenter(0.,TestMode>=14 ? -465. : bOrbitSurvey ? -545. : 72.,bOrbitSurvey ? -49. : -56.);
    if (bFollowSurvey)
    {
        const FQuat SurveySpin=FRotator(0.,bOrbitSurvey ? 40.+.38*Shot : 60.+.24*Shot,bOrbitSurvey ? 72. : 84.).Quaternion();
        Pose.SetRotation(LaneForSurvey.GetRotation()*SurveySpin);
        Pose.SetLocation(LaneForSurvey.TransformPosition(SurveyCenter)+
            Pose.GetRotation().GetAxisZ()*39.);
    }
    // Match LiveMotion. Teleport only on arrival, never while a frame history is measured.
    if (bMotionSurvey && Circuit.Settle>0)
        Bike.SetActorTransform(Pose,false,nullptr,ETeleportType::None);
    else Bike.TestRide().Park(Pose);
    Bike.UpdateView(1.f/60,0.f);
    if (bMotionSurvey && CountyGraphics::Current().Periphery)
        Bike.UpdatePeriphery((TestMode==4 || bFollowSurvey)?0.f:FMath::SmoothStep(45.f,105.f,SpeedMph));
    Bike.UpdateEnvironment();
    if (bMotionSurvey)
    {
        if (bFollowSurvey)
        {
            const FVector SurveyFocus=LaneForSurvey.TransformPosition(SurveyCenter);
            const FVector SurveyArm=LaneForSurvey.TransformVectorNoScale(bOrbitSurvey ? FVector(-378.,306.,280.) : FVector(-450.,190.,230.));
            Bike.Helmet->SetFieldOfView(72.f);
            Bike.Helmet->SetWorldLocationAndRotation(SurveyFocus+SurveyArm,(-SurveyArm).Rotation());
        }
        auto* PC=Bike.GetWorld()->GetFirstPlayerController();
        PC->PlayerCameraManager->UpdateCamera(0.f);
        Check(FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),Bike.Helmet->GetComponentLocation())<2.,TEXT("Motion helmet"));
        const bool bRead=Shot>=0 && Shot<24;
        if (auto* Grab=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MotionGrab")))
            Grab->Set(bRead ? Circuit.StopIndex*24+Shot+1:0,ECVF_SetByConsole);
        if (bRead)
        {
            MotionRecorder->Next=Shot;
            const auto& Eye=Bike.Helmet->GetComponentTransform();
            UE_LOG(LogTemp,Display,TEXT("MFrame segment=%d shot=%d frame=%llu wall=%.6f mph=%.2f mode=%d road=%d station=%.5f x=%.4f y=%.4f z=%.4f yaw=%.6f pitch=%.6f fov=%.4f periphery=%d hour=%.6f"),
                Circuit.StopIndex,Shot,GFrameCounter,FPlatformTime::Seconds(),SpeedMph,TestMode,Pass.SignedRoad,Pass.LocalM,
                Eye.GetLocation().X,Eye.GetLocation().Y,Eye.GetLocation().Z,Eye.Rotator().Yaw,Eye.Rotator().Pitch,Bike.Helmet->FieldOfView,int32(Bike.bPeripheryActive),CountyClock::Hour(Bike.GetWorld()));
            if (Shot==0)
            {
                for (const auto* K:{TEXT("r.AntiAliasingMethod"),TEXT("r.MotionBlurQuality"),TEXT("r.ScreenPercentage"),TEXT("r.AOHistoryWeight"),TEXT("r.AOHistoryDistanceThreshold"),TEXT("r.SSR.Quality"),TEXT("r.VSync"),TEXT("t.MaxFPS"),TEXT("r.TemporalAA.Quality"),TEXT("r.TemporalAACurrentFrameWeight"),TEXT("r.TemporalAASamples"),TEXT("r.VelocityOutputPass"),TEXT("r.Velocity.EnableVertexDeformation"),TEXT("r.Shadow.CSMScissorOptim")})
                    if(auto* Var=IConsoleManager::Get().FindConsoleVariable(K))
                        UE_LOG(LogTemp,Display,TEXT("MOption %s=%s"),K,*Var->GetString());
                UE_LOG(LogTemp,Display,TEXT("MOutput window=%d offscreen=%d"),int32(Bike.GetWorld()->GetGameViewport()->Viewport->GetWindowMode()),FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))?1:0);
            }
        }
        if (++Circuit.Settle>=288)
        {
            Check(MotionRecorder->Save(Circuit.StopIndex),TEXT("24 motion frames"),Circuit.StopIndex);
            Circuit.Waiting=Circuit.Settle=0;
            if (++Circuit.StopIndex==Circuit.Stops.Num() || Failures)
            {
                Bike.GetWorld()->GetGameViewport()->OnEndDraw().Remove(MotionRecorder->Handle);
                MotionRecorder.Reset();
                Finish();
            }
        }
        return true;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("Scale011")))
    {
        Bike.SetActorHiddenInGame(Circuit.StopIndex==2);
        if (Circuit.Settle==139)
        {
            const auto& Optic=Bike.Helmet->GetComponentTransform();
            const FVector EyeCm=Optic.GetLocation();
            const auto* Visual=Bike.FindComponentByClass<UBikeVisuals>();
            FireTowerData::Hit Support;
            if (!Visual || !Visual->Steering || !FireTower::Data().Query(EyeCm.X*.01,EyeCm.Y*.01,Support))
            { Check(false,TEXT("scale rig")); Finish(); return true; }
            const auto& Swivel=Visual->Steering->GetComponentTransform();
            const FVector LeftEnd=Swivel.TransformPosition(FVector(-18.,-37.,11.));
            const FVector RightEnd=Swivel.TransformPosition(FVector(-18.,37.,11.));
            const auto Pixels=Bike.GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
            UE_LOG(LogTemp,Display,TEXT("Scale011 eye height=%.3f eye offset cm=%s pitch=%.3f hfov=%.3f viewport=%dx%d actor scale=%s bar scale=%s grips=%.3f eye-bar center=%.3f eye-right=%.3f eye-display=%.3f hidden=%d"),
                EyeCm.Z*.01-Support.Z,*Pose.InverseTransformPosition(EyeCm).ToString(),Optic.Rotator().Pitch,
                Bike.Helmet->FieldOfView,Pixels.X,Pixels.Y,*Bike.GetActorScale3D().ToString(),*Swivel.GetScale3D().ToString(),
                FVector::Dist(LeftEnd,RightEnd)*.01,FVector::Dist(EyeCm,(LeftEnd+RightEnd)*.5)*.01,
                FVector::Dist(EyeCm,RightEnd)*.01,Visual->Display ? FVector::Dist(EyeCm,Visual->Display->GetComponentLocation())*.01 : -1.,Bike.IsHidden());
        }
        if (Circuit.StopIndex==1 && !Circuit.Settle)
        {
            TArray<FString> Rows;
            FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("RoadsControls.txt")));
            const FVector Origin=Pose.GetLocation()*.01;
            const FVector RightAxis=Pose.GetUnitAxis(EAxis::Y).GetSafeNormal2D();
            FVector Post=Origin,BarOuter=Origin;
            double Nearest=35.,FarEdge=0.;
            for (const auto& Row:Rows)
            {
                TArray<FString> Fields;
                const int32 Count=Row.ParseIntoArrayWS(Fields);
                if (Count==7 && Fields[0]==TEXT("STOP"))
                {
                    const FVector Site(FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]),0.);
                    const double Range=FVector::Dist2D(Site,Origin);
                    if (Range<Nearest) { Nearest=Range; Post=Site; }
                }
                if (Count==10 && Fields[0]==TEXT("P") && Nearest<35.)
                    for (int32 I=1;I<10;I+=3)
                    {
                        const FVector PointM(FCString::Atod(*Fields[I]),FCString::Atod(*Fields[I+1]),0.);
                        const double Across=FVector::DotProduct(PointM-Origin,RightAxis);
                        if (FVector::Dist2D(PointM,Post)<5. && Across>FarEdge)
                        { FarEdge=Across; BarOuter=PointM; }
                    }
            }
            auto* UnitBox=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
            if (!UnitBox || Nearest>=35. || FarEdge<=0.)
            { Check(false,TEXT("metre references")); Finish(); return true; }
            for (FVector Foot : {BarOuter+RightAxis*.22,Post+RightAxis*.84})
            {
                FireTowerData::Hit Support;
                if (!FireTower::Data().Query(Foot.X,Foot.Y,Support))
                { Check(false,TEXT("reference base")); Finish(); return true; }
                Foot.Z=Support.Z;
                auto* Holder=Bike.GetWorld()->SpawnActor<AActor>();
                auto* Rod=NewObject<UStaticMeshComponent>(Holder);
                Holder->SetRootComponent(Rod);
                Rod->SetStaticMesh(UnitBox);
                Rod->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Rod->SetCastShadow(false);
                Rod->SetWorldTransform(FTransform(FQuat::Identity,Foot*100.+FVector(0,0,50),FVector(.08,.08,1.)));
                Rod->RegisterComponent();
                UE_LOG(LogTemp,Display,TEXT("Scale011 rod base m=%s height cm=%.3f depth m=%.3f"),
                    *Foot.ToString(),Rod->Bounds.BoxExtent.Z*2.,Bike.Helmet->GetComponentTransform().InverseTransformPosition(Rod->GetComponentLocation()).X*.01);
            }
        }
    }
    if (Survey && FParse::Param(FCommandLine::Get(),TEXT("ReplicaFit")))
    {
        auto* R=Bike.FindComponentByClass<UBikeVisuals>();
        const bool Original=FParse::Param(FCommandLine::Get(),TEXT("OriginalBikeFit"));
        if (!R || R->HasReplica()==Original || !R->RearView || !R->Display)
        { Check(false,TEXT("MT07 rider interfaces")); Finish(); return true; }
        // Compare the original procedural bike and replica through identical optics.
        constexpr int32 StockViews[]={2,4,16,18,19,20};
        if (Original && (Circuit.StopIndex<0 || Circuit.StopIndex>=UE_ARRAY_COUNT(StockViews)))
        { Check(false,TEXT("MT07 control view")); Finish(); return true; }
        const int32 RigView=Original ? StockViews[Circuit.StopIndex] : Circuit.StopIndex;
        // Initial short art stance and the contact-aligned pose, at exactly the same station.
        const bool Short=RigView<2;
        R->Steering->SetRelativeLocation(FVector(Short ? 39.5:42.,0.,100.));
        R->SetIceFluo(RigView==3 || RigView==5 || RigView==7 || RigView==9 || RigView==12 || RigView==15 || RigView==17);
        if (RigView==11 || RigView==6 || RigView==7 || RigView==10) R->UpdateDisplay(68,6850,4);
        R->SetLighting(RigView==7 || RigView==11,RigView==7 ? -1 : RigView==8 ? 1:0,RigView==8,0.f);
        if (RigView==10) R->UpdatePose(0.f,15.f,0.f,68,6850,4,nullptr);
        if (RigView==6 || RigView==1 || RigView==4 || RigView==5 || RigView==8 || RigView==9 || RigView==10)
        {
            const FVector Focus=R->GetComponentTransform().TransformPosition({0.,0.,65.});
            const FVector Offset=Pose.TransformVectorNoScale(RigView==6 ? FVector(-398.,-249.,95.) : RigView==8 ? FVector(-398.,-249.,79.) :
                RigView==9 ? FVector(384.,-255.,75.) : RigView==10 ? FVector(0.,-430.,25.) : FVector(38.,428.,53.));
            Bike.Helmet->SetFieldOfView(39.f);
            Bike.Helmet->SetWorldLocationAndRotation(Focus+Offset,(-Offset).Rotation());
        }
        // Tight side views of the actual assemblies for decimation and spoke checks.
        if (RigView>=12 && RigView<=15)
        {
            const bool FrontDisc=RigView==12 || RigView==15;
            const auto Hub=FrontDisc ? R->FrontWheel.Get() : R->RearWheel.Get();
            if (RigView==15) R->FrontWheel->SetRelativeRotation(FRotator(24.,0.,0.));
            const auto Arm=Pose.TransformVectorNoScale(FVector(FrontDisc ? 32. : -28.,RigView==14 ? -140. : 140.,9.));
            Bike.Helmet->SetFieldOfView(31.f);
            Bike.Helmet->SetWorldLocationAndRotation(Hub->GetComponentLocation()+Arm,(-Arm).Rotation());
        }
        if (RigView==16 || RigView==17)
        {
            const auto Focus=R->GetComponentTransform().TransformPosition({3.,0.,63.});
            const auto Offset=Pose.TransformVectorNoScale({345.,-460.,106.});
            Bike.Helmet->SetFieldOfView(28.5f);
            Bike.Helmet->SetWorldLocationAndRotation(Focus+Offset,(-Offset).Rotation());
        }
        if (RigView>=18 && RigView<=20)
        {
            R->UpdateDisplay(42,4200,3);
            const auto Focus=R->GetComponentTransform().TransformPosition({24.,(RigView-19)*30.,113.});
            const auto Eye=Bike.Helmet->GetComponentLocation();
            Bike.Helmet->SetFieldOfView(RigView==19 ? 39.f : 33.f);
            Bike.Helmet->SetWorldRotation((Focus-Eye).Rotation());
        }
        if (RigView==21 || RigView==22)
        {
            // Two repeatable phases of the same 78 mph input. No road or solver changes.
            R->TagTime=0.; R->TagPhase=0.; R->TagLift=0.;
            for (int32 StepTag=1;StepTag<=(RigView==21 ? 96 : 104);++StepTag)
                R->PoseTag(78,StepTag/60.);
            R->UpdateDisplay(78,6940,5);
            const auto Focus=R->GetComponentTransform().TransformPosition({29.,0.,115.});
            const auto Eye=Bike.Helmet->GetComponentLocation();
            Bike.Helmet->SetFieldOfView(34.f);
            Bike.Helmet->SetWorldRotation((Focus-Eye).Rotation());
        }
        if (RigView==23)
        {
            const auto Focus=R->GetComponentTransform().TransformPosition({23.,0.,37.});
            const auto Offset=Pose.TransformVectorNoScale({105.,-90.,-21.});
            Bike.Helmet->SetFieldOfView(28.f);
            Bike.Helmet->SetWorldLocationAndRotation(Focus+Offset,(-Offset).Rotation());
        }
        if (RigView==11 && Circuit.Settle==0)
        {
            // Known rider-left (red), center (white), rider-right (green) targets.
            auto* Unit=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
            for (int32 I=-1;I<=1;++I)
            {
                auto* Holder=Bike.GetWorld()->SpawnActor<AActor>();
                auto* Rod=NewObject<UStaticMeshComponent>(Holder);
                Holder->SetRootComponent(Rod);
                Holder->SetLifeSpan(4.f);
                Rod->SetStaticMesh(Unit);
                Rod->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Rod->SetCastShadow(false);
                Rod->SetWorldTransform(FTransform(Pose.GetRotation(),R->GetComponentTransform().TransformPosition({-820.,I*276.,103.}),FVector(.24,.43,1.96)));
                auto* Ink=UMaterialInstanceDynamic::Create(R->Backlight,Holder);
                Ink->SetTextureParameterValue(TEXT("Texture"),LoadObject<UTexture>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture")));
                Ink->SetVectorParameterValue(TEXT("Color"),I<0 ? FLinearColor(4,0,0) : I>0 ? FLinearColor(0,4,0) : FLinearColor(4,4,4));
                Rod->SetMaterial(0,Ink);
                Rod->RegisterComponent();
            }
        }
        if (Circuit.Settle==139 && Original)
        {
            Check(!R->HasReplica(),TEXT("Original bike active"));
            UE_LOG(LogTemp,Display,TEXT("Original bike comparison RigView=%d"),RigView);
        }
        if (Circuit.Settle==139 && !Original)
        {
            if (RigView==21 || RigView==22)
            {
                const FVector Pin(-4.54,-2.,15.06);
                const auto T=R->KeyTag->GetRelativeTransform();
                Check(T.TransformPosition(Pin).Equals(Pin,.001),TEXT("fixed tag pin"));
                const FVector TagTip=T.TransformPosition(FVector(-6.47,-7.73,8.27));
                UE_LOG(LogTemp,Display,TEXT("ReplicaTag view=%d tip=%s"),RigView,*TagTip.ToString());
                Check(TagTip.Z>10. && TagTip.Z<16.,TEXT("tag lift"));
            }
            // Signed normal distance between the actual tire vertices and the same lane
            // triangles used by recovery. Excludes the striking shadow at low sun angles.
            TInlineComponentArray<UProceduralMeshComponent*> Meshes(&Bike);
            int32 Tires=0;
            for (auto* M : Meshes)
            {
                const bool IsFront=M->GetAttachParent()==R->FrontWheel.Get();
                if (!IsFront && M->GetAttachParent()!=R->RearWheel.Get()) continue;
                auto* Tread=M->GetProcMeshSection(1);
                if (!Tread) continue;
                double Clearance=1.e6;
                int32 Hits=0;
                const auto Mat=M->GetComponentTransform();
                for (const auto& V : Tread->ProcVertexBuffer)
                {
                    const auto Pm=Mat.TransformPosition(V.Position)*.01;
                    if (Pm.Z>Mat.GetLocation().Z*.01-.275) continue;
                    FireTowerData::Hit SurfaceHit;
                    if (FireTower::Data().Query(Pm.X,Pm.Y,SurfaceHit))
                    {
                        Clearance=FMath::Min(Clearance,(Pm.Z-SurfaceHit.Z)*1000.*SurfaceHit.NZ);
                        ++Hits;
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("ReplicaContact view=%d front=%d mm=%.3f vertices=%d"),RigView,IsFront,Clearance,Hits);
                if (Hits>0) ++Tires;
            }
            Check(Tires==2,TEXT("both r09 tire surfaces sampled"));
            const auto Relative=R->GetComponentTransform().InverseTransformPosition(R->FrontWheel->GetComponentLocation());
            UE_LOG(LogTemp,Display,TEXT("MT07 fit RigView=%d front=%s mph=%d gear=%d signal=%d"),RigView,*Relative.ToString(),R->DisplayedMph,R->DisplayedGear,R->LitSignal);
            Check(R->CheckLighting(RigView==7 || RigView==11,RigView==7 ? -1:RigView==8 ? 1:0,RigView==8),TEXT("MT07 lights"));
        }
    }
    // Park() is engine-off. Exercise the existing lights explicitly on
    // the isolated nighttime survey, alternating dipped and full beams.
    if (FParse::Param(FCommandLine::Get(),TEXT("ExpansionLamps")))
    {
        auto* Rig=Bike.FindComponentByClass<UBikeVisuals>();
        if (!Rig || !Rig->LowBeam || !Rig->HighBeam) { Check(false,TEXT("night rig")); Finish(); return true; }
        const bool High=(Circuit.StopIndex%2)==1;
        Rig->SetLighting(High,0,false,1.f/60,true);
        if (Circuit.Settle==139)
            Check(Rig->LowBeam->IsVisible() && Rig->HighBeam->IsVisible()==High,TEXT("night survey beams"));
    }
    if (++Circuit.Settle==140)
    {
        if (Circuit.StopIndex==0 && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("HalfMoonChecks")))
            CheckHalfMoon(Bike);
        if (Circuit.StopIndex==0 && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("GapChecks")))
            CheckGapArt(Bike);
        if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RanchContacts")))
            RanchContacts(Bike,Circuit.StopIndex);
        const FString Name=FString::Printf(TEXT("District_%02d_%d_%.0f"),Circuit.StopIndex,Pass.SignedRoad,Pass.LocalM);
        UE_LOG(LogTemp,Display,TEXT("Expansion parked %s station=%.3f hour=%.3f eye=%s mirrors=%llu"),
               *Name,Pass.LocalM,CountyClock::Hour(Bike.GetWorld()),*Bike.Helmet->GetComponentLocation().ToString(),Saddle::MirrorFrame);
        FScreenshotRequest::RequestScreenshot(Name,false,false);
    }
    if (Circuit.Settle>144 && !FScreenshotRequest::IsScreenshotRequested())
    {
        Circuit.Waiting=Circuit.Settle=0;
        if (++Circuit.StopIndex==Circuit.Stops.Num())
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
                FParse::Param(FCommandLine::Get(),TEXT("ClayReset"))) TestClayReset(Bike,Pose);
            Finish();
        }
    }
    return true;
}
