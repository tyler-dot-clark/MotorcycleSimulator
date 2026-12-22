// FSession, game thread only. Conservative distance to the survey quadrant,
// independent of station, road curvature, current lane or crash heading.
static double Separation(FVector P,int32 Id)
{
    const double DX=(Id&1) ? FireTowerData::CutX-P.X : P.X-FireTowerData::CutX;
    const double DY=(Id&2) ? FireTowerData::CutY-P.Y : P.Y-FireTowerData::CutY;
    return std::hypot(FMath::Max(0.,DX),FMath::Max(0.,DY));
}

bool Advance(FVector P,FVector Velocity,double S,const FVector* Target)
{
    Station=S;
    const double Speed=Velocity.Size2D();
    // 762 m max near-tree fade + 38 m buffer. NE took up to .761 s.
    // Allow 2 s for NE, 6 s for larger panels, 1 s extra for reversal.
    // A change of direction cannot outrun the omnidirectional reserve.
    constexpr double ReleaseAt=1160.;
    constexpr double Visual=800.;
    const double Guard=40.+Speed*.35; // both wheels, slide, contact bins, bounded catch-up
    const double BeginTime=FPlatformTime::Seconds();
    const double Deadline=BeginTime+.001;
    int32 First=INDEX_NONE;
    double Priority=DBL_MAX;
    bool Released=false;
    bool CanMove=true, CanTravel=true;
    for (int32 Id=0;Id<4;++Id)
    {
        auto& C=Cells[Id];
        C.Distance=Separation(P,Id);
        const double Seconds=Id==1 ? 3. : 7.;
        const double Lead=FMath::Clamp(Visual+Speed*Seconds,Id==1 ? 965. : 1010.,1120.);
        const double Predicted=Separation(P+Velocity*Seconds,Id);
        const bool Travel=Target && Separation(*Target,Id)<Visual;
        const bool Need=Travel || C.Distance<Lead || Predicted<Visual;
        const bool Far=!Travel && C.Distance>ReleaseAt && Predicted>Visual+50.;
        if (C.State==EState::Active && Far && !Released)
        {
            Release(Id,TEXT("range"));
            Released=true;
        }
        if (C.State==EState::Reading && Far) C.bObsolete=true;
        if (C.State==EState::Empty && Need) Request(Id,Travel ? TEXT("recovery"):TEXT("approach"));
        if (C.State!=EState::Active)
        {
            if (Travel) CanTravel=false;
            if (C.Distance<Guard)
            {
                if (!bHeld) Record(Id,TEXT("hold"));
                CanMove=false;
            }
        }
        if (C.State==EState::Reading || C.State==EState::Fence)
        {
            Pump(Id,BeginTime);
        }
        else if (C.State==EState::Retiring || C.State==EState::Building)
        {
            const double Score=Travel ? 0. : C.Distance;
            if (Score<Priority) { Priority=Score; First=Id; }
        }
    }
    if (First!=INDEX_NONE && FPlatformTime::Seconds()<Deadline) Pump(First,Deadline);
    if (bHeld && CanMove)
        UE_LOG(LogTemp,Display,TEXT("TowerStream resumed station=%.3f"),Station);
    bHeld=!CanMove;
    if (!CanTravel) return false;
    if (Target)
    {
        FireTowerData::Hit H;
        // A saved pose is never overwritten while waiting. Require that its
        // own road actually returned, in addition to all its neighbouring cells.
        return Root.Query(Target->X,Target->Y,H) && (FireTower::M5() ? FireTowerData::Eligible(H):H.Kind==1);
    }
    return CanMove;
}

void Tires(FVector P,FVector Forward,double S)
{
    Station=S;
    for (int32 Side=0;Side<2;++Side)
    {
        const auto Patch=P+Forward*((Side ? -.5:.5)*WheelDynamics::WheelbaseM);
        const int32 Id=int32(FireTowerData::Owner(Patch.X,Patch.Y));
        auto& C=Cells[Id];
        if (Id==LastTire[Side] && LastGeneration[Side]==C.Generation && !FireTower::M5()) continue;
        FireTowerData::Hit Hit;
        if (C.State!=EState::Active || !Root.Query(Patch.X,Patch.Y,Hit)) continue;
        if (FireTower::M5())
        {
            const int32 Key=(Hit.Road<<16)|(Hit.Role<<8)|int32(Hit.Kind);
            const auto K=Hit.Road==FireTowerData::WO ? FireTower::Spur().At(Hit.S):Root.At(Hit.S);
            const int32 Dir=(K.TX*Forward.X+K.TY*Forward.Y)<0. ? -1:1;
            if (Id==LastTire[Side] && LastGeneration[Side]==C.Generation && LastKey[Side]==Key &&
                LastDir[Side]==Dir && FMath::Abs(Hit.S-LastD[Side])<10.) continue;
            LastKey[Side]=Key; LastDir[Side]=Dir; LastD[Side]=Hit.S;
            UE_LOG(LogTemp,Display,TEXT("M5Tire wheel=%s road=%s dir=%d s=%.3f tile=%s gen=%d role=%u material=%u grip=%.2f"),
                Side ? TEXT("rear"):TEXT("front"),Hit.Road==2?TEXT("WO-01"):Hit.Road==1?TEXT("QT"):TEXT("ground"),
                Dir,Hit.S,Name(Id),C.Generation,uint32(Hit.Role),Hit.Kind,Hit.Kind==1?1.:Hit.Kind==2?.66:.40);
            LastTire[Side]=Id; LastGeneration[Side]=C.Generation;
            continue;
        }
        LastTire[Side]=Id;
        LastGeneration[Side]=C.Generation;
        UE_LOG(LogTemp,Display,TEXT("TowerStream event=tire tile=%s gen=%d reason=%s station=%.3f distance=%.2f parent=%u kind=%u"),
            Name(Id),C.Generation,Side ? TEXT("rear"):TEXT("front"),S,C.Distance,Hit.FaceIndex,Hit.Kind);
    }
}
