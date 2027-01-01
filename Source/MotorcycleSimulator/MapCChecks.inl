// Motor Works fixtures for FFireTowerVerification, never read by the ride.
// Distances here are local to the source FC segment, in metres.
struct FMapCCut { uint32 Road; double D; };
FMapCCut MapCCuts[2]={{20,133.591144097},{62,246.423054420}};
int32 MapCReleases=0;

void MapCSurvey(AMotorcyclePawn& Bike)
{
    const auto& Mesh=FireTower::Data();
    int32 Pairs=0,Split=0,Rays=0;
    double WorstMm=0.,StepMm=0.;
    auto Ray=[&](FVector P)
    {
        FCollisionQueryParams Params(SCENE_QUERY_STAT(MapCDeck),true,&Bike);
        const FVector A=P*100.+FVector(0,0,20),B=P*100.-FVector(0,0,20);
        FHitResult H;
        if (!Bike.GetWorld()->LineTraceSingleByChannel(H,A,B,ECC_Visibility,Params) || !H.GetComponent())
        {
            Check(false,TEXT("MapC absent deck collision"),P.X,P.Y);
            return;
        }
        WorstMm=FMath::Max(WorstMm,FMath::Abs(H.ImpactPoint.Z-P.Z*100.)*10.);
        Params.AddIgnoredComponent(H.GetComponent());
        Check(!Bike.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Params),
            TEXT("MapC duplicate collision"),P.X,P.Y);
        ++Rays;
    };
    if (Saddle::IsHymnal())
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("MarginWitness")))
        {
            // Offline seam audit witnesses on the approved deck. The visual
            // experiment must not silently change these contact mismatches.
            struct FWitness { double East,South; bool Sealed; };
            static constexpr FWitness Samples[]={
                {-2557.655373,11032.877477,false},{-2556.758011,11033.445691,true},
                {-2502.114022,11539.554018,false},{-2486.536147,11557.505068,true}
            };
            for (const auto& Test:Samples)
            {
                FVector P(Test.East,Test.South,0.);
                const auto H=CountySurface::Query(P,FVector::ForwardVector,{});
                Check(H.bValid && (Test.Sealed ? H.Kind==Kind::Asphalt && H.Grip==1. :
                    H.Kind==Kind::Gravel && H.Grip==.66),TEXT("Hymnal margin contact drift"),P.X,P.Y);
                P.Z=H.Z;
                Ray(P);
                UE_LOG(LogTemp,Display,TEXT("Margin witness east=%.6f north=%.6f grip=%.2f"),P.X,-P.Y,H.Grip);
            }
        }
        for (const auto& Road:Saddle::Roads())
        {
            for (int32 Sign:{-1,1})
            {
                double Previous=0.;
                for (int32 I=0;Road.Begin+I*.1<Road.End;I++)
                {
                    const double S=Road.Begin+I*.1;
                    auto P=StudyPoint(Mesh,S,.78*Sign);
                    const auto F=StudyAxis(Mesh,S,Sign);
                    const auto H=CountySurface::Query(P,F,{});
                    P.Z=H.Z;
                    FWheelContact Tires;
                    CountySurface::FHit Front,Rear;
                    CountySurface::Sample(P,F,H.Road,Tires,Front,Rear);
                    // The two host cuts are closed. Don't project a wheel beyond the last station.
                    if (Road.Road!=3 && (I<15 || Road.End-S<1.5)) continue;
                    Check(H.bValid && H.Kind==Kind::Asphalt && H.Road.bValid &&
                        Tires.Front && Tires.Rear && Front.Kind==Kind::Asphalt && Rear.Kind==Kind::Asphalt &&
                        Front.Grip==1. && Rear.Grip==1.,TEXT("Bellflower paired support"),S,Sign);
                    if (H.Road.Node!=INDEX_NONE || H.Road.SurfaceRole==FireTowerData::Cap)
                        Check(!H.Road.Recovery,TEXT("No patch recovery"),S);
                    if (Previous) StepMm=FMath::Max(StepMm,1000.*FMath::Abs(P.Z-Previous));
                    Previous=P.Z;
                    if (Front.Road.SurfaceOwner!=Rear.Road.SurfaceOwner) ++Split;
                    if (!(I%13)) Ray(P);
                    ++Pairs;
                }
            }
        }
        Check(Split>0 && WorstMm<2. && StepMm<10.,TEXT("Bellflower seam and normals"),Split,StepMm);
        UE_LOG(LogTemp,Display,TEXT("Bellflower pairs=%d split=%d rays=%d maxMm=%.4f step100mm=%.4f failures=%d"),
            Pairs,Split,Rays,WorstMm,StepMm,Failures);
    }
    else for (const auto& Cut:MapCCuts)
    {
        const auto& Road=*Saddle::ByRoad(Cut.Road);
        const double S=Road.Begin+Cut.D;
        Check(FMath::Abs(StudyPoint(Mesh,S).X+6000.)<.01,TEXT("MapC source crossing"),Cut.D);
        for (int32 Sign:{1,-1})
        {
            double Previous=0.;
            const int32 Before=Split;
            for (int32 I=-100;I<=100;++I)
            {
                const double Station=S+I*.02;
                auto P=StudyPoint(Mesh,Station,Sign*.83);
                const auto F=StudyAxis(Mesh,Station,Sign);
                const auto H=CountySurface::Query(P,F,{});
                P.Z=H.Z;
                FWheelContact Tires;
                CountySurface::FHit Front,Rear;
                CountySurface::Sample(P,F,H.Road,Tires,Front,Rear);
                const auto Lane=[&](const CountySurface::FHit& Q)
                {
                    const auto& L=Q.Road;
                    return Q.bValid && Q.Kind==Kind::Asphalt && Q.Grip==1. && L.bValid && L.RoadId==Cut.Road &&
                        L.SurfaceRole==FireTowerData::Lane && L.Recovery && L.Direction==Sign &&
                        L.SurfaceGeneration>0 && L.SurfaceGeneration==Saddle::Generation(L.SurfaceOwner);
                };
                const double Rise=Front.Z-Rear.Z;
                Check(Lane(H) && Lane(Front) && Lane(Rear) && Tires.Front && Tires.Rear &&
                    FMath::Abs(Tires.SlopeSin-Rise/FMath::Sqrt(FMath::Square(WheelDynamics::WheelbaseM)+Rise*Rise))<1.e-5,
                    TEXT("MapC tire support across seam"),Station,Sign);
                if (I>-100) StepMm=FMath::Max(StepMm,1000.*FMath::Abs(P.Z-Previous));
                Previous=P.Z;
                if (Front.Road.SurfaceOwner!=Rear.Road.SurfaceOwner) ++Split;
                if (!(I%5)) Ray(P);
                ++Pairs;
            }
            Check(Split>Before,TEXT("MapC two live tire owners"),Cut.D,Sign);
            // Probe 10 cm inside and outside the asphalt, then beyond the lip.
            // The narrow paved curb keeps firm grip without granting lane recovery.
            for (double L:{-.1,.1,1.1})
            {
                auto P=StudyPoint(Mesh,S,Sign*(Road.HalfWidth+L));
                const auto H=CountySurface::Query(P,StudyAxis(Mesh,S,Sign),{});
                const auto& Site=H.Road;
                FTransform Target;
                const bool Loose=Cut.Road==20 && L>0.;
                Check(H.bValid && (L>1. ? H.Kind==Kind::Grass && !Site.bValid :
                    Site.bValid && Site.RoadId==Cut.Road && Site.MaterialId==(L<0. ? 1 : Loose ? 2 : 5) &&
                    Site.SurfaceRole==(L<0. ? FireTowerData::Lane : FireTowerData::Shoulder) &&
                    H.Grip==(Loose ? .66:1.) && bool(Site.Recovery)==(L<0.)) &&
                    (L<0. || !FireTower::RecoveryTarget(Site,Target)),TEXT("MapC boundary material and authority"),Cut.D,Sign*L);
                P.Z=H.Z;
                if (L<1.) Ray(P);
            }
        }
    }
    if (Saddle::IsPilot() || Saddle::IsHymnal())
    {
        int32 Work=0;
        for (uint32 I=0;I<Mesh.Faces.size();++I)
        {
            const auto& Info=Saddle::FaceInfo(I);
            if (Info.Role!=2 || Info.Road || Info.Material!=2) continue;
            const auto& Face=Mesh.Faces[I];
            const auto V=[&](uint32 J)
            {
                const auto& K=Mesh.Vertices[J];
                return FVector(K.X,K.Y,K.Z);
            };
            const auto P=(V(Face.A)+V(Face.B)+V(Face.C))/3.;
            const auto H=CountySurface::Query(P,FVector::ForwardVector,{});
            FTransform Target;
            Check(H.bValid && H.Kind==Kind::Gravel && H.Grip==.66 && !H.Road.bValid &&
                !H.Road.Recovery && !FireTower::RecoveryTarget(H.Road,Target),
                TEXT("Private surface acquired public rights"),P.X,P.Y);
            if (!(Work++%131)) Ray(P);
        }
        Check(Work>0,TEXT("Expected private work surfaces"));
        if (Saddle::IsHymnal())
        {
            Check(WorstMm<2.,TEXT("Private ray agreement"),WorstMm);
            UE_LOG(LogTemp,Display,TEXT("Bellflower private faces=%d collision rays=%d"),Work,Rays);
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("CarryCheck")))
        {
            const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("CarryBaseline"));
            const double Top=Legacy ? 191.9151 : 194.1571;
            for (double Y:{-1.85,0.,1.85})
            {
                double Low=1.e6,High=-1.e6,Grade=0.,Previous=0.;
                for (int32 I=-300;I<=300;++I)
                {
                    const double X=.05*I;
                    FVector P(-6976.5+X,7425.+Y,195.);
                    const auto H=CountySurface::Query(P,FVector::ForwardVector,{});
                    Check(H.bValid && !H.Road.bValid && !H.Road.Recovery,TEXT("Carry remains private"),X,Y);
                    Low=FMath::Min(Low,H.Z);
                    High=FMath::Max(High,H.Z);
                    if (I>-300) Grade=FMath::Max(Grade,FMath::Abs(H.Z-Previous)/.05);
                    P.Z=Previous=H.Z;
                    if (FMath::Abs(I)<=110)
                    {
                        Check(FMath::Abs(P.Z-Top)<.0001 && (Legacy || H.Road.MaterialId==6),
                            TEXT("Carry deck profile"),X,Y);
                        if (!Legacy && I%5==0)
                            Ray(P-FVector(X*.0001,Y*.001,0.)); // avoid exact triangle boundary in Chaos
                    }
                    if (!Legacy)
                    {
                        for (double Sign:{-1.,1.})
                        {
                            FWheelContact Tires;
                            CountySurface::FHit Front,Rear;
                            CountySurface::Sample(P,FVector(Sign,0.,0.),{},Tires,Front,Rear);
                            Check(Tires.Front && Tires.Rear && FMath::Abs(Tires.SlopeSin)<.045,
                                TEXT("Carry continuous two-wheel support"),X,Y);
                        }
                    }
                }
                Check(Legacy ? Grade>.60 : Grade<.045,TEXT("Carry bank grade"),Y,Grade);
                UE_LOG(LogTemp,Display,TEXT("Carry offset=%.2f range=%.5f..%.5f grade=%.5f worstRayMm=%.4f"),
                    Y,Low,High,Grade,WorstMm);
            }
            const auto Bed=CountySurface::Query(FVector(-6976.5,7425.,192.),FVector::ForwardVector,{});
            Check(Bed.bValid && FMath::Abs(Bed.Z-191.9151)<.001,TEXT("Carry underdeck bed"),Bed.Z);
            if (FParse::Param(FCommandLine::Get(),TEXT("WaterCheck")))
            {
                Waterfront::FWater Water;
                double River,Creek;
                const FVector Pier(-6976.5,7425.,192.);
                Check(Waterfront::Distances(Pier,River,Creek) && Creek==0. && River>42.,TEXT("Creek audio zone"));
                Check(Waterfront::Sample(Pier,Water) && Water.Id==11 && FMath::Abs(Water.Surface-192.1843)<.002 &&
                    FMath::Abs(Water.Depth-.2692)<.002,TEXT("Shallow column"),Water.Surface,Water.Depth);
                UE_LOG(LogTemp,Display,TEXT("WaterCheck deck=%.5f channel=%.5f bed=%.5f depth=%.5f riverGap=%.2f"),
                    Top,Water.Surface,Bed.Z,Water.Depth,River);
                Check(Waterfront::Distances({-7024.,7425.,190.},River,Creek) && River<2. && Creek>35.,TEXT("River audio zone"));
                Check(!Waterfront::Sample({-6870.,7425.,195.},Water),TEXT("Dry apron"));
                // Ordinary unaddressed ground is not cooked into the visibility
                // corridor. Intersect the actual render sections independently.
                TArray<FVector> BedTriangles,WaterTriangles;
                for (TActorIterator<AActor> It(Bike.GetWorld());It;++It)
                {
                    TInlineComponentArray<UProceduralMeshComponent*> Parts(*It);
                    for (auto* Part:Parts)
                    {
                        if (!Part->Bounds.GetBox().ExpandBy(550.).IsInside(Pier*100.)) continue;
                        for (int Slot=0;Slot<Part->GetNumSections();++Slot)
                        {
                            const auto* MeshPart=Part->GetProcMeshSection(Slot);
                            if (!MeshPart || !MeshPart->bSectionVisible) continue;
                            const auto* Finish=Part->GetMaterial(Slot);
                            const bool Wet=Finish && Finish->GetMaterial()->GetName()==TEXT("M_Waterfront");
                            if (Wet) Check(Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
                                !MeshPart->bEnableCollision,TEXT("Decorative channel"));
                            auto& Vertices=Wet ? WaterTriangles:BedTriangles;
                            const FTransform World=Part->GetComponentTransform();
                            const auto& Ix=MeshPart->ProcIndexBuffer;
                            for (int J=0;J+2<Ix.Num();J+=3)
                            {
                                const FVector A=World.TransformPosition(MeshPart->ProcVertexBuffer[Ix[J]].Position)*.01;
                                if (FVector::DistSquared(A,Pier)>81.) continue;
                                Vertices.Add(A);
                                for (int K=1;K<=2;++K)
                                    Vertices.Add(World.TransformPosition(MeshPart->ProcVertexBuffer[Ix[J+K]].Position)*.01);
                            }
                        }
                    }
                }
                auto OnFace=[](const TArray<FVector>& Triangles,FVector P)
                {
                    for (int J=0;J<Triangles.Num();J+=3)
                        if (FVector::DistSquared(P,FMath::ClosestPointOnTriangleToPoint(
                            P,Triangles[J],Triangles[J+1],Triangles[J+2]))<1.e-6) return true;
                    return false;
                };
                for (int I=-80;I<=80;++I)
                {
                    const double Y=I*.05;
                    FVector P(-6976.5954+.27262*Y,7425.+Y,192.);
                    const auto Soil=CountySurface::Query(P,FVector::RightVector,{});
                    P.Z=Soil.Z;
                    Check(Soil.bValid && !Soil.Road.bValid && !Soil.Road.Recovery && Waterfront::Sample(P,Water) &&
                        Water.Id==11 && FMath::Abs(Soil.Z+Water.Depth-Water.Surface)<.001,TEXT("Independent creek support"),Y,Soil.Z);
                    for (double Sign:{-1.,1.})
                    {
                        FWheelContact Tires;
                        CountySurface::FHit Front,Rear;
                        CountySurface::Sample(P,FVector(.27262,1.,0.).GetSafeNormal()*Sign,{},Tires,Front,Rear);
                        Check(Tires.Front && Tires.Rear && Front.Z<Water.Surface && Rear.Z<Water.Surface,
                            TEXT("Both tires below water"),Y,Sign);
                    }
                    if (I%8==0)
                    {
                        FCollisionQueryParams Params(SCENE_QUERY_STAT(Shallows),true,&Bike);
                        const FVector Surface(P.X,P.Y,Water.Surface);
                        Check(OnFace(BedTriangles,P) && OnFace(WaterTriangles,Surface),
                            TEXT("Rendered bed and water within 1 mm"),Y);
                        Check(!Bike.GetWorld()->LineTraceTestByChannel(Surface*100.+FVector(0,0,6),
                            Surface*100.-FVector(0,0,6),ECC_Visibility,Params),TEXT("No water plane"),Y);
                    }
                }
            }
        }
        const auto* Branch=Saddle::ByRoad(202);
        for (int32 I=0;I<550;++I)
        {
            const double S=Branch->Begin+I+.33;
            for (const double Offset:{-2.,0.,2.})
            {
                auto P=StudyPoint(Mesh,S,Offset);
                const auto H=CountySurface::Query(P,StudyAxis(Mesh,S,1),{});
                Check(H.bValid && H.Road.bValid && (I<8 || (H.Kind==Kind::Gravel && H.Road.RoadId==202 &&
                    FMath::Abs(H.Road.D-I-.33)<.15)),TEXT("Lane address and usable width"),I,Offset);
                P.Z=H.Z;
                if (!(I%8)) Ray(P);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Pilot private faces=%d public width probes=1650 failures=%d"),Work,Failures);
    }
    Check(WorstMm<=2. && StepMm<=3.,TEXT("MapC deck agreement and continuity"),WorstMm,StepMm);
    UE_LOG(LogTemp,Display,TEXT("MapCSurvey pairs=%d split=%d rays=%d maxMm=%.4f step20mm=%.4f failures=%d"),
        Pairs,Split,Rays,WorstMm,StepMm,Failures);
}

// Exercise the real leaf allocator away from both live and safe poses.
// Old pre-release provenance cannot be used for a subsequent recovery.
void MapCCycle(AMotorcyclePawn& Bike,int32 Id,const Saddle::FRoad& RemoteRoad)
{
    const auto& Mesh=FireTower::Data();
    const auto Now=Bike.GetActorLocation()*.01,SafeM=Bike.GetSafePose().GetLocation()*.01;
    const int32 Local=Saddle::Cell(Now);
    const double S=RemoteRoad.Begin+.5*RemoteRoad.Length;
    const auto P=StudyPoint(Mesh,S,.71),F=StudyAxis(Mesh,S,1);
    const int32 Old=Saddle::Generation(Id);
    const uint64 Bytes=Saddle::CellBytes(Id);
    const auto Prior=CountySurface::Query(P,F,{});
    FTransform T;
    Check(Saddle::Cell(P)==Id && Local!=Id && Saddle::Cell(SafeM)==Local && Saddle::PinCells(Now,SafeM) &&
        !Saddle::SetCellLive(Local,false) && Bytes>0 && Old>0 && FireTower::RecoveryTarget(Prior.Road,T),
        TEXT("MapC release staging"),Id,Local);
    if (Failures) return;
    FStudyHit H;
    Check(Saddle::SetCellLive(Id,false) && !Saddle::Generation(Id) && !Saddle::CellBytes(Id) &&
        !Mesh.Query(P.X,P.Y,H) && !FireTower::RecoveryTarget(Prior.Road,T) &&
        Mesh.Query(Now.X,Now.Y,H),TEXT("MapC distant release while supported"),Id);
    Check(Saddle::PinCells(Now,SafeM,&P) && !Saddle::SetCellLive(Id,false) &&
        Saddle::Generation(Id)>Old && Saddle::CellBytes(Id)==Bytes && !FireTower::RecoveryTarget(Prior.Road,T),
        TEXT("MapC pending pin and stale generation rejection"),Id);
    const auto Fresh=CountySurface::Query(P,F,{});
    Check(Fresh.bValid && Fresh.Z==Prior.Z && Fresh.Road.RoadId==Prior.Road.RoadId &&
        FireTower::RecoveryTarget(Fresh.Road,T),TEXT("MapC reconstructed contact"),Id);
    if (!Failures) ++MapCReleases;
    UE_LOG(LogTemp,Display,TEXT("MapCCycle id=%d bytes=%llu gen=%d->%d failures=%d"),Id,Bytes,Old,Saddle::Generation(Id),Failures);
}

// One uninterrupted manual launch, departure onto the loose verge, rejoin,
// full stop within J023 and clutch restart. The path only supplies bar input.
void MapCDrive(AMotorcyclePawn& Bike,float Dt)
{
    auto& R=Bike.TestRide();
    auto& D=Course;
    auto& C=D.Input;
    const bool H=Saddle::IsHymnal();
    const auto& A=*Saddle::ByRoad(H ? 1:20);
    const auto& B=*Saddle::ByRoad(H ? 2:61);
    if (!D.Ticks)
    {
        FTransform Pose;
        if (!FireTower::SpawnOn(A.Edge,A.Length-135.,1,Pose))
        {
            Check(false,TEXT("MapC drive spawn"));
            return;
        }
        R.Reset(Pose);
        R.Manual.Reset();
        C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
        C.Sequence=1;
        C.SampleTimeSeconds=FPlatformTime::Seconds();
        D.Events.Accept(C,C.SampleTimeSeconds,true);
        for (int32 I=-540;I<=100;++I)
        {
            const double M=I*.25;
            const double L=H ? .9 : .975+(A.HalfWidth+.42-.975)*(FMath::SmoothStep(-124.,-84.,M)-FMath::SmoothStep(-66.,-26.,M));
            D.Path.Add(StudyPoint(FireTower::Data(),(I<0 ? A.End:B.Begin)+M,L));
        }
    }
    float Distance=0.f;
    for (int32 Batch=0;Batch<42 && !Failures && D.Stopped<12;++Batch)
    {
        const FVector P=Bike.GetActorLocation()*.01;
        while (D.Index+1<D.Path.Num() && FVector::DistSquared2D(P,D.Path[D.Index+1])<=FVector::DistSquared2D(P,D.Path[D.Index])) ++D.Index;
        const auto Look=D.Path[FMath::Min(D.Index+14,D.Path.Num()-1)]-P;
        const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
        C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
        const double T=SaddleElapsed,V=R.GetSignedSpeedKmh()/3.6;
        if (++D.Ticks==10) D.Events.Buttons(2,FPlatformTime::Seconds());
        SaddleElapsed+=1./60.;
        const bool Brake=D.Index>=(bSaddleRestarted ? 620:533);
        const double Slip=FMath::Clamp(.56-.09*FMath::Max(0.,V-2.3),.20,.56);
        C.Clutch=Brake ? 1.f : float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),Slip));
        C.Throttle=Brake || T<.4 ? 0.f : float(FMath::Clamp(.12+(3.6-V)*.15,0.,.30));
        C.RearBrake=Brake ? .25f : T<1.2 ? .2f : float(FMath::Clamp((V-3.75)*.36,0.,.38));
        C.FrontBrake=Brake ? .32f:0.f;
        Distance+=R.Advance(1.f/60,C,&D.Events);
        const auto& Site=R.CountyPose;
        const auto& W=R.Wheels();
        Check(T<90. && (T<7. || Brake || V>.1) && Site.bValid && Site.Direction==1 && !R.IsFallen() &&
            W.Front.bContact && W.Rear.bContact && FVector::Dist2D(P,D.Path[D.Index])<1.5,TEXT("MapC powered contact"),D.Index,V);
        const auto Before=Bike.GetSafePose();
        Bike.TrackRecovery();
        if (Site.Node!=INDEX_NONE || !Site.Recovery)
            Check(Before.Equals(Bike.GetSafePose(),.01),TEXT("MapC protected safe pose"),D.Index);
        if (Site.Node!=INDEX_NONE)
            Check(Site.Node==Saddle::JunctionNode(H ? 7007:23) && Site.Edge==A.Edge && !Site.Recovery,
                TEXT("MapC approach memory"),D.Index,Site.Edge);
        if (R.FrontPatch.Kind==Kind::Gravel && R.RearPatch.Kind==Kind::Gravel && Site.SurfaceRole==FireTowerData::Shoulder)
        {
            const double Grip=.66*R.WheelSetup().LooseGrip;
            Check(FMath::Abs(W.Front.SurfaceGrip-Grip)<.0001 && FMath::Abs(W.Rear.SurfaceGrip-Grip)<.0001,
                TEXT("MapC powered gravel grip"),W.Front.SurfaceGrip,W.Rear.SurfaceGrip);
            ++D.Outward;
        }
        if (D.Outward && W.Front.SurfaceGrip==1. && W.Rear.SurfaceGrip==1. && Site.Recovery && Site.Edge==A.Edge) ++D.Inbound;
        D.Stopped=Brake && FMath::Abs(R.GetSignedSpeedKmh())<.1 ? D.Stopped+1:0;
        if (D.Stopped>=12 && !bSaddleRestarted)
        {
            Check(Site.Node==Saddle::JunctionNode(H ? 7007:23) && R.Shaft().bRunning && (H || (D.Outward && D.Inbound)),
                TEXT("MapC gravel and junction stop"),D.Index,D.Outward);
            bSaddleRestarted=true;
            SaddleElapsed=0.;
            D.Stopped=0;
        }
    }
    Bike.UpdateView(Dt,Distance);
    Bike.UpdateEnvironment();
    if (!Failures && D.Stopped<12) return;
    Check(bSaddleRestarted && R.CountyPose.Edge==B.Edge && R.CountyPose.Recovery && D.Stopped>=12 &&
        R.CountyPose.D>17. && R.Shaft().bRunning,TEXT("MapC manual restart onto FC-0061"),R.CountyPose.D);
    UE_LOG(LogTemp,Display,TEXT("MapCDrive ticks=%d gravel=%d rejoin=%d restart=%d end=%.3f failures=%d"),
        D.Ticks,D.Outward,D.Inbound,int32(bSaddleRestarted),R.CountyPose.D,Failures);
    if (!Failures && !H) MapCCycle(Bike,1906,*Saddle::ByRoad(19));
    Bike.SetActorTickEnabled(true);
    Phase=2;
}

// Automation only. Stage on the existing carry, then advance the normal
// manual drivetrain with bar and clutch input, without road or reset rights.
void CarryPass(AMotorcyclePawn& Bike,double Sign,bool Under=false)
{
    auto& R=Bike.TestRide();
    const FVector Origin(Under ? -6976.5954:-6976.5,7425.,Under ? 192.:195.);
    const FVector F=Under ? FVector(.27262,1.,0.).GetSafeNormal()*Sign : FVector(Sign,0.,0.);
    const double Target=Under ? 3.8:15.;
    FVector Start=Origin-F*(Under ? 4.5:18.);
    Start.Z=CountySurface::Query(Start,F,{}).Z+.96;
    R.Reset(FTransform(F.Rotation(),Start*100.));
    R.Manual.Reset();
    FRiderCommands C{};
    FRiderBuffer Events{};
    C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
    C.Sequence=1;
    C.SampleTimeSeconds=FPlatformTime::Seconds();
    Events.Accept(C,C.SampleTimeSeconds,true);
    double Along=-18.,Peak=0.;
    int32 OnDeck=0;
    for (int32 I=0;I<1200 && !Failures && Along<Target;++I)
    {
        const auto P=Bike.GetActorLocation()*.01;
        const double V=R.GetSignedSpeedKmh()/3.6,T=I/60.;
        const FVector Look=Origin+F*((P-Origin).Dot(F)+4.)-P;
        C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(
            2.*Look.Dot(Bike.GetActorRightVector())*WheelDynamics::WheelbaseM/Look.SizeSquared2D())));
        if (I==10) Events.Buttons(2,FPlatformTime::Seconds());
        C.Clutch=float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),.50));
        C.Throttle=T<.4 ? 0.f : float(FMath::Clamp(.12+(3.3-V)*.15,0.,.30));
        C.RearBrake=T<1.2 ? .2f : float(FMath::Clamp((V-3.45)*.36,0.,.38));
        R.Advance(1.f/60,C,&Events);
        Along=(P-Origin).Dot(F);
        Peak=FMath::Max(Peak,V);
        if (Under)
        {
            Check(R.Wheels().Front.bContact && R.Wheels().Rear.bContact && !R.IsFallen() && !R.IsBlocked() &&
                !R.CountyPose.bValid && P.Z<193.45 && FMath::Abs(((P-Origin)^F).Z)<.55,
                TEXT("Powered creek support"),Along,P.Z);
            continue;
        }
        if (R.FrontPatch.Road.MaterialId==6 && R.RearPatch.Road.MaterialId==6) ++OnDeck;
        Check(R.Wheels().Front.bContact && R.Wheels().Rear.bContact && !R.IsFallen() && !R.IsBlocked() &&
            !R.CountyPose.bValid && FMath::Abs(P.Y-7425.)<.6,TEXT("Powered carry support"),Along,V);
    }
    if (Under)
    {
        Check(Along>=Target && R.Shaft().bRunning,TEXT("Complete underpass"),Along);
        UE_LOG(LogTemp,Display,TEXT("WaterCheck powered under sign=%.0f end=%.3f peakMps=%.2f failures=%d"),Sign,Along,Peak,Failures);
        return;
    }
    Check(Along>=Target && OnDeck>80 && R.Shaft().bRunning,TEXT("Complete carry pass"),Along,OnDeck);
    UE_LOG(LogTemp,Display,TEXT("Carry powered sign=%.0f end=%.3f bothOnDeck=%d peakMps=%.2f failures=%d"),
        Sign,Along,OnDeck,Peak,Failures);
}

#include "PaddlesChecks.inl"

void MapCCheck(AMotorcyclePawn& Bike,float Dt)
{
    if (Frame<60) return;
    const bool H=Saddle::IsHymnal();
    if (H && !Phase)
    {
        if (!Saddle::ByRoad(3)) { Check(false,TEXT("Need active lane")); Finish(); return; }
        Bike.SetActorTickEnabled(false);
        Check(!Saddle::PlaceRoad(TEXT("place:motor_works")) && !Saddle::PlaceRoad(TEXT("place:canoe_landing")) &&
            Bike.TestRide().CountyPose.RoadId==1,TEXT("Bellflower independent entry"));
        MapCCuts[0]={2,158.93579};
        MapCCuts[1]={3,120.};
        MapCSurvey(Bike);
        Saddle::EndSurvey();
        Phase=1;
    }
    if (!H && (!Saddle::IsNetwork() || !Saddle::ByRoad(19) || !Saddle::ByRoad(20) ||
        !Saddle::ByRoad(61) || !Saddle::ByRoad(62) || Frame>3000))
    {
        Check(false,TEXT("MapC needs Motor Works and bounded runtime"));
        Finish();
        return;
    }
    if (!Phase)
    {
        Bike.SetActorTickEnabled(false);
        const auto& Start=Bike.TestRide().CountyPose;
        Check(Start.bValid && Start.RoadId==19 && Start.Direction==-1 && Start.Recovery &&
            Saddle::SurveyActive(),TEXT("MapC Workshop departure with -FireTowerDown -SaddleCheck"));
        if (Saddle::IsPilot())
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("PaddlesCheck"))) PaddlesSurvey(Bike);
            const auto* East=Saddle::ByRoad(201);
            const auto* Branch=Saddle::ByRoad(202);
            if (!East || !Branch) { Check(false,TEXT("Missing pilot edges")); Finish(); return; }
            MapCCuts[1]={East->Road,MapCCuts[1].D-Saddle::ByRoad(62)->Length};
            Check(East->SourceId==256 && Branch->SourceId==257 &&
                Branch->StartNode==East->StartNode && Branch->StartNode==Saddle::ByRoad(62)->EndNode,
                TEXT("Pilot topology and wide keys"));
            const auto& Data=FireTower::Data();
            if (FParse::Param(FCommandLine::Get(),TEXT("WideProof")))
            {
                const uint32 Slots[]={20,21,201,202}, Keys[]={1,255,256,257};
                for (int32 I=0;I<4;++I)
                {
                    const auto* Segment=Saddle::ByRoad(Slots[I]);
                    const double Mid=Segment->Begin+Segment->Length*.5;
                    const auto Hit=CountySurface::Query(StudyPoint(Data,Mid,.3),StudyAxis(Data,Mid,1),{});
                    FTransform Reset;
                    Check(Segment->SourceId==Keys[I] && Segment->Edge!=INDEX_NONE &&
                        Hit.bValid && Hit.Road.bValid && Hit.Road.RoadId==Slots[I] &&
                        FireTower::RecoveryTarget(Hit.Road,Reset),TEXT("Wide source ID"),Slots[I],Keys[I]);
                    UE_LOG(LogTemp,Display,TEXT("WideProof key=%u slot=%u contact=%u failures=%d"),
                        Keys[I],Slots[I],uint32(Hit.Road.RoadId),Failures);
                }
            }
            for (int32 J=0;J<=2400;++J)
            {
                const double D=J*.24, Station=Branch->Begin+D;
                const auto P=StudyPoint(Data,Station,.57);
                const auto F=StudyAxis(Data,Station,1);
                const auto Q=CountySurface::Query(P,F,{});
                Check(Q.bValid && Q.Road.bValid && (D<7.5 || (Q.Kind==Kind::Gravel && Q.Road.RoadId==202)),
                    TEXT("Pilot tie and gravel contact"),D);
                if (J%25==0 && D>=12. && D<550.)
                {
                    FTransform Reset;
                    Check(Q.Road.Recovery && FireTower::RecoveryTarget(Q.Road,Reset),TEXT("Pilot recovery"),D);
                }
                if (D>568.) Check(!Q.Road.Recovery,TEXT("No reset on turning pad"),D);
            }
            UE_LOG(LogTemp,Display,TEXT("Pilot checked approach and 2401 lane probes"));
        }
        MapCSurvey(Bike);
        if (Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("CarryCheck")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("CarryBaseline")))
        {
            const FTransform Workshop=Bike.GetActorTransform();
            for (double Sign:{-1.,1.}) if (!Failures) CarryPass(Bike,Sign);
            if (FParse::Param(FCommandLine::Get(),TEXT("WaterCheck")))
                for (double Sign:{-1.,1.}) if (!Failures) CarryPass(Bike,Sign,true);
            // Release tests below require the original workshop cell to be local.
            Bike.TestRide().Reset(Workshop);
        }
        Saddle::EndSurvey();
        if (!Failures) MapCCycle(Bike,1905,*Saddle::ByRoad(61));
        if (Saddle::IsPilot() && !Failures) MapCCycle(Bike,1805,*Saddle::ByRoad(202));
        Phase=1;
    }
    if (Phase==1 && !Failures) MapCDrive(Bike,Dt);
    if (Failures) { Finish(); return; }
    if (Phase==1) return;

    auto& R=Bike.TestRide();
    if (Phase==6)
    {
        if (++Wait<10 || ((Bike.bRecover || Bike.PendingStation!=INDEX_NONE) && Wait<300)) return;
        const auto& Home=R.CountyPose;
        Check(!Bike.bRecover && Bike.PendingStation==INDEX_NONE && !R.IsFallen() && !R.Shaft().bRunning &&
            R.Wheels().Front.bContact && R.Wheels().Rear.bContact && Home.bValid && Home.Recovery &&
            Home.RoadId==(H ? 1:19) && Home.Direction==(H ? 1:-1) && FVector::Dist(Bike.Start.GetLocation(),Bike.GetActorLocation())<50.,
            TEXT("MapC Home after remote recovery"),Home.D,Home.RoadId);
        UE_LOG(LogTemp,Display,TEXT("MapCHome road=%d station=%.4f dir=%d failures=%d"),
            int32(Home.RoadId),Home.D,Home.Direction,Failures);
        if (H)
        {
            UE_LOG(LogTemp,Display,TEXT("Bellflower checks recoveries=%d failures=%d"),Recoveries,Failures);
            Finish(); return;
        }
        UE_LOG(LogTemp,Display,TEXT("MapCCheck crossings=%d recoveries=%d junction=%d shoulder=%d releases=%d failures=%d"),
            int32(UE_ARRAY_COUNT(MapCCuts)),Recoveries,int32(bSaddleRestarted),int32(Course.Outward && Course.Inbound),MapCReleases,Failures);
        Finish();
        return;
    }
    const auto& Cut=MapCCuts[Recoveries/2];
    const int32 Sign=Recoveries%2 ? -1:1;
    if (Phase==2)
    {
        FTransform Pose;
        if (!FireTower::SpawnOn(Saddle::ByRoad(Cut.Road)->Edge,Cut.D,Sign,Pose))
        {
            Check(false,TEXT("MapC crash staging"),Cut.D,Sign);
            Finish();
            return;
        }
        R.Park(Pose);
        Wait=0;
        Phase=3;
        return;
    }
    if (++Wait<10) return;
    if (Phase==3)
    {
        Bike.TrackRecovery();
        Safe=Bike.GetSafePose().GetLocation();
        Check(FVector::Dist(Safe,Bike.GetActorLocation())<50.,TEXT("MapC safe seam pose"),Cut.D,Sign);
        R.Transfer(Bike.GetActorTransform(),true,TEXT("MapCCrash"));
        Wait=0;
        Phase=4;
        return;
    }
    if (Phase==4)
    {
        Check(R.IsCrashed() && !R.IsStranded() && Safe.Equals(Bike.GetSafePose().GetLocation(),.1) &&
            (H ? !Saddle::SetCellLive(2309,false) && (Cut.Road!=2 || !Saddle::SetCellLive(2209,false)) :
                !Saddle::SetCellLive(1905,false) && !Saddle::SetCellLive(1906,false)),TEXT("MapC crash pin"),Cut.D,Sign);
        Bike.RequestRecovery();
        Wait=0;
        Phase=5;
        return;
    }
    if (Bike.bRecover && Wait<300) return;
    const auto& Site=R.CountyPose;
    Check(!Bike.bRecover && !R.IsFallen() && !R.Shaft().bRunning && FVector::Dist(Safe,Bike.GetActorLocation())<50. &&
        R.Wheels().Front.bContact && R.Wheels().Rear.bContact && Site.bValid && Site.RoadId==Cut.Road &&
        FMath::Abs(Site.D-Cut.D)<.5 && Site.Direction==Sign,TEXT("MapC seam recovery"),Site.D,Cut.D);
    UE_LOG(LogTemp,Display,TEXT("MapCRecovery case=%d road=%d station=%.4f dir=%d failures=%d"),
        Recoveries,int32(Site.RoadId),Site.D,Site.Direction,Failures);
    if (++Recoveries<4) { Phase=2; return; }
    Bike.RequestStation(true);
    Wait=0;
    Phase=6;
}

double LandPrevious=0.;
TArray<double> LandTimes;
// Development helmet poses. Source FC stations, never used to steer.
double WaterGame=0.,WaterRender=0.,WaterGpu=0.;
// Heavy inventory, never active on a pacing run or user ride. Report actual
// bindings on registered render components, separate from visibility evidence.
void FarmAssets(UWorld* World,int32 LensIndex)
{
    TMap<FString,int32> Counts,Seen;
    TSet<UMaterialInterface*> Bound;
    for (TObjectIterator<UMeshComponent> It;It;++It)
    {
        if (!It->IsRegistered() || !It->IsVisible() || It->GetWorld()!=World || !It->IsRenderStateCreated()) continue;
        auto* SM=Cast<UStaticMeshComponent>(*It);
        auto* Batch=Cast<UInstancedStaticMeshComponent>(*It);
        const int32 N=Batch ? Batch->GetInstanceCount() : 1;
        if (N<=0) continue;
        const FString Mesh=SM && SM->GetStaticMesh() ? SM->GetStaticMesh()->GetOutermost()->GetName():TEXT("procedural");
        for (int32 Slot=0;Slot<It->GetNumMaterials();++Slot)
        {
            auto* MI=It->GetMaterial(Slot);
            if (!MI) continue;
            while (auto* MID=Cast<UMaterialInstanceDynamic>(MI))
            {
                if (!MID->Parent) break;
                MI=MID->Parent;
            }
            const auto Name=MI->GetOutermost()->GetName();
            if (!Name.StartsWith(TEXT("/Game/ArtLab/")) && !Name.Contains(TEXT("M_Farm3E")) &&
                !Name.Contains(TEXT("M_Roadside")) && !Mesh.StartsWith(TEXT("/Game/ArtLab/"))) continue;
            const FString Key=Mesh+TEXT(" material=")+Name;
            Counts.FindOrAdd(Key)+=N;
            if (It->WasRecentlyRendered(.12f)) Seen.FindOrAdd(Key)+=N;
            if (Bound.Contains(MI)) continue;
            Bound.Add(MI);
            TArray<UTexture*> Textures;
            MI->GetUsedTextures(Textures);
            for (auto* Tex:Textures)
                if (Tex) UE_LOG(LogTemp,Display,TEXT("FarmBound material=%s texture=%s"),*Name,*Tex->GetOutermost()->GetName());
        }
    }
    for (const auto& K:Counts)
        UE_LOG(LogTemp,Display,TEXT("FarmDraw mesh=%s instances=%d recentComponentInstances=%d witness=%d"),*K.Key,K.Value,Seen.FindRef(K.Key),LensIndex);
}

TArray<FString> StandViews06;
int32 StandPinWait=0;
bool bStandHighBeam=false;
double StandHour=0.;
void MapCViews(AMotorcyclePawn& Bike)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (FParse::Param(FCommandLine::Get(),TEXT("TreeSweep")))
    {
        if (Frame<20) return;
        int32 Errors=0;
        FVector Eye;
        if (!SaddleWoods::TreeStop06(View,Eye,Wait==4,Errors))
        {
            Check(!Errors && View>1,TEXT("Tree cell return and instance pairing"),View,Errors);
            Finish();
            return;
        }
        if (!Wait)
        {
            Bike.SetActorTickEnabled(false);
            Bike.TestRide().Park(FTransform(FRotator::ZeroRotator,Eye*100.));
        }
        Bike.UpdateView(1.f/60,0.f);
        Bike.UpdateEnvironment();
        if (++Wait==5) { ++View; Wait=0; }
        return;
    }
#endif
    struct FSiteView { uint32 Road; double Local; int32 Sign; };
    static constexpr FSiteView Sites[]={
        {19,323.54,-1},{19,313.,1},{19,35.,-1},{20,115.,1},{20,410.,1},
        {61,180.,1},{22,175.,1},{63,113.,1},{21,459.,1},{62,220.,1},
        {62,698.,1},{18,45.,-1},{65,145.,1},{68,145.,1}
    };
    if (Frame<20) return;
    FSiteView Site=Sites[View];
    double ReviewYaw=0.;
    const bool Living=FParse::Param(FCommandLine::Get(),TEXT("LivingViews"));
    const bool Margins=Living && FParse::Param(FCommandLine::Get(),TEXT("MarginViews"));
    const bool Carry=Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("CarryViews"));
    const bool Shore=Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("WaterViews"));
    const bool Shop=Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("PaddlesViews"));
    const bool Tour=Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("FarmViews"));
    const bool Survey06=Tour && FParse::Param(FCommandLine::Get(),TEXT("StandViews"));
    const bool LightSurvey=Survey06 && FParse::Param(FCommandLine::Get(),TEXT("LightingViews"));
    if (Survey06 && StandViews06.IsEmpty())
    {
        if (!FFileHelper::LoadFileToStringArray(StandViews06,*(FPaths::ProjectSavedDir()/TEXT("Automation/StandViews.txt"))) ||
            StandViews06.IsEmpty() || StandViews06.Num()>int32(UE_ARRAY_COUNT(Sites)))
        {
            Check(false,TEXT("Stand view input")); Finish(); return;
        }
    }
    const bool CrownViews=Tour && FParse::Param(FCommandLine::Get(),TEXT("TreeStreakViews"));
    // One locked woodland comparison, independent of the saved clock and
    // of how long the editor takes to load or prepare the detail window.
    const bool DawnVerge=Tour && FParse::Param(FCommandLine::Get(),TEXT("VergeDawn"));
    if (DawnVerge)
    {
        View=5;
        if (!Wait) CountyClock::Seek(Bike.GetWorld(),6.5);
    }
    const bool Air=Tour && FParse::Param(FCommandLine::Get(),TEXT("FarmAir"));
    const bool Barn=Tour && FParse::Param(FCommandLine::Get(),TEXT("FarmBarn"));
    const bool Fields=Tour || (Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("CropViews")));
    // Park clear of the subject and examine seams from a low oblique
    // inspection camera as well as the unaltered helmet on both roads.
    struct FInspection { double Along,Right,Height,Yaw,Pitch; };
    static constexpr FInspection Lens[]={
        {234.,1.3,1.52,28.,-11.},{11.,-1.3,1.52,-28.,-11.},
        {18.,-1.3,1.52,0.,-12.},{3.6,1.25,1.51,22.,-16.},
        {4.,3.8,.60,24.,-9.},{10.,2.,.49,-18.,-8.},{8.,-1.8,.65,18.,-11.},
        {},{531.,1.35,1.51,7.,-12.},{534.,2.1,.51,7.,-8.},
        {548.,4.1,.51,4.,-7.},{553.,-1.,1.51,-23.,-16.},
        {553.,5.,.53,9.,-7.},{545.,-.75,1.51,0.,-13.}
    };
    static_assert(UE_ARRAY_COUNT(Lens)==UE_ARRAY_COUNT(Sites));
    if (Saddle::IsPilot() && Site.Road==62 && Site.Local>Saddle::ByRoad(62)->Length)
        Site={201,Site.Local-Saddle::ByRoad(62)->Length,Site.Sign};
    if (Living)
    {
        // TR-07 local metres. Stage the bike on its normal side of the lane.
        // A second view of the same return pose checks the proposed hay glimpse.
        static constexpr FSiteView Lane[]={
            {3,77.,1},{3,178.,1},{3,262.,1},{3,320.,1},{3,404.,1},{3,459.,1},{3,526.,1},
            {3,531.,-1},{3,520.,-1},{3,490.,-1},{3,490.,-1},{3,353.,-1},{3,240.,-1},{3,142.,-1}
        };
        static constexpr double Look[]={-32.,35.,24.,0.,38.,0.,0.,0.,28.,0.,29.,0.,-32.,39.};
        static_assert(UE_ARRAY_COUNT(Lane)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(Look)==UE_ARRAY_COUNT(Lane));
        if (!Saddle::IsHymnal() || !Saddle::ByRoad(3))
        {
            Check(false,TEXT("Living views require active Hymnal"));
            Finish(); return;
        }
        Site=Lane[View];
        ReviewYaw=Look[View];
        if (Margins)
        {
            Site=View==0 ? FSiteView{1,175.,1} : View==1 ? FSiteView{2,48.,-1} :
                FSiteView{3,View<7 ? 23. : 526.,View==2 || View==5 || View==6 || View>=10 ? -1 : 1};
            ReviewYaw=0.;
        }
        else if (FParse::Param(FCommandLine::Get(),TEXT("StandViews")))
        {
            static constexpr double Along[]={385.,404.,420.,430.,440.,445.72,452.,460.,472.,486.,526.,520.,490.,142.};
            static_assert(UE_ARRAY_COUNT(Along)==UE_ARRAY_COUNT(Lane));
            Site=FSiteView{3,Along[View],View<11 ? 1 : -1};
            ReviewYaw=View==1 ? 38. : View==11 ? 28. : View==12 ? 29. : View==13 ? 39. : 0.;
        }
        else if (FParse::Param(FCommandLine::Get(),TEXT("DogwoodViews")))
        {
            // Same road, both directions. Pan across the leading rank as
            // well as looking ahead. Inspection stations never place trees.
            static constexpr double Along[]={310.,320.,320.,320.,330.,335.,404.,526.,520.,512.,512.,512.,490.,142.};
            static constexpr double Right[]={-32.,0.,-46.,18.,30.,-42.,38.,0.,28.,0.,-28.,40.,29.,39.};
            static_assert(UE_ARRAY_COUNT(Along)==UE_ARRAY_COUNT(Lane) && UE_ARRAY_COUNT(Right)==UE_ARRAY_COUNT(Lane));
            Site=FSiteView{3,Along[View],View<8 ? 1 : -1};
            ReviewYaw=Right[View];
        }
        else if (FParse::Param(FCommandLine::Get(),TEXT("WoodViews")))
        {
            static constexpr double Along[]={342.,365.,380.,395.,404.,404.,404.,404.,415.,434.,480.,531.,512.,432.};
            static constexpr double Right[]={38.,38.,38.,38.,0.,30.,38.,46.,38.,38.,0.,0.,0.,0.};
            static_assert(UE_ARRAY_COUNT(Along)==UE_ARRAY_COUNT(Lane) && UE_ARRAY_COUNT(Right)==UE_ARRAY_COUNT(Lane));
            Site=FSiteView{3,Along[View],View<12 ? 1 : -1};
            ReviewYaw=Right[View];
        }
    }
    else if (Saddle::IsHymnal())
    {
        static constexpr FSiteView H[]={
            {1,175.,1},{1,222.,1},{2,48.,-1},{2,23.,-1},{3,45.,1},{3,99.,1},
            {3,197.,1},{3,287.,1},{3,415.,1},{3,454.,1},{3,500.,1},{3,531.,1},{3,164.,-1},{3,34.,-1}
        };
        static constexpr double Yaw[]={0.,0.,0.,0.,0.,-37.,52.,60.,43.,0.,-49.,0.,22.,0.};
        Site=H[View];
        ReviewYaw=Yaw[View];
        if (!Saddle::ByRoad(3)) Site={1,90.+View*24.,1};
    }
    else if (Carry || Shore || Shop)
    {
        Site={63,View==12 ? 127. : 113.,View==13 ? -1 : 1};
    }
    else if (Tour)
    {
        static constexpr FSiteView Route[]={
            {201,19.,-1},{202,11.,-1},{202,83.,1},{202,142.,-1},
            {202,365.,1},{202,407.,-1},{202,581.,1},{202,515.,-1},
            {19,285.,-1},{20,115.,1},{63,97.,1},{63,113.,-1},{64,90.,1},{19,270.,1}
        };
        static constexpr double Look[]={27.,0.,-46.,-33.,-37.,52.,-26.,15.,0.,0.,-15.,22.,0.,0.};
        static constexpr FSiteView Branches[]={
            {18,65.,1},{18,112.,-1},{65,69.,1},{65,134.,-1},{68,82.,1},{68,141.,-1},
            {21,228.,1},{21,340.,-1},{62,110.,1},{22,117.,1},{22,151.,-1},
            {61,99.,1},{61,94.,-1},{64,157.,-1}
        };
        static_assert(UE_ARRAY_COUNT(Branches)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(Route)==UE_ARRAY_COUNT(Sites));
        const bool Alternate=FParse::Param(FCommandLine::Get(),TEXT("FarmBranches"));
        Site=Alternate ? Branches[View] : Route[View];
        ReviewYaw=Alternate ? 0. : Look[View];
        if (Air || FParse::Param(FCommandLine::Get(),TEXT("FarmNodes")))
        {
            static constexpr FSiteView Nodes[]={
                {19,24.,-1},{20,427.,1},{61,193.,1},{21,469.,1},{22,196.,1},{62,104.,1},
                {19,308.,1},{63,113.,1},{64,193.,1},{202,57.,1},{202,132.,-1},
                {202,376.,1},{202,539.,1},{202,579.,1}
            };
            Site=Nodes[View];
            ReviewYaw=View==9?-53.:View==10?46.:View==11?-60.:View==12?-49.:0.;
        }
        if (Barn) { Site={202,410.,1}; ReviewYaw=0.; }
        if (FParse::Param(FCommandLine::Get(),TEXT("RoadsideViews")))
        {
            // Park on the riding surface and turn the ordinary rider's gaze.
            static constexpr FSiteView Verge[]={
                {19,296.,-1},{19,296.,-1},{19,248.,-1},{19,103.,-1},
                {20,115.,1},{202,142.,-1},{202,365.,1},{202,515.,-1},
                {63,44.,1},{63,86.,1},{63,113.,1},{63,127.,1},{63,127.,-1},{63,78.,-1}
            };
            static constexpr double Glance[]={-65.,0.,54.,0.,0.,-53.,-37.,15.,0.,0.,0.,0.,0.,36.};
            static_assert(UE_ARRAY_COUNT(Verge)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(Glance)==UE_ARRAY_COUNT(Sites));
            Site=Verge[View];
            ReviewYaw=Glance[View];
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("FarmFittings"))) ReviewYaw=0.;
        if (CrownViews)
        {
            // Settle on the gravel pad first. Then move the test rider along
            // the surveyed lane, pan across the same stand and retrace it.
            static constexpr FSiteView CrownPath[]={
                {202,561.,1},{202,539.,1},{202,92.,1},{19,296.,-1},
                {202,554.,1},{202,557.,1},{202,560.,1},{202,563.,1},
                {202,563.,1},{202,563.,1},{202,563.,1},
                {202,560.,1},{202,557.,1},{202,554.,1}
            };
            static constexpr double Head[]={-34.,0.,-24.,0.,-20.,-24.,-28.,-34.,-46.,-55.,-34.,-28.,-24.,-20.};
            static_assert(UE_ARRAY_COUNT(CrownPath)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(Head)==UE_ARRAY_COUNT(Sites));
            Site=CrownPath[View];
            ReviewYaw=Head[View];
            if (View>=5)
            {
                const double T=FMath::Clamp(double(Wait)/60.,0.,1.);
                Site.Local=FMath::Lerp(CrownPath[View-1].Local,Site.Local,T);
                ReviewYaw=FMath::Lerp(Head[View-1],ReviewYaw,T);
            }
        }
    }
    else if (Fields)
    {
        // Ordinary helmet and independent gaze from public Farm Lane. Last
        // four are inspection lenses, never spawns or public access.
        static constexpr FSiteView Farm[]={
            {202,365.,1},{202,422.,1},{202,504.,1},{202,540.,1},{202,552.,1},
            {202,570.,1},{202,588.,1},{202,583.,-1},{202,552.,-1},{202,422.,-1},
            {202,540.,1},{202,540.,1},{202,588.,1},{202,588.,1}
        };
        static constexpr double Look[]={-38.,-45.,0.,-63.,-64.,0.,16.,64.,0.,46.,0.,0.,0.,0.};
        static_assert(UE_ARRAY_COUNT(Farm)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(Look)==UE_ARRAY_COUNT(Sites));
        Site=Farm[View];
        ReviewYaw=Look[View];
    }
    else if (Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("RiverViews")))
    {
        // Station and glance only. Use the ordinary parked helmet on both bakes.
        static constexpr FSiteView River[]={
            {201,270.,-1},{201,45.,-1},{202,54.,1},{202,83.,1},{202,142.,1},
            {202,152.,1},{202,238.,1},{202,365.,1},{202,398.,1},{202,515.,1},
            {202,552.,1},{202,183.,-1},{202,34.,-1},{63,113.,1}
        };
        static constexpr double Look[]={0.,0.,0.,-64.,47.,62.,0.,-38.,-57.,0.,0.,-58.,0.,12.};
        static_assert(UE_ARRAY_COUNT(River)==UE_ARRAY_COUNT(Sites) && UE_ARRAY_COUNT(River)==UE_ARRAY_COUNT(Look));
        Site=River[View];
        ReviewYaw=Look[View];
    }
    else if (FParse::Param(FCommandLine::Get(),TEXT("LandViews")))
    {
        // World matched FC-0062 views from both directions and rider views on the new road.
        static constexpr FSiteView Land[]={
            {62,220.,-1},{62,191.,-1},{62,65.,1},{62,103.,1},
            {202,18.,1},{202,75.,1},{202,123.,1},{202,325.,1},{202,378.,1},
            {202,464.,1},{202,547.,1},{202,542.,-1},{202,223.,-1},{202,47.,-1}
        };
        Site=Land[View];
        // Oblique parked poses reveal setbacks and the approach to each gate.
        static constexpr double Look[]={0.,0.,0.,0.,0.,-67.,56.,0.,-53.,0.,0.,0.,0.,0.};
        if (Saddle::IsPilot()) ReviewYaw=Look[View];
        if (Site.Road==202 && !Saddle::IsPilot()) Site=Sites[View];
        if (Site.Road==62 && Site.Local>Saddle::ByRoad(62)->Length)
            Site={201,Site.Local-Saddle::ByRoad(62)->Length,Site.Sign};
    }
    if (Survey06) { Site={0,0.,1}; ReviewYaw=0.; }
    const auto* Road=Saddle::ByRoad(Site.Road);
    FTransform Pose;
    const bool FieldMotion=Survey06 && FParse::Param(FCommandLine::Get(),TEXT("FieldMotion")) && (View<2 || !FParse::Param(FCommandLine::Get(),TEXT("HRMotionPair")));
    if (!Wait || FieldMotion || (CrownViews && View>=5 && Wait<=60))
    {
        // The public turning disk intentionally excludes recovery spawns.
        // Stage those test-only sightlines from its surveyed centerline.
        if (Survey06)
        {
            if (!Wait && View>0 && FParse::Param(FCommandLine::Get(),TEXT("StudyViews")))
                Check(CountyGraphics::NextQualityStudy(View-1),TEXT("Graphics study view variant"));
            TArray<FString> Values;
            if (StandViews06[View].ParseIntoArrayWS(Values)!=(LightSurvey ? 5 : 3))
            {
                Check(false,TEXT("Stand camera coordinates")); Finish(); return;
            }
            if (LightSurvey)
            {
                // Logged matched stills on the running sky. Only change the
                // diagnostic pose after the pawn hands off to MapCViews.
                if (!LexTryParseString(StandHour,*Values[3]) || !(StandHour>=0. && StandHour<24.) ||
                    (Values[4]!=TEXT("0") && Values[4]!=TEXT("1")))
                {
                    Check(false,TEXT("Lighting hour and beam")); Finish(); return;
                }
                bStandHighBeam=Values[4]==TEXT("1");
                CountyClock::Seek(Bike.GetWorld(),StandHour);
            }
            FVector P(FCString::Atod(*Values[0]),FCString::Atod(*Values[1]),210.);
            const FRotator Facing(0.,FCString::Atod(*Values[2]),0.);
            // Private fixed-distance motion witness. No screenshot time in pace metrics.
            if (FieldMotion)
            {
                P+=Facing.Vector()*(FMath::Max(Wait-45,0)*.30);
                if (View==0 && !FParse::Param(FCommandLine::Get(),TEXT("Hemingway01"))) ReviewYaw=61.;
            }
            // Arbitrary parked poses can be several contact pages from the launch.
            // Use the expansion photo driver's cold-cell gate before querying the wheels.
            if (Saddle::Expansion())
            {
                Saddle::EndSurvey();
                Bike.SetActorTickEnabled(false);
                if (!Saddle::PinCells(P,P))
                {
                    if (++StandPinWait>600) { Check(false,TEXT("Stand page timeout"),View); Finish(); }
                    return;
                }
                StandPinWait=0;
            }
            const auto Ground=CountySurface::Query(P,Facing.Vector(),{});
            Check(Ground.bValid,TEXT("Stand camera support"),View);
            Pose=FTransform(Facing,FVector(P.X,P.Y,Ground.Z+.96)*100.);
        }
        else if (Fields && Road && (Site.Local>552. || (Tour && Site.Local<25.)))
        {
            const auto& Deck=FireTower::Data();
            const double S=Road->Begin+Site.Local;
            const auto F=StudyAxis(Deck,S,Site.Sign);
            const auto P=StudyPoint(Deck,S);
            const auto Ground=CountySurface::Query(P,F,{});
            Check(Ground.bValid,TEXT("Farm pad camera support"),Site.Local);
            Pose=FTransform(F.Rotation(),FVector(P.X,P.Y,Ground.Z+.96)*100.);
        }
        else if (!Road || !FireTower::Spawn(Road->Begin+Site.Local,Site.Sign,Pose))
        {
            Check(false,TEXT("Map C view staging"),Site.Road,Site.Local);
            Finish(); return;
        }
        Bike.SetActorTickEnabled(false);
        if (Tour && (Barn || FParse::Param(FCommandLine::Get(),TEXT("FarmFittings"))))
        {
            // Park on each side of the six open entrances and face the
            // hinge from the actual clear centre, then check barn and porch.
            TArray<FString> Owners,Parts;
            FFileHelper::LoadFileToStringArray(Owners,*(Saddle::Directory()/TEXT("FarmSites.txt")));
            if (Owners.Num()!=21 || Owners[Barn ? 2:View<12 ? 8+2*(View/2) : View==12 ? 2:0].ParseIntoArrayWS(Parts)!=6)
            {
                Check(false,TEXT("Fitting witness requires farm inventory"));
                Finish(); return;
            }
            const FVector Origin(FCString::Atod(*Parts[1]),FCString::Atod(*Parts[2]),FCString::Atod(*Parts[3]));
            const FVector Along(FCString::Atod(*Parts[4]),FCString::Atod(*Parts[5]),0.);
            const FVector Across(-Along.Y,Along.X,0.);
            FVector P=View<12 ? Origin+Along*(View%2 ? 6.:-5.)-Across*3.8 : Origin-Along*21.+Across*3.;
            FVector Aim=View<12 ? Origin+Along*1.3-Across*1.5 : Origin;
            if (Barn)
            {
                static constexpr double Poses[][2]={{-19.,-14.},{-32.,14.},{-21.,0.},{-13.5,-18.},
                    {-28.,-8.},{-21.,18.},{-24.,-21.},{-11.,6.},{-14.,-4.},{-30.,4.},
                    {-27.,-18.},{-17.,-15.},{-12.,16.},{-17.,0.}};
                P=Origin+Along*Poses[View][0]+Across*Poses[View][1];
                Aim=Origin;
            }
            const auto Ground=CountySurface::Query(P,(Aim-P).GetSafeNormal(),{});
            Check(Ground.bValid,TEXT("Fitting witness support"),View);
            Pose=FTransform((Aim-P).Rotation(),FVector(P.X,P.Y,Ground.Z+.96)*100.);
        }
        if (Shop)
        {
            // Same helmet and absolute staging on both Land10 and the reviewed site.
            struct FVisit { double E,S,Yaw; };
            static constexpr FVisit LensAt[]={
                {-6688.,7403.,161.},{-6726.,7406.,164.},{-6750.,7408.,146.},
                {-6776.,7411.,96.},{-6778.,7424.,67.},{-6771.,7435.,43.},
                {-6753.,7435.,80.},{-6747.,7445.,98.},{-6757.,7446.,87.},
                {-6779.,7469.,153.},{-6778.,7432.,168.},{-6801.,7415.,7.},
                {-6854.,7423.,148.},{-6778.,7424.,67.}
            };
            static_assert(UE_ARRAY_COUNT(LensAt)==UE_ARRAY_COUNT(Sites));
            // Fixed survey witnesses only. These are never consumed for placement.
            static constexpr FVisit Service[]={
                {-6774.,7436.,29.},{-6768.,7441.,29.},{-6752.,7438.,86.},{-6761.,7444.,124.},
                {-6768.,7447.,191.},{-6786.,7434.,260.},{-6843.,7431.,161.},
                {-6886.,7416.,317.},{-6874.,7414.,283.},{-6777.,7469.,87.},
                {-6729.,7461.,182.},{-6749.,7476.,271.},{-6777.,7422.,271.},{-6788.,7414.,21.}
            };
            static_assert(UE_ARRAY_COUNT(Service)==UE_ARRAY_COUNT(Sites));
            // Regression witnesses in east/south metres. Use the parked bike's
            // normal helmet and low beam, including the view from the grass.
            static constexpr FVisit Surfaces[]={
                {-6761.,7441.5,180.},{-6778.,7441.5,0.},{-6771.,7434.,77.},
                {-6771.,7441.5,180.},{-6767.,7441.,-70.},
                {-6846.,7420.,170.},{-6854.,7421.6,171.},{-6863.,7423.,170.},
                {-6875.,7427.,-12.},{-6854.,7434.,-150.},{-6855.,7414.,146.},
                {-6884.,7425.,-9.},{-6871.,7440.,-88.},{-6851.,7429.,169.}
            };
            static_assert(UE_ARRAY_COUNT(Surfaces)==UE_ARRAY_COUNT(Sites));
            const bool Inspect=FParse::Param(FCommandLine::Get(),TEXT("PaddlesSurfaces"));
            const auto& V=Inspect ? Surfaces[View] :
                FParse::Param(FCommandLine::Get(),TEXT("PaddlesDetails")) ? Service[View] : LensAt[View];
            const auto Ground=CountySurface::Query(FVector(V.E,V.S,198.),FVector::ForwardVector,{});
            Check(Ground.bValid,TEXT("Outfitter camera support"),V.E);
            Pose=FTransform(FRotator(0.,V.Yaw,0.),FVector(V.E,V.S,Ground.Z+.96)*100.);
            CastChecked<ARiderController>(Bike.GetController())->bHighBeam=!Inspect && View==13;
        }
        if (Shore && View<7)
        {
            static constexpr double East[]={-6989.,-6962.,-7020.,-6989.,-6976.5,-7020.,-7007.};
            static constexpr double Heading[]={180.,180.,143.,0.,180.,-137.,0.};
            const FVector P(East[View],7425.,195.);
            const auto Ground=CountySurface::Query(P,FVector::ForwardVector,{});
            Check(Ground.bValid,TEXT("Waterfront camera support"),P.X);
            Pose=FTransform(FRotator(0.,Heading[View],0.),FVector(P.X,P.Y,Ground.Z+.96)*100.);
            ReviewYaw=View==4 ? 69.:0.;
        }
        if (Fields) CastChecked<ARiderController>(Bike.GetController())->bHighBeam=LightSurvey ?
            bStandHighBeam : FParse::Param(FCommandLine::Get(),TEXT("CropHigh"));
        if (!Living && !Shore && !Fields && ReviewYaw!=0.)
            Pose.SetRotation(FQuat(FVector::UpVector,FMath::DegreesToRadians(ReviewYaw))*Pose.GetRotation());
        Bike.TestRide().Park(Pose);
        if (Living || Shore || Fields)
        {
            // Turn the rider's head only. Neither steering nor headlight aim
            // should follow the gaze, especially for the two 490 m exposures.
            Bike.TestRide().Commands.LookYaw=FMath::Clamp(float(ReviewYaw)/FMath::Max(Bike.LookYawLimit,1.f),-1.f,1.f);
            Bike.HeadYaw=Bike.LookYawLimit*Bike.TestRide().Commands.LookYaw;
            if (CrownViews)
            {
                Bike.HeadPitch=View==3 ? 0.f : View==1 || View==2 ? 4.f : 9.f;
                Bike.TestRide().Commands.LookPitch=Bike.HeadPitch/FMath::Max(Bike.LookPitchLimit,1.f);
            }
        }
    }
    Bike.UpdateView(1.f/60,0.f);
    Bike.UpdateEnvironment();
    if (Fields && !Tour && View>=10)
    {
        static constexpr double Lenses[][3]={{-6231.,6478.,-125.},{-6255.,6491.,-110.},
                                               {-6144.,6250.,-69.},{-6105.,6253.,-80.}};
        const auto& L=Lenses[View-10];
        const auto Ground=CountySurface::Query(FVector(L[0],L[1],200.),FVector::ForwardVector,{});
        Check(Ground.bValid,TEXT("Crop inspection support"),L[0],L[1]);
        Bike.Helmet->SetWorldLocationAndRotation(FVector(L[0],L[1],Ground.Z+1.45)*100.,FRotator(-7.,L[2],0.));
    }
    if (Air)
    {
        const auto Point=Bike.GetActorLocation();
        Bike.Helmet->SetWorldLocationAndRotation(Point+FVector(0.,0.,9000.),FRotator(-89.95,-90.,0.));
    }
    if (Margins && Lens[View].Height>0.)
    {
        const auto& Camera=Lens[View];
        const auto& Deck=FireTower::Data();
        const double Station=Road->Begin+Camera.Along;
        const auto P=StudyPoint(Deck,Station,Camera.Right)+FVector::UpVector*Camera.Height;
        const auto Yaw=StudyAxis(Deck,Station,Site.Sign).Rotation().Yaw;
        Bike.Helmet->SetWorldLocationAndRotation(P*100.,FRotator(Camera.Pitch,Yaw+Camera.Yaw,0.));
    }
    if (Carry && View<12)
    {
        // Absolute elevations keep the inspection lens independent of the defect.
        struct FCarryLens { double East,South,Z,Yaw,Pitch; };
        static constexpr FCarryLens Views[]={
            {16.,0.,195.56,180.,-10.},{-16.,0.,195.60,0.,-10.},
            {8.,.3,195.54,180.,-18.},{-8.,-.3,195.58,0.,-18.},
            {0.,9.,195.5,-90.,-13.},{0.,-9.,195.5,90.,-13.},
            {0.,6.,193.12,-90.,2.},{0.,-6.,193.12,90.,2.},
            {9.,6.,196.,-147.,-17.},{-9.,-6.,196.,33.,-17.},
            {0.,0.,210.,180.,-90.},{30.,0.,195.8,180.,-6.}
        };
        const auto& C=Views[View];
        Bike.Helmet->SetWorldLocationAndRotation(FVector(-6976.5+C.East,7425.+C.South,C.Z)*100.,
            FRotator(C.Pitch,C.Yaw,0.));
    }
    if (Shore && View>=7 && View<13)
    {
        struct FLens { double X,Y,Z,Yaw,Pitch; };
        static constexpr FLens ShoreLens[]={
            {-6975.,7431.,193.22,-105.,-5.},{-6978.4,7418.,193.46,74.,-8.},
            {-6973.7,7422.1,195.68,-144.,-30.},{-7029.,7428.,191.46,-12.,4.},
            {-7013.,7425.,195.45,180.,-14.},{-7001.,7425.,253.,180.,-90.}
        };
        const auto& L=ShoreLens[View-7];
        Bike.Helmet->SetWorldLocationAndRotation(FVector(L.X,L.Y,L.Z)*100.,FRotator(L.Pitch,L.Yaw,0.));
    }
    const bool bMeasure=View<4 && FParse::Param(FCommandLine::Get(),TEXT("LandPace"));
    if (bMeasure)
    {
        const double Now=FPlatformTime::Seconds();
        if (Wait>=35 && Wait<135) LandTimes.Add(1000.*(Now-LandPrevious));
        if (Shore && Wait>=35 && Wait<135)
        {
            WaterGame+=FPlatformTime::ToMilliseconds(GGameThreadTime);
            WaterRender+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
            WaterGpu+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
        }
        LandPrevious=Now;
        if (Wait==135 && View==3)
        {
            LandTimes.Sort();
            if (Shore) UE_LOG(LogTemp,Display,TEXT("WaterViews mean game=%.3f render=%.3f gpu=%.3f"),
                WaterGame/400.,WaterRender/400.,WaterGpu/400.);
            UE_LOG(LogTemp,Display,TEXT("LandPace frames=%d p50=%.3f p95=%.3f p99=%.3f max=%.3f"),
                LandTimes.Num(),LandTimes[199],LandTimes[379],LandTimes[395],LandTimes.Last());
        }
    }
    // Allow full mip residency after a stand jump on both halves of a material comparison.
    const bool SettleSurface=Survey06 && FParse::Param(FCommandLine::Get(),TEXT("SurfaceViews"));
    if (FieldMotion && Wait>=45 && Wait<205 && (Wait-45)%10==0)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pass_%02d_%04d"),View,Wait),false,false);
    const int32 CaptureAt=FieldMotion ? 205 : SettleSurface ? 150 : bMeasure ? 138 : CrownViews && View>=5 ? 68 : 45;
    if (++Wait==CaptureAt)
    {
        Check(Bike.GetWorld()->GetFirstPlayerController()->GetViewTarget()==&Bike,TEXT("Map C helmet view"));
        const auto Label=FString::Printf(TEXT("Saddle_C1_%02d_FC%04d"),View,Site.Road);
        if (FParse::Param(FCommandLine::Get(),TEXT("FarmInventory"))) FarmAssets(Bike.GetWorld(),View);
        if (Living || Fields)
        {
            auto* Camera=Bike.GetWorld()->GetFirstPlayerController()->PlayerCameraManager.Get();
            Camera->UpdateCamera(0.f);
            const auto Eye=Camera->GetCameraLocation()*.01;
            const auto Aim=Camera->GetCameraRotation();
            Check(FVector::Dist(Eye,Bike.Helmet->GetComponentLocation()*.01)<.02 &&
                FMath::Abs(Bike.HeadYaw-ReviewYaw)<.1,TEXT("Living rider pose"),Site.Local,ReviewYaw);
            UE_LOG(LogTemp,Display,TEXT("Living view %s station=%.1f dir=%d head=%.2f eye=%.4f,%.4f,%.4f aim=%.3f,%.3f,%.3f hour=%.3f"),
                *Label,Site.Local,Site.Sign,Bike.HeadYaw,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,CountyClock::Hour(Bike.GetWorld()));
        }
        if (Fields)
        {
            const bool High=CastChecked<ARiderController>(Bike.GetController())->bHighBeam;
            if (LightSurvey) Check(FMath::Abs(CountyClock::Hour(Bike.GetWorld())-StandHour)<.001,TEXT("Lighting capture hour"));
            Check(High==(LightSurvey ? bStandHighBeam :
                FParse::Param(FCommandLine::Get(),TEXT("CropHigh"))),TEXT("Crop witness beam"));
            UE_LOG(LogTemp,Display,TEXT("Crop inspection=%d high=%d"),int32(!Tour && View>=10),int32(High));
        }
        UE_LOG(LogTemp,Display,TEXT("SaddleView %s"),*Label);
        FScreenshotRequest::RequestScreenshot(Label,false,false);
    }
    // Visual witness only. Move the actual cycle clock at 60 fixed steps/s
    // while the bike remains parked. Screenshot stalls are never scored.
    if (Survey06 && !LightSurvey && View==3 && Wait>CaptureAt &&
        FParse::Param(FCommandLine::Get(),TEXT("P2Park")))
    {
        const int32 Step=Wait-CaptureAt;
        if (Step<=720)
        {
            CountyClock::Advance(Bike.GetWorld(),1.f/60.f);
            if (Step%15==0)
            {
                const FString ParkName=FString::Printf(TEXT("Park_%03d"),Step/15);
                UE_LOG(LogTemp,Display,TEXT("P02 parked %s hour=%.7f yaw=%.7f"),*ParkName,
                    CountyClock::Hour(Bike.GetWorld()),CountySky::MeasuredSunYaw(Bike.GetWorld()));
                FScreenshotRequest::RequestScreenshot(ParkName,false,false);
            }
            return;
        }
        if (Step<725 || FScreenshotRequest::IsScreenshotRequested()) return;
        Finish();
        return;
    }
    if (Wait>CaptureAt+3 && !FScreenshotRequest::IsScreenshotRequested())
    {
        Wait=0;
        if (DawnVerge || ++View==(Survey06 ? StandViews06.Num():int32(UE_ARRAY_COUNT(Sites)))) Finish();
    }
}
