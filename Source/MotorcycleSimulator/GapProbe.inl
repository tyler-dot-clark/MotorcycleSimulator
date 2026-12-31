// Included in FFireTowerVerification, invoked once from the parked circuit survey.
// Independent of view rendering. Visual CPU traces exclude foliage and dynamic shadows.
void CheckGapArt(AMotorcyclePawn& Bike)
{
    const auto* Args=FCommandLine::Get();
    const bool Closed=FParse::Param(Args,TEXT("GapClosed"));
    const bool Shut=FParse::Param(Args,TEXT("GapShutHatch"));
    const bool Rig=FParse::Param(Args,TEXT("GapRig"));
    TMap<FString,UStaticMeshComponent*> Parts;
    int32 Banks=0,Panels=0,Mounted=0;
    for (TActorIterator<AActor> It(Bike.GetWorld());It;++It)
    {
        if (!It->ActorHasTag(TEXT("GapArt"))) continue;
        for (auto* Component:It->GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("GapArt")))
        {
            auto* Part=CastChecked<UStaticMeshComponent>(Component);
            UStaticMesh* Asset=Part->GetStaticMesh();
            UMaterialInterface* Mat=Part->GetMaterial(0);
            Check(Part->IsRegistered() && Asset && Mat && Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
                  Part->GetComponentScale().Equals(FVector::OneVector,.001),TEXT("GapArt registered visual"));
            if (!Asset || !Mat) continue;
            Check(GetPathNameSafe(Asset).StartsWith(TEXT("/Game/ASSET01/")) && Mat==Asset->GetMaterial(0),
                  TEXT("GapArt active finish"));
            const FString Key=Asset->GetName();
            if (auto* Batch=Cast<UInstancedStaticMeshComponent>(Part))
                Panels+=Batch->GetInstanceCount();
            else ++Mounted;
            Banks+=int32(Key==TEXT("SM_Bank"));
            Parts.Add(Key,Part);
        }
    }
    const bool TrackOpen=FParse::Param(Args,TEXT("ValleyLife"));
    const bool NewValley=FParse::Param(Args,TEXT("Valley02"));
    Check(Parts.Contains(TEXT("SM_H9Seats")) && Parts.Contains(TEXT("SM_M8Seats"))!=NewValley,TEXT("Separate grandstands"));
    Check(Banks==4 && Mounted==35-int32(TrackOpen)-int32(NewValley)+4*int32(Rig)-int32(Shut) && Panels==202,
          TEXT("GapArt assembly counts"),Mounted,Panels);
    Check(Parts.Contains(TEXT("SM_Hatch"))==!Shut && Parts.Contains(TEXT("SM_Shutter"))==Shut &&
          Parts.Contains(TEXT("SM_PorchProps"))==!Shut && Parts.Contains(TEXT("SM_Trailer"))==Rig &&
          !Parts.Contains(TEXT("SM_StoredPanel")) && !Parts.Contains(TEXT("SM_FinishFlag")),
          TEXT("GapArt exclusive states"));

    int32 Blocked=0,Clear=0,Wrong=0;
    auto SweepAt=[&](const TCHAR* Name,FVector Base,double Yaw,double A,double B,double Off,bool Stop)
    {
        const FRotator Facing(0.,Yaw+(B<A ? 180.:0.),0.);
        const FVector Along=FRotator(0.,Yaw,0.).Vector();
        const FVector Mid=Base+FVector(-Along.Y,Along.X,0.)*Off+FVector(0.,0.,.96);
        FCrashBody::FSnapshot FirstPose,LastPose;
        FirstPose.VisualRoot=FTransform(Facing,100.*(Mid+Along*A));
        LastPose.VisualRoot=FTransform(Facing,100.*(Mid+Along*B));
        int32 Probe=INDEX_NONE;
        FHitResult Hit;
        const bool Found=FCrashBody::Sweep(Bike,FirstPose,LastPose,Hit,Probe);
        Blocked+=int32(Found);
        Clear+=int32(!Found);
        const bool OK=Found==Stop && (!Found || (Probe!=INDEX_NONE && !Hit.bStartPenetrating));
        Wrong+=int32(!OK);
        if (!OK) UE_LOG(LogTemp,Warning,TEXT("GapSweep %s expected=%d hit=%d cm=%s object=%s"),
            Name,int32(Stop),int32(Found),*Hit.ImpactPoint.ToString(),*GetPathNameSafe(Hit.GetComponent()));
        Check(OK,Name,A,Off);
    };
    for (double Sign:{-1.,1.})
    {
        for (double Offset:{-1.37,0.,1.37})
        {
            SweepAt(TEXT("M2 north"),{5812.5594,3505.2893,267.302},-100.967,-3.*Sign,3.*Sign,Offset,Closed);
            SweepAt(TEXT("M2 south"),{5817.2471,3546.9533,266.713},-270.955,-3.*Sign,3.*Sign,Offset,Closed);
            SweepAt(TEXT("H11 locked"),{6038.345,4137.8726,261.355},98.722,-3.*Sign,3.*Sign,Offset,true);
            SweepAt(TEXT("M5 lease"),{5710.7208,3726.4694,264.517},10.984,-3.*Sign,3.*Sign,Offset,true);
            SweepAt(TEXT("H25 visitor gate"),{5976.,4295.,261.387},180.,-5.*Sign,5.*Sign,Offset,!TrackOpen);
        }
        SweepAt(TEXT("H4 turn"),{5826.,4178.,261.46},0.,-10.*Sign,10.*Sign,0.,false);
        SweepAt(TEXT("H21 entrance"),{5826.,4191.,261.46},90.,-3.*Sign,4.*Sign,0.,false);
        SweepAt(TEXT("H22 entrance"),{5839.,4178.,261.46},0.,-4.*Sign,5.*Sign,0.,false);
        SweepAt(TEXT("M9 through"),{5859.32,3549.74,267.3},18.7,-9.*Sign,9.*Sign,0.,false);
        SweepAt(TEXT("L2 and L5"),{6072.,3017.,253.69},0.,-9.*Sign,11.*Sign,0.,false);
        SweepAt(TEXT("H12 clear"),{6035.,4300.,261.37},0.,-17.*Sign,17.*Sign,0.,false);
    }
    SweepAt(TEXT("H14 open aisle"),{5995.,4243.9,261.3703},-90.,-5.,6.15,0.,false);
    SweepAt(TEXT("H14 rear"),{5995.,4243.9,261.3703},-90.,5.,10.,0.,true);
    UE_LOG(LogTemp,Display,TEXT("GapChecks mounted=%d panels=%d blocked=%d clear=%d wrong=%d closed=%d rig=%d shutter=%d"),
        Mounted,Panels,Blocked,Clear,Wrong,int32(Closed),int32(Rig),int32(Shut));

    auto* Counter=Parts.FindRef(TEXT("SM_Kitchen"));
    auto* Scores=Parts.FindRef(TEXT("SM_Board"));
    if (!Counter || !Scores) return;
    const FVector Eye=Counter->GetComponentTransform().TransformPosition(FVector(380.6,29.6,180.4))*.01;
    const FVector Delta=(Scores->GetComponentLocation()-Counter->GetComponentLocation())*.01;
    Check(Delta.Equals(FVector(48.326,44.,-.023),.01),TEXT("H10 relative placement"));
    FVector Vectors[5];
    double Best[5]={2.,2.,2.,2.,2.};
    FString FirstHit[5];
    int32 Samples=0,Readable=0;
    double Gap=1.e9;
    for (int32 J=0;J<5;++J)
    {
        Vectors[J]=Scores->GetComponentTransform().TransformPosition(FVector(-181.4,(J-2)*91.5,217.8))*.01-Eye;
        for (int32 I=0;I<=300;++I)
        {
            const FVector P=Eye+(I/300.)*Vectors[J];
            FireTowerData::Hit Surface;
            if (!FireTower::Data().Query(P.X,P.Y,Surface)) continue;
            ++Samples;
            Gap=FMath::Min(Gap,P.Z-Surface.Z);
        }
    }
    // Check first visible triangle along five two-sided rays. No forced CPU
    // retention. Some RHI configurations release buffers after upload.
    for (const TCHAR* Key:{TEXT("SM_Kitchen"),TEXT("SM_H9Seats"),TEXT("SM_Board"),
                            TEXT("SM_Horn"),Shut ? TEXT("SM_Shutter"):TEXT("SM_Hatch")})
    {
        auto* Part=Parts.FindRef(Key);
        if (!Part) continue;
        const auto* Data=Part->GetStaticMesh()->GetRenderData();
        if (!Data || Data->LODResources.Num()==0) continue;
        const auto& Resource=Data->LODResources[0];
        const auto& Positions=Resource.VertexBuffers.PositionVertexBuffer;
        const auto& Indices=Resource.IndexBuffer;
        if (!Positions.GetAllowCPUAccess() || !Positions.GetVertexData() ||
            !Indices.GetAllowCPUAccess() || !Indices.GetIndexDataSize()) continue;
        const auto Ids=Indices.GetArrayView();
        if (Ids.Num()<3) continue;
        ++Readable;
        const auto PointAt=[&](int32 N)
        {
            return .01*Part->GetComponentTransform().TransformPosition(FVector(Positions.VertexPosition(Ids[N])));
        };
        for (int32 K=0;K+2<Ids.Num();K+=3)
        {
            const FVector Corner=PointAt(K),U=PointAt(K+1)-Corner,V=PointAt(K+2)-Corner,ToEye=Eye-Corner;
            const FVector Q=FVector::CrossProduct(ToEye,U);
            for (int32 J=0;J<5;++J)
            {
                const FVector P=FVector::CrossProduct(Vectors[J],V);
                const double Det=U.Dot(P);
                if (FMath::Abs(Det)<1.e-12) continue;
                const double BaryU=ToEye.Dot(P)/Det,BaryV=Vectors[J].Dot(Q)/Det;
                if (BaryU<-.000001 || BaryV<-.000001 || BaryU+BaryV>1.000001) continue;
                const double T=V.Dot(Q)/Det;
                if (T>.000001 && T<Best[J])
                {
                    Best[J]=T;
                    FirstHit[J]=Key;
                }
            }
        }
    }
    int32 Targets=0;
    for (int32 J=0;J<5;++J)
        Targets+=int32(FirstHit[J]==TEXT("SM_Board") && FMath::Abs(Best[J]-1.)*Vectors[J].Size()<.005);
    UE_LOG(LogTemp,Display,TEXT("GapSight cpuMeshes=%d/5 hits=%d/5 samples=%d/1505 groundGapM=%.4f shutter=%d"),
        Readable,Targets,Samples,Samples ? Gap:-1.,int32(Shut));
    Check(Samples==0 || Gap>0.,TEXT("H7 sampled ground"));
    // Shutter is behind the eastern cook eye. The south side opening faces the board.
    if (Readable==5) Check(Targets==5,TEXT("H7 actual panel sight"),Targets);
}
