// Development verification only. Follow a private approach from a generated
// lot plan. The points guide the existing powered rider, never the contact mesh.
bool RanchApproach(const Saddle::FRoad& Road,FVergePass Pass)
{
    TArray<FString> Rows;
    if (!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectSavedDir()/TEXT("RanchProbe.txt"))) ||
        Rows.Num()<16 || Rows.Num()>1000) return false;
    const int32 Sign=Pass.SignedRoad>0 ? 1 : -1;
    const double Turn=FCString::Atod(*Rows[0]);
    const double Length=Sign*(Turn-Pass.LocalM);
    if (!FMath::IsFinite(Length) || Length<10. || Length>100. || Turn<0. || Turn>Road.Length) return false;
    auto Add=[&](const FVector& Point)
    {
        Lap.Meters.Add(Lap.Points.IsEmpty() ? 0. : Lap.Meters.Last()+FVector::Dist2D(Point,Lap.Points.Last()));
        Lap.Points.Add(Point);
        Lap.Limit.Add(2.8);
    };
    auto OnRoad=[&](double Local)
    {
        return StudyPoint(FireTower::Data(),Road.Begin+Local,Sign*Road.DriveOffset(Local,.60));
    };
    for (double D=0.;D<Length-6.;D+=.25) Add(OnRoad(Pass.LocalM+Sign*D));
    const FVector From=Lap.Points.Last(),Corner=OnRoad(Turn);
    for (int32 I=1;I<Rows.Num();++I)
    {
        TArray<FString> V;
        if (Rows[I].ParseIntoArrayWS(V)!=3) return false;
        const FVector To(FCString::Atod(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]));
        if (To.ContainsNaN() || FVector::Dist2D(To,Lap.Points.Last())>(I==1 ? 16. : 1.)) return false;
        if (I==1)
        {
            for (int32 J=1;J<48;++J)
            {
                const double K=J/48.;
                Add(From*((1.-K)*(1.-K))+Corner*(2.*K*(1.-K))+To*(K*K));
            }
        }
        Add(To);
    }
    Lap.PrivateDrive=true;
    return true;
}

// Independent world-space probes in metres. Check the actual query channel
// against the occupied shapes and the unoccupied width of each open bay.
void RanchContacts(AMotorcyclePawn& Bike,int32 Stop)
{
    TArray<FString> Rows;
    if (!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectSavedDir()/TEXT("RanchContacts.txt"))) ||
        Rows.IsEmpty() || Rows.Num()>512)
    {
        Check(false,TEXT("Ranch contact data"));
        return;
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(RanchContacts),false,&Bike);
    int32 Count=0,Errors=0;
    for (const FString& Row:Rows)
    {
        TArray<FString> V;
        if (Row.ParseIntoArrayWS(V)!=10) { ++Errors; continue; }
        if (FCString::Atoi(*V[0])!=Stop) continue;
        const FVector A=100.*FVector(FCString::Atod(*V[3]),FCString::Atod(*V[4]),FCString::Atod(*V[5]));
        const FVector B=100.*FVector(FCString::Atod(*V[6]),FCString::Atod(*V[7]),FCString::Atod(*V[8]));
        const float RadiusCm=100.f*FCString::Atof(*V[9]);
        if (A.ContainsNaN() || B.ContainsNaN() || !FMath::IsFinite(RadiusCm) || RadiusCm<0.f || RadiusCm>90.f)
        { ++Errors; continue; }
        FHitResult Hit;
        const bool Found=RadiusCm>0.f ?
            Bike.GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(RadiusCm),Params) :
            Bike.GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Pawn,Params);
        const bool Expected=V[2]!=TEXT("clear");
        if (Expected!=Found) ++Errors;
        ++Count;
        UE_LOG(LogTemp,Display,TEXT("RanchProbe stop=%d site=%s type=%s expect=%d hit=%d item=%d component=%s"),
            Stop,*V[1],*V[2],int32(Expected),int32(Found),Hit.Item,*GetNameSafe(Hit.GetComponent()));
    }
    UE_LOG(LogTemp,Display,TEXT("RanchProbe stop=%d count=%d errors=%d"),Stop,Count,Errors);
    Check(Errors==0,TEXT("Ranch query probes"),Stop,Errors);
}
