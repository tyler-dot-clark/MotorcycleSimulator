// Development only, inside FFireTowerVerification. This is a scripted
// residency exercise. Use the separate MapCLap powered passes for dynamics.
struct FBoundaryStudy
{
    bool Staging=false;
    int32 LapIndex=0, Tick=0, Views=0, Wait=0, Rays=0;
    TFunction<bool()> RejectOld;
    TArray<double> Samples;
};
FBoundaryStudy Boundary;

void BoundaryStudy(AMotorcyclePawn& Bike,float Dt,bool Photos,bool Fault)
{
    auto& B=Boundary;
    const auto& Mesh=FireTower::Data();
    if (Failures || ++B.Wait>16000) { Check(!Failures && B.Wait<=16000,TEXT("boundary timeout or failure")); Finish(); return; }
    if (B.Wait==1)
    {
        // Photo jumps and fault injection supply their own safe and pending
        // poses. Do not let the rider's previous safe pose race that request.
        if (Photos || Fault) Bike.SetActorTickEnabled(false);
        Saddle::EndSurvey();
        if (Saddle::Expansion())
            Check(!Saddle::Generation(2005) && !Saddle::CellBytes(2005),TEXT("target cold"));
        else
            Check(Photos && Saddle::Generation(2005)>0 && Saddle::CellBytes(2005)>0,TEXT("resident control"));
    }
    if (Photos)
    {
        const FVergePass Stops[]={{68,120},{68,508},{68,840},{68,1250},{70,55},{-70,52},{-68,605},{-68,225}};
        const auto Pass=Stops[B.Views];
        const auto* R=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
        if (!R) { Check(false,TEXT("view road")); Finish(); return; }
        const auto P=StudyPoint(Mesh,R->Begin+Pass.LocalM);
        if (!Saddle::PinCells(P,P)) return;
        FTransform Pose;
        if (!FireTower::SpawnOn(R->Edge,Pass.LocalM,Pass.SignedRoad>0 ? 1:-1,Pose))
        { Check(false,TEXT("view spawn"),Pass.LocalM); Finish(); return; }
        Bike.TestRide().Park(Pose);
        Bike.UpdateView(1.f/60,0.f);
        Bike.UpdateEnvironment();
        if (++B.Tick==100)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Expansion_%02d"),B.Views),false,false);
        if (B.Tick>104 && !FScreenshotRequest::IsScreenshotRequested())
        {
            B.Tick=0;
            ++B.Views;
            if (!Saddle::Expansion() || B.Views==UE_ARRAY_COUNT(Stops)) Finish();
        }
        return;
    }
    const auto* R=Saddle::ByRoad(68);
    if (!R || !Saddle::Expansion()) { Check(false,TEXT("missing expansion")); Finish(); return; }
    const FVector Home=StudyPoint(Mesh,R->Begin+160.),RemoteM=StudyPoint(Mesh,R->Begin+820.);
    if (Fault)
    {
        const bool Bad=FParse::Param(FCommandLine::Get(),TEXT("ExpansionBad"));
        const bool Repair=FParse::Param(FCommandLine::Get(),TEXT("ExpansionDamage"));
        const bool Pending=(!Repair && B.Wait==1) || B.Wait>=85;
        const bool Ready=Saddle::PinCells(Home,Home,Pending ? &RemoteM:nullptr);
        FStudyHit H;
        Check(Mesh.Query(Home.X,Home.Y,H),TEXT("home retained"));
        if (B.Wait<85 || Bad || (Repair && !Ready))
            Check(!Saddle::Generation(2005) && Ready!=Pending && !Mesh.Query(RemoteM.X,RemoteM.Y,H),TEXT("invalid or delayed target withheld"),B.Wait);
        if (B.Wait>=85 && Ready && !Bad)
        {
            Check(Saddle::Generation(2005)==1 && Mesh.Query(RemoteM.X,RemoteM.Y,H),TEXT("pending restore"));
            Finish();
        }
        else if (B.Wait>=185 && Bad) Finish();
        return;
    }
    constexpr int32 Out=226, Arm=30, Total=2*(Out+Arm);
    const int32 K=FMath::Min(B.Tick,Total-B.Tick);
    const int32 Sign=B.Tick<Out+Arm ? 1:-1;
    const int32 Branch=69+B.LapIndex%2;
    const auto* Part=K<=Out ? R:Saddle::ByRoad(Branch);
    if (!Part) { Check(false,TEXT("arm missing")); Finish(); return; }
    const double Local=K<=Out ? FMath::Min(R->Length-.03,160.+5.*K) : 5.*(K-Out);
    const double S=Part->Begin+Local;
    auto P=StudyPoint(Mesh,S,.31);
    const FVector F=StudyAxis(Mesh,S,Sign);
    if (!Saddle::PinCells(P,P,nullptr,F*22.))
    {
        Check(false,TEXT("unexpected wait in sweep"),Local);
        return;
    }
    FStudyHit H;
    if (!Mesh.Query(P.X,P.Y,H)) { Check(false,TEXT("deck missing"),Local); return; }
    P.Z=H.Z;
    for (double D:{-.70,.70})
        Check(Mesh.Query(P.X+D*F.X,P.Y+D*F.Y,H) && FMath::Abs(H.Z-P.Z)<.20,TEXT("wheel support"),Local,D);
    Bike.TestRide().Park(FTransform(F.Rotation(),(P+FVector(0,0,.96))*100.));
    Bike.UpdateView(1.f/60,0.f);
    Bike.UpdateEnvironment();
    if (K==132)
    {
        FTransform T;
        const auto Contact=CountySurface::Query(P,F,{});
        Check(Contact.bValid && FireTower::RecoveryTarget(Contact.Road,T) &&
              Saddle::Generation(2005)==1+B.LapIndex,TEXT("fresh recovery"),B.LapIndex);
        if (Sign>0)
        {
            if (B.RejectOld) Check(B.RejectOld(),TEXT("stale recovery on reload"));
            B.RejectOld=[Site=Contact.Road] { FTransform Target; return !FireTower::RecoveryTarget(Site,Target); };
        }
        FHitResult Hit;
        const FVector Up(0,0,20);
        Check(Bike.GetWorld()->LineTraceSingleByChannel(Hit,P*100.+Up,P*100.-Up,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(ExpansionDeck),true,&Bike)) &&
            FMath::Abs(Hit.ImpactPoint.Z-P.Z*100.)<1.,TEXT("Chaos deck"),Local);
        ++B.Rays;
    }
    B.Samples.Add(Dt*1000.);
    if (++B.Tick<=Total) return;
    Check(!Saddle::Generation(2005) && !Saddle::CellBytes(2005) && B.RejectOld && B.RejectOld(),TEXT("released away from target"));
    B.Samples.Sort();
    UE_LOG(LogTemp,Display,TEXT("Expansion sweep lap=%d arm=%d rays=%d resident=%llu processBytes=%llu p99Ms=%.3f worstMs=%.3f"),
        B.LapIndex+1,Branch,B.Rays,Saddle::CellBytes(2005),uint64(FPlatformMemory::GetStats().UsedPhysical),
        B.Samples[B.Samples.Num()*99/100],B.Samples.Last());
    B.Samples.Reset();
    B.Tick=0;
    if (++B.LapIndex==10) Finish();
}
