// FFireTowerVerification only. Follow a sequence of signed test edges using
// rider controls. This polyline is never given to the simulator or renderer.
#include "MapCRideTrace.inl"
#include "P021Events.inl"

struct FMapCLap
{
    TArray<int32> Legs;
    TArray<FVector> Points;
    TArray<double> Meters,Limit;
    double MillStart=0., StandAt=-1., HeldFor=0.;
    TArray<float> Wall;
    FString Csv;
    int32 Route=1, NextLeg=0, Index=0, Dropped=0, Frames=0, Shots=0;
    double Elapsed=0., LastWall=0., NextShot=0., Worst=0., Peak=0.;
    bool Real=false, Capture=false, Pad=false, Slow=false, Living=false;
    int32 ClipShots[3]={};
    int32 TrackWitness=0;
    bool Wood=false, Glance=false;
    bool Mailbox=false, River=false;
    bool Witness=false, FarmClip=false, Coast=false, VergeClip=false;
    bool PaceClock=false, Metrics=false;
    bool Hands=false, Switches=false, Soak=false;
    bool MotionStraight=false;
    bool bMillHighway=false, bFieldSample=false;
    double MillWatch=0.,MillLook=0.;
    bool PeripheryCrossing=false, ShiftToSecond=false;
    bool PrivateDrive=false;
    int32 LastSetting=INDEX_NONE;
    double CircuitStart=0.;
    TArray<FVector2D> PublicStops;
    FDelegateHandle EndSample;
    TUniquePtr<FProbeEvents> Probe;
    FString ContactLedger;
    FSimulationTime Before;
    double FractionBefore=0.;
    // Opt-in only. Preserve all snapshot I/O in the diagnostic timings.
    bool TraceHitches=false, CapturedSmall=false, HadFocus=false;
    int32 TraceFrame=0, SnapshotCount=0;
    double NextSnapshot=0.;
    int32 HeldFrames=0;
    FDelegateHandle Encoder;
};
FMapCLap Lap;
int32 MillSerial=0,MillFinal=0,MillWait=0;
int32 DeliveryDrain=0;
int32 ReportedBranch=0,ReportedSample=INDEX_NONE;
// Route 11 is four short, independent powered approaches. No time or
// contacts during repositioning are counted as riding between the sites.
struct FVergePass { int32 SignedRoad; double LocalM; };
static constexpr FVergePass VergePasses[]={{-19,322.},{19,240.},{202,101.},{-202,183.}};
static constexpr FVergePass LightingPasses[]={{22,70.},{22,90.},{202,143.}};
TArray<FVergePass> ExpansionPasses;
double ExpansionHour=0.;
bool LightingPace() const
{
    return FParse::Param(FCommandLine::Get(),TEXT("LightingPace"));
}
int32 VergePassIndex=0;
int64 PeakOverBudget=-1;
// Single 82 m diagnostic across a chosen station. Keep route 11 unchanged
// unless both a signed road and an explicit starting station are supplied.
FVergePass VergePass() const
{
    if (ExpansionPasses.IsValidIndex(VergePassIndex)) return ExpansionPasses[VergePassIndex];
    if (LightingPace()) return LightingPasses[VergePassIndex];
    FVergePass Pass=VergePasses[VergePassIndex%UE_ARRAY_COUNT(VergePasses)];
    int32 Id=0;
    double Start=0.;
    if (FParse::Value(FCommandLine::Get(),TEXT("VergeRoad="),Id) && Id && Id>-10000 && Id<10000 &&
        FParse::Value(FCommandLine::Get(),TEXT("VergeFrom="),Start) && FMath::IsFinite(Start))
        Pass={Id,Start};
    return Pass;
}
// Opt-in contiguous highway probe. Do not infer a turn across a
// differently directed edge or silently run past a held branch.
const Saddle::FRoad* Through155(const Saddle::FRoad& Road,int32 Sign) const
{
    if (!Road.bFourLane || !FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("Through155"))) return nullptr;
    return Saddle::Roads().FindByPredicate([&](const auto& N)
    {
        return N.bFourLane && (Sign>0 ? N.A==Road.B : N.B==Road.A);
    });
}
bool WoodWarmed=false;
#include "PaddlesDrive.inl"
#include "RanchProbe.inl"
#include "ExpansionRide.inl"

bool MapCPlan()
{
    auto& L=Lap;
    const auto Args=FCommandLine::Get();
    FParse::Value(Args,TEXT("MapCRoute="),L.Route);
    const bool Alternate=FParse::Param(Args,TEXT("MapCLine"));
    L.Real=FParse::Param(Args,TEXT("MapCReal"));
    L.Metrics=L.Real && FParse::Param(Args,TEXT("PaceMetrics"));
    L.Hands=L.Metrics && L.Route==11 && FParse::Param(Args,TEXT("P2Hands"));
    L.Switches=L.Metrics && L.Route==11 && FParse::Param(Args,TEXT("P2Settings")) &&
        FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("CountyReloadGraphics"));
    L.PaceClock=L.Real && ((L.Route==11 && (LightingPace() || !ExpansionPasses.IsEmpty())) || FParse::Param(Args,TEXT("PaceClock")));
    const bool FastRoad=((L.Real && (L.Route==3 || L.Route==4)) || L.Route>=12) && FParse::Param(Args,TEXT("PaceFast"));
    L.Capture=FParse::Param(Args,TEXT("MapCShots"));
    L.Slow=L.Capture && FParse::Param(Args,TEXT("LandSlow"));
    L.Wood=FParse::Param(Args,TEXT("WoodPass"));
    L.Mailbox=L.Wood && FParse::Param(Args,TEXT("MailboxPass"));
    L.Glance=L.Wood && FParse::Param(Args,TEXT("WoodGlance"));
    L.River=FParse::Param(Args,TEXT("RiverPass"));
    L.Witness=!L.Real && !L.Capture && L.Route==4 && FParse::Param(Args,TEXT("FarmWitness"));
    L.FarmClip=L.River && L.Route==4 && FParse::Param(Args,TEXT("FarmClip"));
    L.Coast=L.Witness && FParse::Param(Args,TEXT("FarmCoast"));
    if (L.Route==25 && FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("Miltown")))
    {
        // Keep the 1.45 s steering preview on faster highway probes only.
        L.bMillHighway=FParse::Param(Args,TEXT("MillHighway"));
        FParse::Value(Args,TEXT("MillWatch="),L.MillWatch);
        FParse::Value(Args,TEXT("MillLook="),L.MillLook);
        if (L.MillWatch<0. || L.MillWatch>200. || FMath::Abs(L.MillLook)>78.) return false;
        int32 Trip=MillSerial;
        TArray<FString> Data;
        if (!Trip)
        {
            if (!FParse::Value(Args,TEXT("MillTrip="),Trip)) return false;
            MillSerial=MillFinal=Trip;
            FParse::Value(Args,TEXT("MillLast="),MillFinal);
        }
        if (Trip<37 && FParse::Param(Args,TEXT("TerraceSweep"))) L.MillWatch=0.;
        // Named West Bank field interiors only. These short rides must keep two
        // grass contacts. The normal route witnesses still reject grass.
        if (FParse::Param(Args,TEXT("WestBedTest")) && FParse::Param(Args,TEXT("WestBank01")))
        {
            if (Trip<55 || Trip>57 || MillFinal>57 || MillFinal<Trip) return false;
            static const FVector Beds[]={
                {-9793.798, -3059.447, -162.35},
                {-9857.402, -1740.997, 146.14},
                {-7821.142, -4736.835, -134.66}
            };
            const auto& Anchor=Beds[Trip-55];
            const FVector Heading=FRotator(0.,Anchor.Z,0.).Vector();
            L.bFieldSample=true;
            L.Legs.Add(0); // no road identity inside the field
            for (int32 J=0; J<=160; ++J)
            {
                L.Points.Add(FVector(Anchor.X,Anchor.Y,0.)+Heading*(J*.25-20.));
                L.Meters.Add(J*.25);
                L.Limit.Add(5.);
            }
            return true;
        }
        const int32 LastTrip=FParse::Param(Args,TEXT("WestBank01")) ? 54 : FParse::Param(Args,TEXT("TerraceMilk")) ? 48 : 20;
        if (Trip<1 || Trip>LastTrip || MillFinal>LastTrip || MillFinal<Trip ||
            !FFileHelper::LoadFileToStringArray(Data,*(Saddle::Directory()/((Trip==54 && FParse::Param(Args,TEXT("HRProbe")) && FParse::Param(Args,TEXT("Hemingway01"))) ? FString(TEXT("HR/N108.txt")) : FString::Printf(TEXT("MillTrip%d.txt"),Trip)))) ||
            Data.Num()<100) return false;
        TArray<FString> Fields;
        Data[0].ParseIntoArrayWS(Fields);
        if (Fields.Num()<3) return false;
        L.MillStart=FCString::Atod(*Fields[0]);
        L.StandAt=FCString::Atod(*Fields[1]);
        for (int32 I=2; I<Fields.Num(); ++I)
        {
            const int32 Id=FCString::Atoi(*Fields[I]);
            if (!Id || !Saddle::ByRoad(FMath::Abs(Id))) return false;
            L.Legs.Add(Id);
        }
        for (int32 I=1; I<Data.Num(); ++I)
        {
            if (Data[I].ParseIntoArrayWS(Fields)!=3) return false;
            const FVector Point(FCString::Atod(*Fields[0]),FCString::Atod(*Fields[1]),0.);
            const double Speed=FCString::Atod(*Fields[2]);
            if (Point.ContainsNaN() || Point.GetAbsMax()>12000. || !(Speed>0. && Speed<22.)) return false;
            L.Meters.Add(L.Points.IsEmpty()?0.:L.Meters.Last()+FVector::Dist2D(Point,L.Points.Last()));
            L.Points.Add(Point);
            L.Limit.Add(Speed);
        }
        return true;
    }
    if (L.Witness)
    {
        L.ContactLedger=TEXT("step,end,face,z,nx,ny,nz,kind,grip,soundSurface,throttle,frontBrake,rearBrake\n");
        L.ContactLedger.Reserve(16000000);
    }
    Visit.Active=FParse::Param(Args,TEXT("PaddlesVisit"));
    Visit.Miss=FParse::Param(Args,TEXT("PaddlesMiss"));
    if (Visit.Miss && !Visit.Active) return false;
    // Keep the diagnostic visit separate from the standard real-time lap.
    const bool SitePace=FParse::Param(Args,TEXT("PaddlesPace"));
    if (SitePace && (!Visit.Miss || !L.Real || L.Capture)) return false;
    if (Visit.Active && (L.Route!=3 || !Saddle::IsPilot() || (L.Real && !SitePace) || L.Slow || L.Wood)) return false;
    L.Living=L.Wood || FParse::Param(Args,TEXT("LivingPass"));
    if (L.Wood) Saddle::TraceChanges=true;
    if (L.Living && (!L.Capture || L.Real || L.Slow || !Saddle::IsHymnal() || L.Route!=7)) return false;
    if (L.River)
    {
        if (!L.Capture || L.Real || L.Slow || L.Living || !Saddle::IsPilot() || (!Visit.Active && L.Route!=4)) return false;
        L.Living=true;
    }
    if (L.Slow && L.Route==4) L.NextShot=790.;
    if (Saddle::IsHymnal())
    {
        const bool Active=Saddle::ByRoad(3)!=nullptr;
        if (L.Route==7 && Active) L.Legs={1,3,-3,2};
        else if (L.Route==8 && Active) L.Legs={-2,3,-3,-1};
        else if (L.Route==9 || L.Route==10)
        {
            const int32 Sign=L.Route==9 ? 1:-1;
            if (Active && Sign>0) L.Legs={1,2};
            else if (Active) L.Legs={-2,-1};
            else L.Legs={Sign};
            for (int32 I=0;I<=1060;++I)
            {
                const double Station=Sign>0 ? 125.+I*.25 : 390.-I*.25;
                const double S=Active && Station>Saddle::ByRoad(1)->End ? Station+10. : Station;
                auto Point=StudyPoint(FireTower::Data(),S,Sign*.60);
                L.Meters.Add(I==0 ? 0.:L.Meters.Last()+FVector::Dist2D(Point,L.Points.Last()));
                L.Points.Add(Point);
                L.Limit.Add(9.4);
            }
            return true;
        }
        else return false;
    }
    else if (Saddle::IsPilot() && L.Route==11)
    {
        if (L.Real && L.Capture) return false;
        if (LightingPace() && !L.Real) return false;
        L.VergeClip=L.Capture && FParse::Param(Args,TEXT("VergeClip"));
        if (L.VergeClip) L.Living=true;
        const auto Pass=VergePass();
        // A straight-line probe for rendering at speed. Independent of the
        // existing route 4 line test and of every motorcycle tuning value.
        const int32 ProbeRoad=FMath::Abs(Pass.SignedRoad);
        L.PeripheryCrossing=L.Real && Pass.SignedRoad==-19 && FParse::Param(Args,TEXT("CountyTest")) &&
            FParse::Param(Args,TEXT("P021Capture")) && FParse::Param(Args,TEXT("PeripheryCrossing"));
        L.MotionStraight=Pass.SignedRoad==72 && L.Real && FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("MotionStraight"));
        L.ShiftToSecond=L.PeripheryCrossing && FParse::Param(Args,TEXT("PeripherySecond"));
        const bool FastProbe=L.Real && FParse::Param(Args,TEXT("CountyTest")) &&
            FParse::Param(Args,TEXT("GraphicsFast")) &&
            (ProbeRoad==19 || (Saddle::Expansion02() && (ProbeRoad==5 || ProbeRoad==69)));
        const bool ShadeCheck=FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("P021ShadeCheck"));
        const bool Creep=L.Real && (ShadeCheck || FParse::Param(Args,TEXT("P021Capture"))) && FParse::Param(Args,TEXT("P021Slow"));
        const auto* Road=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
        if (!Road) return false;
        const int32 Sign=Pass.SignedRoad>0 ? 1 : -1;
        L.Legs={Pass.SignedRoad};
        if (FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("RanchDrive")))
            return RanchApproach(*Road,Pass);
        int32 LengthM=82;
        if (Saddle::Roads01() && FParse::Param(Args,TEXT("CountyTest")))
            FParse::Value(Args,TEXT("VergeLengthM="),LengthM);
        if (LengthM<82 || LengthM>4000)
            return false;
        // Timing passes on the direct loop cross two unaddressed gravel
        // junctions where the hill pull-in diverges and rejoins the loop.
        if (ProbeRoad==215 && FParse::Param(Args,TEXT("GapCombined")) &&
            FParse::Param(Args,TEXT("CountyTest")) && L.Real)
        {
            for (const double ForkStation:{1046.,1110.})
            {
                const double ForkM=Sign*(ForkStation-Pass.LocalM);
                L.PublicStops.Emplace(ForkM-8.,ForkM+8.);
            }
        }
        double Origin=Pass.LocalM;
        for (int32 I=0;I<=LengthM*4;++I)
        {
            double Local=Origin+Sign*I*.25;
            if (I && (Local<0. || Local>Road->Length))
            {
                if (const auto* Next=Through155(*Road,Sign))
                {
                    Origin+=Sign>0 ? -Road->Length : Next->Length;
                    Road=Next;
                    Local=Origin+Sign*I*.25;
                    L.Legs.Add(Sign*int32(Road->Road));
                }
            }
            if (Local<0. || Local>Road->Length)
            {
                // Short observation near a dead end. The normal 82 m timing leg
                // would run past the cap. Never extend the road for a capture.
                if (Creep && I>=49 && FParse::Param(Args,TEXT("CountyTest")) &&
                    FParse::Param(Args,TEXT("P021ShortApproach"))) break;
                return false;
            }
            const auto Point=StudyPoint(FireTower::Data(),Road->Begin+Local,Sign*Road->DriveOffset(Local,.60));
            L.Meters.Add(I ? L.Meters.Last()+FVector::Dist2D(Point,L.Points.Last()) : 0.);
            L.Points.Add(Point);
            L.Limit.Add(L.MotionStraight ? 51.4 : L.PeripheryCrossing ? 27. : Creep ? 2.35 : FastProbe ? 16. : 8.);
        }
        return true;
    }
    else if (Saddle::Expansion02() && L.Route>=12)
    {
        if (!ExpansionPlan()) return false;
    }
    else if (L.Route==1) L.Legs={-19,20,61,21,62,19};
    else if (L.Route==2) L.Legs={-19,-62,-21,-61,-20,19};
    else if (L.Route==3) L.Legs={-19,20,61,22,63,-63,-22,21,62,19};
    else if (Saddle::IsPilot() && L.Route==4) L.Legs={-19,-201,202,-202,201,19};
    else if (Saddle::IsPilot() && L.Route==5) L.Legs={-19,20,61,21,62,202,-202,-62,-21,-61,-20,19};
    else if (L.Route==6)
    {
        // A short matched, powered run past both possible T locations.
        if (Saddle::IsPilot()) L.Legs={-201,-62};
        else L.Legs={-62};
        const auto& Data=FireTower::Data();
        for (int32 I=0;I<=1060;++I)
        {
            double Local=305.-I*.25;
            const auto* Part=Saddle::ByRoad(62);
            if (Local>Part->Length)
            {
                Local-=Part->Length;
                Part=Saddle::ByRoad(201);
            }
            const auto Point=StudyPoint(Data,Part->Begin+Local,-.60);
            L.Meters.Add(I==0 ? 0.:L.Meters.Last()+FVector::Dist2D(Point,L.Points.Last()));
            L.Points.Add(Point);
            L.Limit.Add(9.4);
        }
        return true;
    }
    else return false;
    if (Saddle::IsPilot() && L.Route<=3)
    {
        const int32 I=L.Legs.IndexOfByPredicate([](int32 K){return FMath::Abs(K)==62;});
        if (I==INDEX_NONE) return false;
        if (L.Legs[I]>0) L.Legs.Insert(201,I+1);
        else L.Legs.Insert(-201,I);
        if (L.Route==3 && FParse::Param(Args,TEXT("P2Soak")))
        {
            // Repeat the connected loop at J022. No respawn, pause or clock seek.
            if (Visit.Active || FastRoad || L.Capture) return false;
            L.Soak=true;
            L.Legs.Pop();
            for (int32 Pass=1;Pass<3;++Pass)
                L.Legs.Append({20,61,22,63,-63,-22,21,62,201});
            L.Legs.Add(19);
        }
    }
    // Test-only polylines steer the physical rider through the new public junctions.
    // No physics state, production vehicle inputs or collision queries depend on this file.
    const bool Stops=L.Route==23 || L.Route==24;
    struct FArc { int32 Leg, Center; TArray<FVector> Route; };
    TArray<FArc> Arcs;
    if (Stops)
    {
        TArray<FString> Rows;
        if (!FParse::Param(Args,TEXT("GapCombined")) || !FParse::Param(Args,TEXT("CountyTest")) ||
            !FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/FString::Printf(TEXT("Trip%d.txt"),L.Route))) ||
            Rows.Num()>26000) return false;
        for (const FString& Row:Rows)
        {
            TArray<FString> Fields;
            if (Row.ParseIntoArrayWS(Fields)!=5) return false;
            const int32 Id=FCString::Atoi(*Fields[0]), Center=FCString::Atoi(*Fields[1]);
            if (Arcs.IsEmpty() || Arcs.Last().Center!=Center)
            {
                FArc& Arc=Arcs.AddDefaulted_GetRef();
                Arc.Leg=Id; Arc.Center=Center;
            }
            const FVector Guide(FCString::Atod(*Fields[2]),FCString::Atod(*Fields[3]),FCString::Atod(*Fields[4]));
            if (!(Guide.X>-6600. && Guide.X<6250. && Guide.Y>1800. && Guide.Y<11000. && Guide.Z>2. && Guide.Z<8.)) return false;
            Arcs.Last().Route.Add(Guide);
        }
        if (Arcs.Num()<3 || Arcs.Num()>7) return false;
    }
    int32 Fitted=0;
    auto Add=[&](FVector Point,double Speed)
    {
        const double Span=L.Points.IsEmpty() ? 0. : FVector::Dist2D(Point,L.Points.Last());
        if (!L.Points.IsEmpty() && Span<.01) return;
        const double Along=L.Points.IsEmpty() ? 0. : L.Meters.Last()+Span;
        L.Meters.Add(Along);
        L.Points.Add(Point);
        L.Limit.Add(L.Slow ? FMath::Min(Speed,4.6) : Speed);
    };
    const auto& Mesh=FireTower::Data();
    for (int32 I=0;I<L.Legs.Num();++I)
    {
        const int32 Leg=L.Legs[I], Sign=Leg<0 ? -1:1;
        // Direct visitors have already turned around inside the yard.
        if (Visit.Active && !Visit.Miss && Leg==-63) continue;
        const auto* Road=Saddle::ByRoad(FMath::Abs(Leg));
        if (!Road) return false;
        const bool Shuttle=((L.Route==16 || L.Route==19) && Road->Road==68) || (L.Route==20 && Road->Road==72);
        const bool ReverseHere=Shuttle && I>0 && L.Legs[I-1]==-Leg;
        const bool ReverseNext=Shuttle && I+1<L.Legs.Num() && L.Legs[I+1]==-Leg;
        // Keep the delayed-read reversal just past request on either yard.
        const double Reversal=L.Route==19 && FParse::Param(Args,TEXT("Expansion03")) ? 278. : 398.;
        const double FarTurn=L.Route==20 ? 4000. : L.Route==19 ? Reversal:770.;
        const double Spin=Road->Begin+(Sign>0 ? FarTurn:125.);
        const double PrevSpin=Road->Begin+(Sign>0 ? 125.:FarTurn);
        const bool PadEnd=Saddle::IsHymnal() && Road->Road==3;
        const bool Turn=PadEnd || Road->Road==63 || Road->Road==202;
        const double TurnEnd=Road->End-(Road->Road==202 ? 18.:0.);
        const double A=Sign>0 ? Road->Begin : TurnEnd;
        const double B=Sign>0 ? TurnEnd : Road->Begin;
        const bool Last=I==L.Legs.Num()-1;
        const bool Circuit=L.Route>=21 && L.Route<=24;
        auto ShelterTurn=[&](int32 Other)
        {
            return Circuit && L.Legs.IsValidIndex(Other) &&
                (Road->Road==163 || FMath::Abs(L.Legs[Other])==163);
        };
        auto Trim=[&](int32 Other)
        {
            if (ShelterTurn(Other))
                return Road->Road==79 || FMath::Abs(L.Legs[Other])==79 ? 5.75 : 7.;
            const auto* Adjacent=Saddle::ByRoad(FMath::Abs(L.Legs[Other]));
            // The wider paved footprint delays the turn until much nearer
            // the junction on the highway than on the side road.
            if (Road->bFourLane) return 7.;
            return Adjacent && Adjacent->bFourLane ? 11. : 8.;
        };
        // The workshop apron now warms cell 2005. Start the two cold-page
        // probes further down Workshop Drive with -SaddleStart=160.
        const bool Cold=(L.Route==16 || L.Route==19) && FParse::Param(Args,TEXT("Expansion03"));
        const double Workshop=Cold ? 160. : Road->End-22.;
        const double Start=ReverseHere ? PrevSpin : I==0 ? (Saddle::IsHymnal() ? (Sign==1 ? 125.:400.) : Workshop) : A+Sign*(Turn && Sign<0 ? 0.:Trim(I-1));
        const double Goal=ReverseNext ? Spin : Last ? (Saddle::IsHymnal() ? (Sign==1 ? 425.:125.) : Workshop) : B-Sign*(Turn && Sign>0 ? 0.:Trim(I+1));
        auto Point=[&](double Station)
        {
            if (Shuttle)
            {
                const double Gap=FMath::Min(ReverseHere ? FMath::Abs(Start-Station) : 100.,
                    ReverseNext ? FMath::Abs(Goal-Station) : 100.);
                return StudyPoint(Mesh,Station,Sign*FMath::Lerp(3.1,.60,FMath::SmoothStep(0.,19.,Gap)));
            }
            if (PadEnd)
            {
                // The reserved bulb lies to the right of the last tangent.
                const double Flare=FMath::SmoothStep(-18.,0.,Station-TurnEnd);
                const auto K=Mesh.At(TurnEnd);
                // Optional repeatable line test. Approach the driveway side,
                // aim along the ridge, cross it and pass on the farm side.
                double Lane=Sign*(.60+3.90*Flare);
                if (Alternate)
                {
                    const double D=Station-Road->Begin;
                    const auto Ramp=[D](double A0,double A1){return FMath::SmoothStep(A0,A1,D);};
                    const double Target=1.35*(1.-Ramp(270.,308.))+
                        .75*Ramp(330.,345.)-2.1*Ramp(345.,380.);
                    Lane=FMath::Lerp(Lane,Target,Ramp(35.,90.)*(1.-Ramp(512.,535.)));
                }
                return StudyPoint(Mesh,Station,Lane)+
                    FVector(-2495.25-K.X,11560.82-K.Y,0.)*Flare;
            }
            const double Flare=Turn ? FMath::SmoothStep(-11.,-.5,Station-TurnEnd) : 0.;
            // At either end of narrow Shelter use the centre of the shared
            // gravel. The generic right offset clips the earth inside N077.
            double Lane=Road->DriveOffset(Station-Road->Begin,.60);
            if (ShelterTurn(I-1)) Lane*=FMath::SmoothStep(8.,24.,FMath::Abs(Station-A));
            if (ShelterTurn(I+1)) Lane*=FMath::SmoothStep(8.,24.,FMath::Abs(Station-B));
            return StudyPoint(Mesh,Station,Sign*(Lane+3.90*Flare));
        };
        if (ReverseHere)
        {
            // Powered U-turn across the empty, supported carriageway and shoulder.
            const FVector F=StudyAxis(Mesh,Start,-Sign),Right(-F.Y,F.X,0.);
            for (int32 J=1;J<42;++J)
            {
                const double Angle=UE_DOUBLE_PI*J/42.;
                Add(StudyPoint(Mesh,Start)+(F*FMath::Sin(Angle)+Right*FMath::Cos(Angle))*3.1,2.85);
            }
        }
        else if (Turn && Sign<0)
        {
            // One broad left semicircle on the supported turning pad.
            const auto K=Mesh.At(A);
            const FVector F(K.TX,K.TY,0.), Right(-K.TY,K.TX,0.);
            for (int32 J=1;J<56;++J)
            {
                const double Angle=UE_DOUBLE_PI*J/56.;
                Add((PadEnd ? FVector(-2495.25,11560.82,K.Z) : FVector(K.X,K.Y,K.Z))+(F*FMath::Sin(Angle)+Right*FMath::Cos(Angle))*4.5,2.85);
            }
        }
        else if (I && Trim(I-1)!=8.)
        {
            // Join the actual lane tangents. The shared node sits on the
            // double yellow, so using it as a control point cuts across lanes.
            const auto* PriorRoad=Saddle::ByRoad(FMath::Abs(L.Legs[I-1]));
            const int32 PriorSign=L.Legs[I-1]>0 ? 1:-1;
            const double Back=ShelterTurn(I-1) ? Trim(I-1) : PriorRoad->bFourLane ? 7. : 11.;
            const double Before=PriorSign>0 ? PriorRoad->End-Back : PriorRoad->Begin+Back;
            const FVector From=L.Points.Last(),To=Point(Start);
            const FVector In=StudyAxis(Mesh,Before,PriorSign),Out=StudyAxis(Mesh,Start,Sign);
            double Ratio=.37;
            if (ShelterTurn(I-1))
                Ratio=Road->Road==79 || PriorRoad->Road==79 ? .51 : .43;
            else if (Circuit && PriorRoad->bFourLane && In.X*Out.Y-In.Y*Out.X>0.)
                Ratio=.47; // stay in the outer lane longer before a right turn
            const double Handle=FVector::Dist2D(From,To)*Ratio;
            const FVector C1=From+In*Handle,C2=To-Out*Handle;
            for (int32 J=1;J<80;++J)
            {
                const double T=J/80.,U=1.-T;
                Add(From*(U*U*U)+C1*(3.*U*U*T)+C2*(3.*U*T*T)+To*(T*T*T),3.2);
            }
        }
        else if (I)
        {
            const FVector From=L.Points.Last(),To=Point(Start),Pivot=StudyPoint(Mesh,A,0.);
            for (int32 J=1;J<60;++J)
            {
                const double T=J/60.;
                Add(FMath::Lerp(FMath::Lerp(From,Pivot,T),FMath::Lerp(Pivot,To,T),T),3.2);
            }
        }
        if (Visit.Active && Leg==63) Visit.Fork=L.Meters.Last()-8.;
        if (Visit.Active && Leg==(Visit.Miss ? -63 : 63))
        {
            Visit.Detour(L,Add,Point,Road->Begin,Start,Road->Begin+8.,Sign);
            UE_LOG(LogTemp,Display,TEXT("Paddles distances fork=%.3f turn=%.3f exit=%.3f"),Visit.Fork,Visit.Turn,Visit.Exit);
            continue;
        }
        for (double S=Start;(Goal-S)*Sign>0.;S+=Sign*.25)
        {
            const double Margin=FMath::Min(FMath::Abs((ReverseHere ? Start:A)-S),FMath::Abs((ReverseNext ? Goal:B)-S));
            if (Stops)
            {
                // Replace only the 20 m around each turn. The outbound and reciprocal
                // laps follow different turning arcs and traverse M2 in opposite directions.
                const FArc* Insert=Arcs.FindByPredicate([&](const FArc& Arc)
                {
                    return Arc.Leg==Leg && FMath::Abs(S-Road->Begin-Arc.Center)<=10.;
                });
                if (Insert)
                {
                    const double BeginM=L.Meters.Last();
                    for (const FVector& Q:Insert->Route)
                        Add(FVector(Q.X,Q.Y,0.),Q.Z);
                    UE_LOG(LogTemp,Display,TEXT("GapTrip entry=%d center=%d along=%.2f end=%.2f"),Leg,Insert->Center,BeginM,L.Meters.Last());
                    S=Road->Begin+Insert->Center+Sign*10.;
                    L.PublicStops.Emplace(BeginM,L.Meters.Last());
                    ++Fitted;
                    continue;
                }
            }
            Add(Point(S),Margin<21. ? 3.2 : FastRoad && !Turn && Margin>40. ? 16. : 9.4);
        }
        Add(Point(Goal),3.2);
    }
    if (Stops && Fitted!=Arcs.Num()) return false;
    // Anticipate sharp bends and brake before the steering demand arrives.
    for (int32 I=12;I+12<L.Points.Num();++I)
    {
        const auto U=L.Points[I]-L.Points[I-12], V=L.Points[I+12]-L.Points[I];
        const double Curvature=2.*FMath::Abs(U.X*V.Y-U.Y*V.X)/
            FMath::Max(.001,U.Size2D()*V.Size2D()*(U+V).Size2D());
        L.Limit[I]=FMath::Min(L.Limit[I],FMath::Max(2.85,FMath::Sqrt(1.55/(Curvature+.001))));
    }
    if (L.Witness && FParse::Param(Args,TEXT("FarmCrawl")))
        for (int32 I=0;I<L.Points.Num();++I)
            if (FMath::Abs(L.Meters[I]-923.)<44. || FMath::Abs(L.Meters[I]-2096.)<44.)
                L.Limit[I]=FMath::Min(L.Limit[I],2.35);
    for (int32 I=L.Points.Num()-2;I>=0;--I)
        L.Limit[I]=FMath::Min(L.Limit[I],FMath::Sqrt(FMath::Square(L.Limit[I+1])+3.*(L.Meters[I+1]-L.Meters[I])));
    return true;
}

#include "ExpansionChecks.inl"
#include "ExpansionBridgeChecks.inl"

bool bWestViews=false;
void MapCLap(AMotorcyclePawn& Bike,float Dt)
{
    if (bWestViews) { MapCViews(Bike); return; }
    if (FParse::Param(FCommandLine::Get(),TEXT("ExpansionBridgeChecks"))) { CheckExpansionBridges(Bike); return; }
    if (ExpansionPhotos(Bike)) return;
    const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("ExpansionViews"));
    const bool Fault=FParse::Param(FCommandLine::Get(),TEXT("ExpansionFault"));
    if (Photos || Fault || FParse::Param(FCommandLine::Get(),TEXT("ExpansionRoundTrips")))
    {
        BoundaryStudy(Bike,Dt,Photos,Fault);
        return;
    }
    // Drain the validation-only asynchronous texture copies after the last
    // lap CSV and ledger are closed. No GPU waits on any measured frame.
    if (DeliveryDrain)
    {
        if (!--DeliveryDrain) Finish();
        return;
    }
    if (!Lap.Frames && StageExpansionPace(Bike)) return;
    if (Frame<60 && FParse::Param(FCommandLine::Get(),TEXT("P2Pause")))
    {
        auto* PC=CastChecked<ARiderController>(Bike.GetController());
        if (Frame==18 || Frame==38)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Pressed,1.f));
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Released,0.f));
        }
        if ((Frame==21 || Frame==26 || Frame==32) &&
            FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("CountyReloadGraphics")) &&
            FParse::Param(FCommandLine::Get(),TEXT("P2PauseSet")))
        {
            auto S=CountyGraphics::Current();
            S.Light=1;
            S.Cycle=Frame==26;
            Check(PC->Experience && PC->Experience->Screen==FPlayerExperience::EScreen::Pause &&
                CountyGraphics::Apply(S) && CountyGraphics::Current().Cycle==S.Cycle &&
                CountyGraphics::Current().Light==1,TEXT("P02 parked lighting settings"));
            UE_LOG(LogTemp,Display,TEXT("P02 paused lighting cycle=%d frame=%llu"),S.Cycle,GFrameCounter);
        }
        if (Frame==29 || Frame==49)
        {
            const auto Expected=Frame==29 ? FPlayerExperience::EScreen::Pause : FPlayerExperience::EScreen::Ride;
            Check(PC->Experience && PC->Experience->Screen==Expected,TEXT("P02 pause transition"));
            UE_LOG(LogTemp,Display,TEXT("P02 pause frame=%llu expected=%d errors=%d"),GFrameCounter,int32(Expected),Failures);
        }
        if (Frame>=18 && Frame<38) return;
    }
    // In a focused segment test, stage the distant start during the
    // existing warmup. Keep the actual start and all timing samples.
    if (Frame<60 && Saddle::Expansion() && !FCString::Stristr(FCommandLine::Get(),TEXT("MillTrip=")))
    {
        const auto Pass=VergePass();
        const auto* Road=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
        if (Road)
        {
            const auto K=FireTower::Data().At(Road->Begin+Pass.LocalM);
            const FVector StartM(K.X,K.Y,K.Z);
            // Before a remote test spawn, the normal pawn still reports home.
            // Let the test own staging only until it can park on a live page.
            const bool Ready=Saddle::PinCells(StartM,Bike.GetSafePose().GetLocation()*.01);
            if (!Ready || Boundary.Staging)
            {
                Boundary.Staging=!Ready;
                Bike.SetActorTickEnabled(Ready);
            }
        }
    }
    if (Frame<60 && FParse::Param(FCommandLine::Get(),TEXT("VergeSettle")) && Saddle::IsPilot())
    {
        int32 Route=0;
        if (FParse::Value(FCommandLine::Get(),TEXT("MapCRoute="),Route) && Route==11)
        {
            const auto Pass=VergePass();
            const auto* Road=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
            FTransform Pose;
            if (Road && FireTower::SpawnOn(Road->Edge,Pass.LocalM,Pass.SignedRoad>0 ? 1:-1,Pose))
            {
                Bike.TestRide().Park(Pose);
                Bike.UpdateView(1.f/60,0.f);
                Bike.UpdateEnvironment();
            }
        }
    }
    if (Frame<60) return;
    // Optional sparse moving witnesses, always separate from timing runs.
    if ((Lap.Frames==154 || Lap.Frames==155 || Lap.Frames==156 || Lap.Frames==279) &&
        !ExpansionPasses.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("PowerWitness")))
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Living_0_%02d_%03d"),VergePassIndex,Lap.Frames),false,false);
    }
    if (Lap.Frames==240 && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("Through155")))
    {
        const auto Eye=Bike.Helmet->GetComponentTransform();
        UE_LOG(LogTemp,Display,TEXT("Living011 moving pitch=%.3f hfov=%.3f eye offset cm=%s"),
            Eye.Rotator().Pitch,Bike.Helmet->FieldOfView,
            *Bike.GetActorTransform().InverseTransformPosition(Eye.GetLocation()).ToString());
    }
    auto& L=Lap;
    auto& R=Bike.TestRide();
    auto& C=Course.Input;
    const double Now=FPlatformTime::Seconds();
    if (!L.Frames)
    {
        if (!Saddle::IsNetwork() || (L.Points.IsEmpty() && !MapCPlan()) || (L.Route!=11 && L.Route!=25 && !Saddle::IsHymnal() &&
            (R.CountyPose.RoadId!=19 || R.CountyPose.Direction!=-1 ||
            (L.Route!=6 && FVector::Dist2D(Bike.GetActorLocation()*.01,L.Points[0])>.5))))
        {
            Check(false,TEXT("MapCLap needs Workshop launch facing J022"));
            Finish();
            return;
        }
        if (L.Route==25)
        {
            // A new powered witness may begin several districts away. Stage at
            // rest, outside the measured run. Retain the normal pin guard in motion.
            Bike.SetActorTickEnabled(false);
            if (!Saddle::PinCells(L.Points[0],Bike.GetSafePose().GetLocation()*.01))
            {
                if (++MillWait>900) { Check(false,TEXT("Miltown remote contact timeout")); Finish(); }
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("Miltown powered trip=%d start=%.2f stand=%.2f waited=%d"),MillSerial,L.MillStart,L.StandAt,MillWait);
        }
        if (L.Route>=12 && !DistrictRun.Warm) DistrictRun.Start=Bike.GetActorTransform();
        Bike.SetActorTickEnabled(false);
        if (L.Route==11 && FParse::Param(FCommandLine::Get(),TEXT("P021Capture")))
        {
            if (auto* Rider=Cast<ARiderController>(Bike.GetController()))
            {
                if (FParse::Param(FCommandLine::Get(),TEXT("P021High"))) Rider->bHighBeam=true;
                UE_LOG(LogTemp,Display,TEXT("P021 approach target=%.2f high=%d"),L.Limit[0],int32(Rider->bHighBeam));
            }
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("P2Inventory")))
        {
            TSet<UStaticMesh*> Unique;
            int32 Count=0;
            for (TObjectIterator<UStaticMeshComponent> It;It;++It)
            {
                UStaticMesh* Mesh=It->GetStaticMesh();
                if (!Mesh || It->GetWorld()!=Bike.GetWorld() || !It->IsRegistered() || Unique.Contains(Mesh)) continue;
                Unique.Add(Mesh);
                if (!Mesh->HasValidNaniteData()) continue;
                ++Count;
                UE_LOG(LogTemp,Display,TEXT("P02 nanite asset %s"),*Mesh->GetPathName());
            }
            UE_LOG(LogTemp,Display,TEXT("P02 meshes=%d nanite=%d"),Unique.Num(),Count);
        }
        if (L.Route==11)
        {
            const auto Pass=VergePass();
            const auto* Road=Saddle::ByRoad(FMath::Abs(Pass.SignedRoad));
            FTransform Pose;
            if (!Road || !FireTower::SpawnOn(Road->Edge,Pass.LocalM,Pass.SignedRoad>0 ? 1 : -1,Pose))
            {
                Check(false,TEXT("Verge pass staging"),Pass.SignedRoad,Pass.LocalM);
                Finish(); return;
            }
            R.Reset(Pose);
            UE_LOG(LogTemp,Display,TEXT("Verge pass=%d signedRoad=%d startM=%.2f"),VergePassIndex,Pass.SignedRoad,Pass.LocalM);
        }
        if (L.bFieldSample)
        {
            const auto Heading=(L.Points[1]-L.Points[0]).Rotation();
            auto Point=L.Points[0];
            Point.Z=210.;
            const auto Patch=CountySurface::Query(Point,Heading.Vector(),{});
            if (!Patch.bValid || Patch.Kind!=Kind::Grass)
            { Check(false,TEXT("Crop ground missing")); Finish(); return; }
            Point.Z=Patch.Z+.96;
            R.Reset(FTransform(Heading,Point*100.));
        }
        else if (L.Route==25)
        {
            FTransform Pose;
            const auto* StartRoad=Saddle::ByRoad(FMath::Abs(L.Legs[0]));
            if (!FireTower::SpawnOn(StartRoad->Edge,L.MillStart,L.Legs[0]>0?1:-1,Pose))
            { Check(false,TEXT("Miltown staging")); Finish(); return; }
            R.Reset(Pose);
        }
        if (L.Route==6)
        {
            const auto* Road=Saddle::ByRoad(-L.Legs[0]);
            FTransform Pose;
            if (!FireTower::SpawnOn(Road->Edge,305.-(Saddle::IsPilot() ? Saddle::ByRoad(62)->Length : 0.),-1,Pose))
            {
                Check(false,TEXT("Boathouse approach staging"));
                Finish(); return;
            }
            R.Reset(Pose);
        }
        if (Saddle::IsHymnal())
        {
            const bool Reverse=L.Legs[0]<0;
            const double Start=Reverse ? (Saddle::ByRoad(3) ? 400.:390.) : 125.;
            FTransform Pose;
            if (!FireTower::Spawn(Start,Reverse ? -1:1,Pose))
            {
                Check(false,TEXT("Bellflower staging"));
                Finish(); return;
            }
            R.Reset(Pose);
        }
        Saddle::EndSurvey();
        R.Manual.Reset();
        C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
        C.Sequence=1;
        C.SampleTimeSeconds=Now;
        Course.Events.Accept(C,Now,true);
        if (L.Route==6 || L.Route>=11 || Saddle::IsHymnal() || (L.Route==3 && L.Real))
        {
            // Reset clears contacts. A fast render frame may be shorter than
            // the 120 Hz physics step. Establish support at rest before timing.
            C.Clutch=1.f;
            C.RearBrake=.2f;
            R.Advance(1.f/60,C,&Course.Events);
            const int32 FirstId=FMath::Abs(L.Legs[0]);
            const auto SurfaceCode=R.CountyPose.MaterialId;
            const bool GravelRoad=FirstId==202 || (Saddle::Expansion02() && (SurfaceCode==2 || SurfaceCode==3));
            // Route 25 previously only staged the bike on sealed roads. Check
            // both wheels against the planned clay interval, independently of
            // the contact result. The final 18 m approach is chip seal.
            const bool ClayStart=L.Route==25 && FirstId==109 && L.MillStart<715.34 &&
                FMath::Abs(L.MillStart-520.)>3.;
            const bool BottomlandStart=L.Route==25 && (FirstId==125 || FirstId==126) &&
                FParse::Param(FCommandLine::Get(),TEXT("WestBank01")) && L.MillStart>35. && L.MillStart<Saddle::ByRoad(FirstId)->Length-35.;
            const auto StartKind=L.bFieldSample ? Kind::Grass : ((L.Route==11 && GravelRoad) || ClayStart || BottomlandStart) ? Kind::Gravel : Kind::Asphalt;
            if (L.Route==25 && FirstId>=76)
            {
                FTransform RecoveryPose;
                const bool Recovered=FireTower::RecoveryTarget(R.CountyPose,RecoveryPose);
                UE_LOG(LogTemp,Display,TEXT("Terrace start trip=%d road=%d s=%.2f kind=%d/%d expected=%d contact=%d/%d recovery=%d"),
                    MillSerial,FirstId,L.MillStart,int32(R.FrontPatch.Kind),int32(R.RearPatch.Kind),int32(StartKind),
                    int32(R.Wheels().Front.bContact),int32(R.Wheels().Rear.bContact),int32(Recovered));
            }
            Check(R.Wheels().Front.bContact && R.Wheels().Rear.bContact &&
                R.FrontPatch.Kind==StartKind && R.RearPatch.Kind==StartKind,
                TEXT("MapCLap powered start support"));
        }
        L.Dropped=R.Clock.DroppedSteps();
        if (L.Real)
        {
            L.Before=R.Clock.Total;
            if (FParse::Param(FCommandLine::Get(),TEXT("P021Events"))) L.Probe=MakeUnique<FProbeEvents>();
            L.FractionBefore=R.Clock.Fraction;
            L.TraceHitches=FParse::Param(FCommandLine::Get(),TEXT("MapCPacingTrace"));
            L.HadFocus=FApp::HasFocus();
        }
        if ((L.Witness || Saddle::IsHymnal() || Visit.Active) && !L.Capture)
        {
            RideTrace.Samples.Reserve(Visit.Active ? 73728 : 32768);
            if (L.Real) RideTrace.Views.Reserve(32768);
        }
        if (L.Real)
        {
            L.Wall.Reserve(L.Soak ? 250000 : 65536);
            L.Csv.Reserve(L.Soak ? 40000000 : 8388608);
            L.Csv=TEXT("frame,seconds,route_m,road,station,mps,wallMs,gameMs,renderMs,gpuMs,dropped,cell");
            if (L.Metrics) L.Csv+=TEXT(",ueFrame,rhiMs,hour,sunYaw,mirrorFrame,drawCalls,primitives,direction,swapMs,gameWaitMs,renderWaitMs");
            if (L.Metrics) L.Csv+=TEXT(",precise,handled,tickMs,stockIdleMs,stockLateMs,timerMs,timerLateMs,focused");
            L.Csv+=TEXT("\n");
        }
        UE_LOG(LogTemp,Display,TEXT("MapCLap start route=%d length=%.1f real=%d captures=%d hour=%.3f"),
            L.Route,L.Meters.Last(),int32(L.Real),int32(L.Capture),CountyClock::Hour(Bike.GetWorld()));
    }
    else if (L.Real)
    {
        const double Ms=1000.*(Now-L.LastWall);
        L.Wall.Add(float(Ms));
        if (L.Metrics && CountyGraphics::Graphics01() && IStreamingManager::Get().IsTextureStreamingEnabled())
            PeakOverBudget=FMath::Max(PeakOverBudget,IStreamingManager::Get().GetRenderAssetStreamingManager().GetMemoryOverBudget());
        L.Csv.Appendf(TEXT("%d,%.6f,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d"),L.Frames,L.Elapsed,
            L.Meters[L.Index],int32(R.CountyPose.RoadId),R.CountyPose.D,R.GetSignedSpeedKmh()/3.6,Ms,
            FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
            FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),int32(R.Clock.DroppedSteps()-L.Dropped),R.CountyPose.SurfaceOwner);
        // The elapsed interval ends here, before this frame advances the simulation.
        if (L.Metrics)
            L.Csv.Appendf(TEXT(",%llu,%.4f,%.7f,%.7f,%llu,%d,%d,%d,%.4f,%.4f,%.4f"),GFrameCounter,
                FPlatformTime::ToMilliseconds(GRHIThreadTime),CountyClock::Hour(Bike.GetWorld()),
                CountySky::MeasuredSunYaw(Bike.GetWorld()),Saddle::MirrorFrame,
                GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0],int32(R.CountyPose.Direction),
                FPlatformTime::ToMilliseconds(GSwapBufferTime),
                FPlatformTime::ToMilliseconds(GGameThreadWaitTime),
                FPlatformTime::ToMilliseconds(GRenderThreadWaitTime));
        if (L.Metrics) FlintFramePace::AppendMetrics(L.Csv);
        L.Csv+=TEXT("\n");
        if (L.TraceHitches)
        {
            if (L.HadFocus!=FApp::HasFocus())
            {
                L.HadFocus=FApp::HasFocus();
                UE_LOG(LogTemp,Display,TEXT("Pacing focus=%d row=%d"),int32(L.HadFocus),L.Frames);
            }
            // Keep one periodic spike and up to three severe stalls. Allow
            // 12 recovery frames and a cooldown so writing cannot retrigger.
            const bool Small=!L.CapturedSmall && L.Elapsed>55. && Ms>=24.;
            if (!L.TraceFrame && L.SnapshotCount<4 && Now>=L.NextSnapshot &&
                (Small || Ms>=65.))
            {
                TRACE_CPUPROFILER_EVENT_SCOPE(FlintPacingTrigger);
                L.TraceFrame=L.Frames;
                if (Ms<65.) L.CapturedSmall=true;
                UE_LOG(LogTemp,Display,TEXT("Pacing trigger row=%d ms=%.4f ue=%llu focus=%d"),
                    L.Frames,Ms,GFrameCounter,int32(L.HadFocus));
            }
            if (L.TraceFrame && L.Frames>=L.TraceFrame+12)
            {
                const FString Path=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Pacing-%d.utrace"),L.TraceFrame);
                const double Start=FPlatformTime::Seconds();
                const bool Saved=FTraceAuxiliary::WriteSnapshot(*Path);
                L.NextSnapshot=FPlatformTime::Seconds()+10.;
                UE_LOG(LogTemp,Display,TEXT("Pacing snapshot row=%d trigger=%d saved=%d writeMs=%.3f"),
                    L.Frames,L.TraceFrame,int32(Saved),1000.*(FPlatformTime::Seconds()-Start));
                ++L.SnapshotCount;
                L.TraceFrame=0;
            }
        }
    }
    FProbeEvents::FRow* EventRow=L.Probe ? &L.Probe->Begin(L.Frames ? 1000.*(Now-L.LastWall) : 0.,
        R.CountyPose.RoadId*R.CountyPose.Direction,R.CountyPose.D,R.CountyPose.SurfaceOwner,R.Clock.Total) : nullptr;
    double EventStamp=0.;
    L.LastWall=Now;
    TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(FlintLapUpdate,L.TraceHitches);
    ++L.Frames;
    const float Delta=L.Real ? Dt : 1.f/60;
    double InputStamp=0.,Advanced=0.;
    if (L.Switches)
    {
        // Exercise the menu settings in an isolated test profile only.
        const int32 SettingIndex=FMath::Min(3,int32(L.Elapsed/3.));
        if (L.LastSetting!=SettingIndex)
        {
            auto S=CountyGraphics::Current();
            S.Mirrors=SettingIndex;
            if (!FParse::Param(FCommandLine::Get(),TEXT("P2RatesOnly")))
            {
                S.Light=1;
                S.Cycle=(SettingIndex==1 || SettingIndex==2) ? 1 : 0;
            }
            Check(CountyGraphics::Apply(S) && CountyGraphics::Current().Cycle==S.Cycle &&
                CountyGraphics::Current().Mirrors==SettingIndex,TEXT("P02 mirror and time change"));
            UE_LOG(LogTemp,Display,TEXT("P02 setting frame=%llu rate=%.1f cycle=%d hour=%.5f"),
                GFrameCounter,1./CountyGraphics::MirrorInterval(),S.Cycle,CountyClock::Hour(Bike.GetWorld()));
            L.LastSetting=SettingIndex;
        }
    }
    float Distance=0.f;
    bool Done=false;
    const bool TraceRide=(L.Witness || Saddle::IsHymnal() || Visit.Active) && !L.Capture;
    // Keep the ordinary powered route. In a capture-only pass render every
    // three 60 Hz updates (20 fps) through each window and its lead-in.
    // Screenshot readback latency must never feed back into the bike.
    // Continuous route 7 capture at 20 Hz of simulation time. Use path
    // distance across the cap, where station and travel direction reverse.
    const bool Warmup=L.Wood && !WoodWarmed && FParse::Param(FCommandLine::Get(),TEXT("WoodRepeat"));
    auto LivingWindow=[this,&R,&L,Warmup](double Lead) -> int32
    {
        if (L.VergeClip) return 0;
        if (Warmup) return INDEX_NONE;
        if (Visit.Active)
        {
            // Include the complete nose, semicircle and return to the shop.
            if (Visit.Miss && L.Meters[L.Index]>=Visit.Turn-160.-Lead && L.Meters[L.Index]<Visit.Turn-47.) return 1;
            return Visit.Window(L.Meters[L.Index],Lead);
        }
        if (L.River)
        {
            const double Along=L.Meters[L.Index];
            if (L.FarmClip)
            {
                if (Along>=909.-Lead && Along<934.) return 0;
                if (Along>=1288.-Lead && Along<1324.) return 1;
                if (Along>=2086.-Lead && Along<2108.) return 2;
                return INDEX_NONE;
            }
            if (Along>=887.-Lead && Along<1109.) return 0;
            if (Along>=1260.-Lead && Along<1546.) return 1;
            if (Along>=1860.-Lead && Along<2110.) return 2;
            return INDEX_NONE;
        }
        if (L.Wood)
        {
            const double Along=L.Meters[L.Index];
            if (L.Mailbox) return Along>=574.-Lead && Along<632. ? 0 : INDEX_NONE;
            return Along>=462.-Lead && Along<(L.Glance ? 613. : 974.) ? 0 : INDEX_NONE;
        }
        const auto& Site=R.CountyPose;
        if (Site.RoadId!=3) return INDEX_NONE;
        if (Site.Direction>0 && Site.D>=78.-Lead && Site.D<101.) return 0;
        if (Site.Direction>0 && Site.D>=477.-Lead && Site.D<510.) return 1;
        if (Site.Direction<0 && Site.D<=503.+Lead && Site.D>478.) return 2;
        return INDEX_NONE;
    };
    const int32 SampleSteps=L.Mailbox ? 1 : 3;
    const bool Compact=L.Route>=21 && L.Route<=25 && !L.Capture && FParse::Param(FCommandLine::Get(),TEXT("GapFast"));
    const int32 Updates=L.Real ? 1 : Compact ? (L.MillWatch>0. ? 6 : 112) : (L.Route==11 && L.Capture && !L.VergeClip ? 4 : (L.Living && LivingWindow(16.)!=INDEX_NONE ? SampleSteps : 20));
    // The powered test disables pawn ticking. Exercise sky motion explicitly
    // in the two lighting diagnostics, never charging readback time to it.
    if (L.VergeClip || L.PaceClock)
        CountyClock::Advance(Bike.GetWorld(),Delta*Updates);
    // Re-render a stationary eye for a second, then resume the same powered
    // state. No input or physics steps are injected during the hold.
    if (L.Mailbox && LivingWindow(0.)==0 && R.CountyPose.D>=445.72 && L.HeldFrames<60)
    {
        if (++L.HeldFrames==1 || L.HeldFrames==60)
        {
            const FVector Eye=Bike.Helmet->GetComponentLocation()*.01;
            UE_LOG(LogTemp,Display,TEXT("Mailbox hold %d s=%.4f t=%.4f eye=%s"),L.HeldFrames,R.CountyPose.D,L.Elapsed,*Eye.ToString());
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mailbox_%02d"),L.HeldFrames),false,false);
        }
        return;
    }
    if (TraceRide)
        R.ManualRecorder=[this](const UAssistedRide& Live,TConstArrayView<ERiderEvent>){
            RideTrace.Sample(Live,Lap.Frames);
#if WITH_EDITOR
            if (Lap.Witness)
            {
                // Unscored diagnostic only. Compare the actual event source
                // used by FlintEnvironment alongside the entering patches.
                auto End=[this](int32 Index,const CountySurface::FHit& Patch,EWheelSurface Sound)
                {
                    const auto& Input=Course.Input;
                    Lap.ContactLedger.Appendf(TEXT("%d,%d,%d,%.12f,%.12f,%.12f,%.12f,%d,%.6f,%d,%.6f,%.6f,%.6f\n"),
                        RideTrace.Samples.Num(),Index,Patch.WitnessFace,Patch.Z,Patch.Normal.X,Patch.Normal.Y,Patch.Normal.Z,
                        int32(Patch.Kind),Patch.Grip,int32(Sound),Input.Throttle,Input.FrontBrake,Input.RearBrake);
                };
                End(0,Live.FrontPatch,Live.Wheels().Front.Surface);
                End(1,Live.RearPatch,Live.Wheels().Rear.Surface);
            }
#endif
        };
    for (int32 Batch=0;Batch<Updates && !Failures && !Done;++Batch)
    {
        const FVector P=Bike.GetActorLocation()*.01;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // FarmClip compresses 3 or 20 simulated frames into one render.
        // Service the intermediate forest ticks at their actual positions.
        // The world supplies the remaining tick. Real-time runs never batch.
        if ((L.FarmClip || L.VergeClip) && Batch>0 && Saddle::Layer()>=2 && !Saddle::HoldWindow)
            SaddleWoods::Advance(P);
#endif
        const int32 Stop=FMath::Min(L.Index+16,L.Points.Num());
        for (int32 J=L.Index+1;J<Stop;++J)
            if (FVector::DistSquared2D(P,L.Points[J])<FVector::DistSquared2D(P,L.Points[L.Index])) L.Index=J;
        const double V=R.GetSignedSpeedKmh()/3.6,T=L.Elapsed;
        const double Progress=L.Meters[L.Index],Target=L.Limit[L.Index];
        if (Compact && Batch==0 && FParse::Param(FCommandLine::Get(),TEXT("ValleyLife")) &&
            FMath::Abs(P.X-5880.)<121. && FMath::Abs(P.Y-4295.)<55.)
        {
            const int32 Section=P.X>5970. ? (L.TrackWitness>=4 ? 5:1) :
                P.X<5812. ? 3 : FMath::Abs(P.X-5880.)<12. ? (L.TrackWitness>=3 ? 4:2) : 0;
            if (Section==L.TrackWitness+1)
            {
                ++L.TrackWitness;
                UE_LOG(LogTemp,Display,TEXT("ValleyOval route=%d section=%d at=%.2f,%.2f speed=%.2f mps"),
                    L.Route,Section,P.X,P.Y,V);
                if (FParse::Param(FCommandLine::Get(),TEXT("OvalViews")))
                    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Oval_%d_%d"),L.Route,Section),false,false);
            }
        }
        const double Ahead=V<5. ? FMath::Clamp(.88*V,2.75,4.) : FMath::Clamp(1.45*V,6.,(L.MotionStraight || L.bMillHighway) ? 35. : 14.);
        int32 J=L.Index;
        while (J+1<L.Points.Num() && L.Meters[J]<Progress+Ahead) ++J;
        const auto Look=L.Points[J]-P;
        const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
        C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
        C.bMeasuredBars=V<5.;
        C.Steer=C.bMeasuredBars ? 0.f:float(FMath::Clamp(FMath::Atan(Curve*V*V/9.81)/.59,-.38,.38));
        L.Elapsed+=Delta;
        static const bool bStudyPasses=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("StudyPasses"));
        if (T<12. && L.Elapsed>=12. && L.Real && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("MotionCpu")))
        {
            const FString SnapshotFile=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Motion-%d.utrace"),VergePassIndex);
            Check(FTraceAuxiliary::WriteSnapshot(*SnapshotFile),TEXT("Motion CPU snapshot"));
        }
        if (bStudyPasses && L.Real)
        {
            if (T<6. && L.Elapsed>=6.) GEngine->Exec(Bike.GetWorld(),TEXT("csvprofile start"));
            if (T<10. && L.Elapsed>=10.) GEngine->Exec(Bike.GetWorld(),TEXT("csvprofile stop"));
            if ((T<12. && L.Elapsed>=12.) || (T<16. && L.Elapsed>=16.))
                GEngine->Exec(Bike.GetWorld(),TEXT("ProfileGPU"));
        }
        if (T<.16 && L.Elapsed>=.16) Course.Events.Buttons(2,FPlatformTime::Seconds());
        if (T<.28 && L.Elapsed>=.28) Course.Events.Buttons(0,FPlatformTime::Seconds());
        const double Slip=FMath::Clamp(.56-.09*FMath::Max(0.,V-2.3),.0,.56);
        C.Clutch=float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),Slip));
        C.Throttle=T<.4 ? 0.f:float(FMath::Clamp(.12+(Target-V)*.15,0.,Target<4. ? .22:.32));
        C.RearBrake=T<1.2 ? .2f:float(FMath::Clamp((V-Target-.15)*.36,0.,.38));
        C.FrontBrake=float(FMath::Clamp((V-Target-.45)*.17,0.,.26));
        // Reproduce the first 45 mph crossing on Workshop Drive in either gear.
        // Use the manual controls and existing steering, contacts and camera.
        if (L.PeripheryCrossing)
        {
            if (L.ShiftToSecond && T<4.55 && L.Elapsed>=4.55) Course.Events.Buttons(1,FPlatformTime::Seconds());
            if (L.ShiftToSecond && T<4.7 && L.Elapsed>=4.7) Course.Events.Buttons(0,FPlatformTime::Seconds());
            if (T>=4.5 && T<4.7) { C.Clutch=1.f; C.Throttle=0.f; }
            else if (T>=2.8) C.Throttle=float(FMath::Clamp(.22+(Target-V)*.15,0.,.72));
        }
        // Diagnostic input script, using normal clutch, shift and speed controls.
        if (L.MotionStraight && T>=2.8)
        {
            C.Throttle=float(FMath::Clamp(.38+(Target-V)*.11,0.,V<16.?.58:.94));
            for (double At:{4.85,6.8,8.95,11.6})
            {
                if (T<At && L.Elapsed>=At) Course.Events.Buttons(1,FPlatformTime::Seconds());
                if (T<At+.14 && L.Elapsed>=At+.14) Course.Events.Buttons(0,FPlatformTime::Seconds());
                if (T>=At-.06 && T<At+.16) { C.Clutch=1.f; C.Throttle=0.f; }
            }
        }
        if (L.Route==25 && L.StandAt>0. && L.HeldFor<1.75 && Progress>L.StandAt-3.)
        {
            C.Clutch=1.f; C.Throttle=0.f; C.FrontBrake=.36f; C.RearBrake=.36f;
            if (V<.04)
            {
                L.HeldFor+=Delta;
                if (L.HeldFor>=1.75)
                    UE_LOG(LogTemp,Display,TEXT("Miltown stand stopped x=%.2f y=%.2f m=%.1f"),P.X,P.Y,Progress);
            }
        }
        if (Visit.Active) Visit.Controls(C,Progress,T,V,Bike.LookYawLimit);
        // Release the controls around the actual junction, independently
        // of the route planner's corner cutting in either direction.
        if (L.Coast && FVector::DistSquared2D(P,FVector(-6116.4,6998.,0.))<9.)
        {
            C.Throttle=C.FrontBrake=C.RearBrake=0.f;
            C.Clutch=1.f;
        }
        if (L.MillLook!=0.) C.LookYaw=float(L.MillLook)/FMath::Max(Bike.LookYawLimit,1.f);
        if (L.Glance) C.LookYaw=38.f/FMath::Max(Bike.LookYawLimit,1.f);
        if (L.Hands)
        {
            if (T>5. && T<7.5) C.LookYaw=float(.72*FMath::Sin((T-5.)*2.*UE_DOUBLE_PI/1.25));
            else C.LookYaw=0.f;
            if (T>9. && T<9.45) { C.Throttle=0.f; C.FrontBrake=.24f; }
            InputStamp=FPlatformTime::Seconds();
        }
        if (EventRow) EventStamp=FPlatformTime::Seconds();
        const FVector Approach=Saddle::Expansion02() ? Bike.GetActorForwardVector()*V : FVector::ZeroVector;
        const FVector SafeForPin=Bike.GetSafePose().GetLocation()*.01;
        bool ReadyForStep=Saddle::PinCells(P,SafeForPin,nullptr,Approach);
        if (!ReadyForStep && L.Route==25 && Compact && !L.Real)
        {
            // 112 simulated updates per render can outrun asynchronous disk loads.
            // Preserve every contact step. Report any pause separately from real-time timings.
            const double WaitStart=FPlatformTime::Seconds();
            while (!ReadyForStep && FPlatformTime::Seconds()-WaitStart<2.)
            {
                FPlatformProcess::Sleep(.001f);
                ReadyForStep=Saddle::PinCells(P,SafeForPin,nullptr,Approach);
            }
            UE_LOG(LogTemp,Display,TEXT("Miltown accelerated wait progress=%.2f ms=%.2f"),Progress,1000.*(FPlatformTime::Seconds()-WaitStart));
        }
        Check(ReadyForStep,TEXT("MapCLap pin"),Progress);
        if (EventRow) EventRow->Pin=1000.*(FPlatformTime::Seconds()-EventStamp);
        float StepDistance;
        {
            TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(FlintPoweredContact,L.TraceHitches);
            if (EventRow) EventStamp=FPlatformTime::Seconds();
            StepDistance=R.Advance(Delta,C,&Course.Events);
            if (EventRow) EventRow->Advance=1000.*(FPlatformTime::Seconds()-EventStamp);
            if (L.Hands) Advanced=FPlatformTime::Seconds();
        }
        Distance+=StepDistance;
        if (L.Slow || L.Living) Bike.UpdateView(Delta,StepDistance);
        const auto PriorSafe=Visit.Active ? Bike.GetSafePose() : FTransform::Identity;
        Bike.TrackRecovery();
        const auto& Site=R.CountyPose;
        const double Offset=FVector::Dist2D(P,L.Points[L.Index]);
        L.Worst=FMath::Max(L.Worst,Offset);
        L.Peak=FMath::Max(L.Peak,V);
        if (Saddle::Expansion02()) RecordExpansion(Site,StepDistance,R.Wheels());
        if (L.Route>=12 && L.Route!=25) ExpansionProgress(Bike,Progress);
        if (L.Route>=21 && L.Route<=24)
        {
            const int32 Segment=int32(Site.RoadId)*Site.Direction;
            const auto* Axis=Site.RoadId ? Saddle::ByRoad(Site.RoadId) : nullptr;
            const bool Junction=Site.Node!=INDEX_NONE || (Axis && (Site.D<16. || Axis->End-Axis->Begin-Site.D<16.));
            if (Junction && Site.RoadId<211)
                UE_LOG(LogTemp,Display,TEXT("GapTurn road=%d s=%.3f m=%.2f x=%.3f y=%.3f z=%.5f bar=%.2f grip=%d/%d wheels=%d/%d error=%.3f lane=%.3f node=%d front=%.2f rear=%.2f"),
                    Segment,Site.D,Progress,P.X,P.Y,P.Z,double(C.BarDegrees),int32(R.FrontPatch.Kind),int32(R.RearPatch.Kind),
                    int32(R.Wheels().Front.bContact),int32(R.Wheels().Rear.bContact),Offset,Site.Offset,Site.Node,
                    double(R.Wheels().Front.LoadN),double(R.Wheels().Rear.LoadN));
            const bool Near=Junction || !Site.bValid || Site.RoadId>=211 ||
				(Compact && FMath::Abs(P.X-5880.)<155. && FMath::Abs(P.Y-4295.)<155.) ||
				(Compact && Site.RoadId==4 && FMath::Abs(Site.D-1381.)<90.) ||
				(Compact && Site.RoadId==78 && FMath::Abs(Site.D-6421.)<90.) ||
                (Site.RoadId==163 && FMath::Abs(Site.D-490.)<15.) ||
                (Site.RoadId==28 && (FMath::Abs(Site.D-2380.)<15. || FMath::Abs(Site.D-1940.)<15.));
            if (Segment!=ReportedBranch || (Near && FMath::Abs(int32(Progress)-ReportedSample)>=2))
            {
                ReportedBranch=Segment; ReportedSample=int32(Progress);
                // Probe legal lane anchors near both margins without moving the rider.
                if (Axis && Site.RoadId>=211 && Site.D>3. && Site.D<Axis->Length-3.)
                {
                    const auto K=FireTower::Data().At(Axis->Begin+Site.D);
                    const FVector F(K.TX,K.TY,0.);
                    for (const double Side:{-.75,.75})
                    {
                        const FVector Probe(K.X-K.TY*Side*Axis->HalfWidth,K.Y+K.TX*Side*Axis->HalfWidth,K.Z);
                        const auto Test=CountySurface::Query(Probe,F*double(Site.Direction),{});
                        FTransform Respawn;
                        const bool EdgeRecovery=FireTower::RecoveryTarget(Test.Road,Respawn);
                        UE_LOG(LogTemp,Display,TEXT("GapEdge road=%d s=%.2f side=%.2f id=%d grip=%d eligible=%d reset=%d"),
                            Segment,Site.D,Side,int32(Test.Road.RoadId),int32(Test.Kind),int32(Test.Road.Recovery),int32(EdgeRecovery));
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("GapTrace road=%d s=%.3f m=%.2f x=%.2f y=%.2f z=%.4f bar=%.2f grip=%d/%d wheels=%d/%d error=%.3f"),
                    Segment,Site.D,Progress,P.X,P.Y,P.Z,double(C.BarDegrees),int32(R.FrontPatch.Kind),int32(R.RearPatch.Kind),
                    int32(R.Wheels().Front.bContact),int32(R.Wheels().Rear.bContact),Offset);
            }
        }
        L.Pad|=Site.SurfaceRole==FireTowerData::Cap && (Site.RoadId==63 || Site.RoadId==202 || (Saddle::IsHymnal() && Site.RoadId==3));
        if (L.NextLeg<L.Legs.Num() && Site.Recovery && Site.RoadId*Site.Direction==L.Legs[L.NextLeg])
        {
            if (L.Soak && L.Legs[L.NextLeg]==20) L.CircuitStart=T;
            UE_LOG(LogTemp,Display,TEXT("MapCLap leg=%d signedRoad=%d progress=%.2f station=%.2f v=%.2f cell=%d"),
                L.NextLeg+1,L.Legs[L.NextLeg],Progress,Site.D,V,Site.SurfaceOwner);
            ++L.NextLeg;
        }
        if (EventRow) EventStamp=FPlatformTime::Seconds();
        // The public parking and turning pads have solid gravel contact but no
        // lane or reset identity. Verify both physical witnesses on those arcs only.
        const bool AtStand=L.Route==25 && L.StandAt>0. && FMath::Abs(Progress-L.StandAt)<80.;
        const bool Pad=!Site.bValid && R.FrontPatch.bValid && R.RearPatch.bValid &&
            (R.FrontPatch.Kind==Kind::Gravel || R.FrontPatch.Kind==Kind::Asphalt) &&
            (R.RearPatch.Kind==Kind::Gravel || R.RearPatch.Kind==Kind::Asphalt) &&
            (R.FrontPatch.Kind==Kind::Gravel || R.RearPatch.Kind==Kind::Gravel) &&
            L.PublicStops.ContainsByPredicate([Progress](const FVector2D& Span){ return Progress>=Span.X && Progress<=Span.Y; });
        const bool Supported=L.bFieldSample ?
            R.FrontPatch.bValid && R.RearPatch.bValid && (T<7. || V>.10) :
            Visit.Active ? VisitorContact(Bike,Progress,T,V,Offset,Delta,C.BarDegrees,PriorSafe) :
            (Site.bValid || Pad || (AtStand && R.FrontPatch.bValid && R.RearPatch.bValid) ||
             (L.PrivateDrive && Saddle::OnPrivateDrive(P.X,P.Y))) &&
            (T<7. || V>.10 || (AtStand && FMath::Abs(Progress-L.StandAt)<5.));
        // The two longer circuits take more than an hour at the standard
        // 9.4 m/s target. Keep the per-step stall and contact guards active.
        const double TimeoutS=L.Route>=23 ? 8500. : L.Route>=21 ? 6600. : L.Route>=12 ? 3600. : 1300.;
        if (L.Route==25 && FParse::Param(FCommandLine::Get(),TEXT("TerraceProbe")) && Batch==0)
            UE_LOG(LogTemp,Display,TEXT("Terrace contact trip=%d s=%.3f road=%d x=%.3f y=%.3f z=%.3f v=%.2f brake=%.3f role=%d wheels=%d/%d reset=%d"),
                MillSerial,Site.D,Site.RoadId,P.X,P.Y,P.Z,V,double(C.FrontBrake),int32(Site.SurfaceRole),int32(R.Wheels().Front.bContact),int32(R.Wheels().Rear.bContact),int32(Site.Recovery));
        const bool BadSurface=L.bFieldSample ?
            (R.FrontPatch.Kind!=Kind::Grass || R.RearPatch.Kind!=Kind::Grass) :
            (R.FrontPatch.Kind==Kind::Grass || R.RearPatch.Kind==Kind::Grass);
        if (L.Route==25 && (!Supported || R.IsFallen() || R.IsBlocked() || Offset>=2.25 ||
            BadSurface || !R.Wheels().Front.bContact || !R.Wheels().Rear.bContact))
            UE_LOG(LogTemp,Display,TEXT("Miltown witness m=%.2f v=%.2f leg=%d XY=%.2f,%.2f surfaces=%d,%d support=%d blocked=%d"),
                Progress,V,L.NextLeg,P.X,P.Y,int32(R.FrontPatch.Kind),int32(R.RearPatch.Kind),int32(Supported),int32(R.IsBlocked()));
        Check(Supported && R.Wheels().Front.bContact && R.Wheels().Rear.bContact &&
            !BadSurface && R.Shaft().bRunning && !R.IsFallen() && !R.IsBlocked() && !R.IsStranded() &&
            Offset<2.25 && T-L.CircuitStart<TimeoutS,TEXT("MapCLap powered contact"),Progress,Offset);
        if (EventRow)
        {
            EventRow->Check=1000.*(FPlatformTime::Seconds()-EventStamp);
            EventRow->Front=int32(R.Wheels().Front.bContact);
            EventRow->Rear=int32(R.Wheels().Rear.bContact);
        }
        if (Failures)
            UE_LOG(LogTemp,Error,TEXT("MapCLap failed road=%d station=%.3f valid=%d node=%d v=%.3f target=%.3f bar=%.3f gear=%d rpm=%.1f pos=%s"),
                int32(Site.RoadId),Site.D,int32(Site.bValid),Site.Node,V,Target,C.BarDegrees,R.GetGear(),R.GetRpm(),*P.ToString());
        Done=Progress>L.Meters.Last()-2.;
    }
    if (TraceRide) R.ManualRecorder=nullptr;
    if (EventRow) EventStamp=FPlatformTime::Seconds();
    if (!L.Slow && !L.Living) Bike.UpdateView(Dt,Distance);
    if (L.Real && FParse::Param(FCommandLine::Get(),TEXT("ReplicaRoll")))
    {
        const auto* Rig=Bike.FindComponentByClass<UBikeVisuals>();
        if (!Rig || !Rig->HasReplica() || !Rig->FrontShade || !Rig->RearShade || !Rig->EngineShade)
        { Check(false,TEXT("MT07 rolling rig")); Finish(); return; }
        const auto& TireState=R.Wheels();
        for (int32 SideIndex=0; SideIndex<2; ++SideIndex)
        {
            const bool IsFront=SideIndex==0;
            auto* Hub=IsFront ? Rig->FrontWheel.Get() : Rig->RearWheel.Get();
            const auto* Shade=IsFront ? Rig->FrontShade.Get() : Rig->RearShade.Get();
            const auto& Tire=IsFront ? TireState.Front : TireState.Rear;
            const auto Where=Hub->GetComponentLocation();
            const auto Mark=Hub->GetForwardVector();
            const auto Axle=Hub->GetRightVector();
            double Clearance=999.;
            if (L.Frames%10==0 && Shade->IsVisible())
            {
                TInlineComponentArray<UProceduralMeshComponent*> Pieces(&Bike);
                for (auto* M : Pieces)
                {
                    if (M->GetAttachParent()!=Hub || M->GetNumSections()<2) continue;
                    const auto* Surface=M->GetProcMeshSection(1);
                    const auto Transform=M->GetComponentTransform();
                    const auto Down=Transform.InverseTransformVectorNoScale(-Shade->GetUpVector());
                    double Depth=0.;
                    FVector Point=FVector::ZeroVector;
                    for (const auto& Vertex : Surface->ProcVertexBuffer)
                    {
                        const double D=Down.Dot(Vertex.Position);
                        if (D>Depth) { Depth=D; Point=Vertex.Position; }
                    }
                    Point=Transform.TransformPosition(Point)*.01;
                    FireTowerData::Hit SampleHit;
                    if (FireTower::Data().Query(Point.X,Point.Y,SampleHit,Point.Z))
                        Clearance=1000.*(Point.Z-SampleHit.Z)*SampleHit.NZ;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("ReplicaRoll,%d,%d,%.6f,%.8f,%.8f,%.9f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.5f,%d,%d,%.4f"),
                L.Frames,SideIndex,L.Elapsed,double(Distance),Tire.TreadTravelM,Tire.Angle,Tire.Omega,Tire.Slip,
                Where.X,Where.Y,Where.Z,Mark.X,Mark.Y,Mark.Z,Axle.X,Axle.Y,Axle.Z,Clearance,
                int32(Shade->IsVisible()),int32(Tire.bContact),R.GetSignedSpeedKmh()/3.6);
        }
        if (L.Shots<5)
        {
            const double When[]={1.5,6.,10.,16.,19.};
            if (L.Elapsed>=When[L.Shots])
            {
                if (L.Shots!=4) // Last sample keeps the live cockpit.
                {
                    const bool Profile=L.Shots==3;
                    const auto Focus=Rig->GetComponentTransform().TransformPosition({0.,0.,Profile ? 61. : 48.});
                    const auto Offset=Bike.GetActorQuat().RotateVector(Profile ? FVector(0.,-458.,7.) :
                        L.Shots%2 ? FVector(138.,-376.,-8.) : FVector(0.,412.,9.));
                    Bike.Helmet->SetFieldOfView(36.f);
                    Bike.Helmet->SetWorldLocationAndRotation(Focus+Offset,(-Offset).Rotation());
                }
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Rolling_%02d"),L.Shots),false,false);
                ++L.Shots;
            }
        }
    }

    if (L.PrivateDrive && L.Shots==0 && L.Meters[L.Index]>L.Meters.Last()-7.)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("RanchApproach"),false,false);
        ++L.Shots;
    }
    if (L.PeripheryCrossing)
    {
        UE_LOG(LogTemp,Display,TEXT("PeripheryCrossing frame=%llu mph=%.4f gear=%d active=%d"),
            GFrameCounter,R.GetSpeedKmh()*.621371f,R.GetGear(),int32(Bike.bPeripheryActive));
    }
    if (EventRow) EventRow->View=1000.*(FPlatformTime::Seconds()-EventStamp);
    if (L.Hands)
    {
        // This timestamps a render-thread marker after game-thread submission.
        // It cannot measure a hardware input event, GPU completion or scanout.
        const double Camera=FPlatformTime::Seconds();
        const uint64 Sample=GFrameCounter;
        UE_LOG(LogTemp,Display,TEXT("P02 hands frame=%llu sample=%.7f sim=%.7f camera=%.7f yaw=%.4f brake=%.3f"),
            Sample,InputStamp,Advanced,Camera,Bike.HeadYaw,C.FrontBrake);
        FCoreDelegates::OnEndFrame.Remove(L.EndSample);
        L.EndSample=FCoreDelegates::OnEndFrame.AddLambda([Sample]()
        {
            const double Sent=FPlatformTime::Seconds();
            ENQUEUE_RENDER_COMMAND(Perf02AfterView)([Sample,Sent](FRHICommandListImmediate&)
            {
                UE_LOG(LogTemp,Display,TEXT("P02 submit frame=%llu sent=%.7f marker=%.7f"),
                    Sample,Sent,FPlatformTime::Seconds());
            });
        });
    }
    else
    {
        auto* PC=Bike.GetWorld()->GetFirstPlayerController();
        PC->PlayerCameraManager->UpdateCamera(0.f);
        Check(PC->GetViewTarget()==&Bike && FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),
            Bike.Helmet->GetComponentLocation())<2.,TEXT("Land rider camera"));
    }
    // Distance-spaced moving evidence, off for the real-time timing runs.
    if (L.MillWatch>0. && !Done && L.Meters[L.Index]>=L.NextShot && L.Shots<320 &&
        !FScreenshotRequest::IsScreenshotRequested())
    {
        if (!L.Encoder.IsValid())
            L.Encoder=UGameViewportClient::OnScreenshotCaptured().AddLambda(
                [](int32 W,int32 H,const TArray<FColor>& Pixels)
                {
                    TArray64<uint8> Bytes;
                    const FString File=FPaths::ChangeExtension(FScreenshotRequest::GetFilename(),TEXT("jpg"));
                    if (!FImageUtils::CompressImage(Bytes,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),88) ||
                        !FFileHelper::SaveArrayToFile(Bytes,*File))
                        UE_LOG(LogTemp,Error,TEXT("Miltown moving capture failed %s"),*File);
                });
        const FString FileName=FString::Printf(TEXT("Trip_%02d_%04d"),MillSerial,L.Shots++);
        UE_LOG(LogTemp,Display,TEXT("Miltown rolling %s station=%.3f road=%d speed=%.3f yaw=%.3f"),
            *FileName,R.CountyPose.D,R.CountyPose.RoadId,R.GetSignedSpeedKmh()/3.6,Bike.HeadYaw);
        FScreenshotRequest::RequestScreenshot(FileName,false,false);
        L.NextShot+=L.MillWatch;
    }
    if (L.MotionStraight && FParse::Param(FCommandLine::Get(),TEXT("PoweredFrames")))
    {
        float FirstM=1428.f;
        FParse::Value(FCommandLine::Get(),TEXT("FirstM="),FirstM);
        if (!MotionRecorder && R.CountyPose.D>=FirstM)
        {
            MotionRecorder=MakeShared<MotionStudy::FRecorder,ESPMode::ThreadSafe>();
            MotionRecorder->Begin(Bike.GetWorld()->GetGameViewport());
        }
        if (MotionRecorder && PoweredShot<24)
        {
            MotionRecorder->Next=PoweredShot;
            UE_LOG(LogTemp,Display,TEXT("PoweredShot shot=%d frame=%llu road=%d station=%.4f mph=%.3f wall=%.7f window=%d"),
                PoweredShot++,GFrameCounter,int32(R.CountyPose.RoadId),R.CountyPose.D,R.GetSignedSpeedKmh()/1.609344,FPlatformTime::Seconds(),
                int32(Bike.GetWorld()->GetGameViewport()->Viewport->GetWindowMode()));
        }
    }
    if (TraceRide && L.Real) RideTrace.View(Bike,L.Frames,Dt,int32(R.Clock.DroppedSteps()-L.Dropped));
    {
        TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(FlintEnvironmentUpdate,L.TraceHitches);
        if (EventRow) EventStamp=FPlatformTime::Seconds();
        Bike.UpdateEnvironment();
        if (EventRow)
        {
            EventRow->Environment=1000.*(FPlatformTime::Seconds()-EventStamp);
            L.Probe->Record(Now,R.Clock.Total);
        }
    }
    if (L.Living)
    {
        const int32 Clip=LivingWindow(0.);
        if (Clip!=INDEX_NONE)
        {
            Check(!FScreenshotRequest::IsScreenshotRequested() && Updates==SampleSteps,TEXT("Living continuous capture"),L.Elapsed);
            if (!Failures)
            {
                const FString Name=FString::Printf(TEXT("Living_%d_%04d"),Clip,L.ClipShots[Clip]++);
                if (L.Wood || L.River || L.VergeClip)
                {
                    // Full resolution motion samples. Keep still comparisons lossless.
                    if (!L.Encoder.IsValid())
                        L.Encoder=UGameViewportClient::OnScreenshotCaptured().AddLambda(
                            [](int32 W,int32 H,const TArray<FColor>& Pixels)
                            {
                                TArray64<uint8> Bytes;
                                const FString File=FPaths::ChangeExtension(FScreenshotRequest::GetFilename(),TEXT("jpg"));
                                if (!FImageUtils::CompressImage(Bytes,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),96) ||
                                    !FFileHelper::SaveArrayToFile(Bytes,*File))
                                    UE_LOG(LogTemp,Error,TEXT("Woodland capture failed %s"),*File);
                            });
                    const FVector Eye=Bike.Helmet->GetComponentLocation()*.01;
                    UE_LOG(LogTemp,Display,TEXT("Wood eye %d %.3f %.3f %.3f yaw=%.3f head=%.3f"),
                        L.Shots,Eye.X,Eye.Y,Eye.Z,Bike.Helmet->GetComponentRotation().Yaw,Bike.HeadYaw);
                    if (L.Glance) Check(FMath::Abs(Bike.HeadYaw-38.)<.1,TEXT("Wood glance"),Bike.HeadYaw);
                }
                const bool Changed=Saddle::ForestFrame==GFrameCounter;
                UE_LOG(LogTemp,Display,TEXT("Living motion %s t=%.4f station=%.3f dir=%d speed=%.4f frame=%llu mirror=%llu added=%d removed=%d"),
                    *Name,L.Elapsed,R.CountyPose.D,R.CountyPose.Direction,R.GetSignedSpeedKmh()/3.6,GFrameCounter,Saddle::MirrorFrame,
                    Changed ? Saddle::ForestAdded:0,Changed ? Saddle::ForestRemoved:0);
                FScreenshotRequest::RequestScreenshot(Name,false,false);
                ++L.Shots;
            }
        }
    }
    else if (L.Capture && L.Meters[L.Index]>=L.NextShot && !FScreenshotRequest::IsScreenshotRequested())
    {
        const FString Name=L.Route==11 ? FString::Printf(TEXT("Verge_%d_%03d"),VergePassIndex,L.Shots) :
            FString::Printf(TEXT("MapCLap_%d_%04d_%03d"),L.Route,
            int32(FMath::RoundToInt(L.Meters[L.Index])),int32(R.CountyPose.RoadId));
        FScreenshotRequest::RequestScreenshot(Name,false,false);
        ++L.Shots;
        L.NextShot+=L.Route==11 ? 8. : L.Slow ? 12. : 55.;
        if (L.Slow && L.Route==4 && L.NextShot>2230.) L.NextShot=1.e8;
    }
    if (!Done && !Failures) return;
    if (L.EndSample.IsValid()) FCoreDelegates::OnEndFrame.Remove(L.EndSample);
    if (L.Encoder.IsValid()) UGameViewportClient::OnScreenshotCaptured().Remove(L.Encoder);
    if (L.Wood) Saddle::TraceChanges=false;
    if (L.Wood && !Warmup)
        Check(L.Mailbox ? L.Shots>=360 && L.HeldFrames==60 : L.Shots>=(L.Glance ? 250 : 900),TEXT("Continuous woodland pass"),L.Shots);
    else if (L.VergeClip)
        Check(L.ClipShots[0]>=40 && L.Shots==L.ClipShots[0],TEXT("Continuous verge pass"),L.Shots);
    else if (L.Living && !Warmup)
        for (int32 Count:L.ClipShots) Check(Count>=40,TEXT("Living complete moving window"),Count);
    if (Visit.Active && !Failures) VisitorResult(int32(R.Clock.DroppedSteps()-L.Dropped));
    if (Saddle::Expansion02()) ReportExpansionTravel();
    if (L.Route==16 && !Failures)
        Check(DistrictRun.Cycles==10 && DistrictRun.Released==10,TEXT("ten powered cycles"),DistrictRun.Cycles,DistrictRun.Released);
    if (L.bFieldSample && !Failures)
        Check(L.Meters[L.Index]>38. && L.Peak>2. && R.FrontPatch.Kind==Kind::Grass &&
            R.RearPatch.Kind==Kind::Grass,TEXT("Field interior crossed"),MillSerial,L.Peak);
    else if (L.PrivateDrive && !Failures)
    {
        const FVector Arrived=Bike.GetActorLocation()*.01;
        Check(L.NextLeg==L.Legs.Num() && Saddle::OnPrivateDrive(Arrived.X,Arrived.Y) &&
            R.FrontPatch.Kind==Kind::Gravel && R.RearPatch.Kind==Kind::Gravel,TEXT("Private drive arrival"));
        UE_LOG(LogTemp,Display,TEXT("Private drive arrival position=%s progress=%.2f worstOffset=%.2f"),
            *Arrived.ToString(),L.Meters[L.Index],L.Worst);
    }
    else if (!Failures)
        Check(L.NextLeg==L.Legs.Num() && R.CountyPose.Recovery &&
            (Saddle::IsHymnal() ? (L.Route>=9 || L.Pad) && R.CountyPose.RoadId*R.CountyPose.Direction==L.Legs.Last() :
            L.Route==25 ? R.CountyPose.RoadId*R.CountyPose.Direction==L.Legs.Last() && (L.StandAt<0. || L.HeldFor>=1.75) :
            L.Route==11 ? R.CountyPose.RoadId*R.CountyPose.Direction==L.Legs.Last() :
            L.Route==6 ? R.CountyPose.RoadId==62 && R.CountyPose.Direction==-1 :
            (L.Route<3 || (L.Route>=12 && !L.Legs.Contains(63)) || L.Pad || (Visit.Active && !Visit.Miss)) &&
            R.CountyPose.RoadId==19 && R.CountyPose.Direction==1),TEXT("MapCLap whole route"),L.NextLeg,L.Legs.Num());
    if (Warmup && !Failures)
    {
        // Repeat the same powered route without rebuilding the forest,
        // reloading the level or restarting the graphics device.
        UE_LOG(LogTemp,Display,TEXT("Woodland warm traversal passed. Repeating route %d"),L.Route);
        WoodWarmed=true;
        Course=FStudyRoute{};
        Lap=FMapCLap{};
        return;
    }
    if (L.Real && !L.Wall.IsEmpty())
    {
        const FSimulationTime& After=R.Clock.Total;
        const uint64 Due=After.Requested-L.Before.Requested;
        const uint64 DoneSteps=After.Executed-L.Before.Executed;
        const uint64 Lost=After.Discarded-L.Before.Discarded;
        const double Seconds=After.Wall-L.Before.Wall;
        const double Accounted=(double(Due)+R.Clock.Fraction-L.FractionBefore)*FEngineModel::StepSeconds;
        Check(Due==DoneSteps+Lost && FMath::Abs(Seconds-Accounted)<1.e-6 &&
            FMath::Abs(Seconds-L.Elapsed)<1.e-6,TEXT("MapCLap real-time ledger"));
        UE_LOG(LogTemp,Display,TEXT("Pacing ledger initial=%llu final=%llu requested=%llu executed=%llu lost=%llu seconds=%.9f startFrac=%.9f endFrac=%.9f"),
            L.Before.Discarded,After.Discarded,Due,DoneSteps,Lost,Seconds,L.FractionBefore,R.Clock.Fraction);
        const FString File=L.Route==11 ? FString::Printf(TEXT("MapCLap_11_%d.csv"),VergePassIndex) :
            FString::Printf(TEXT("MapCLap_%d_%s.csv"),L.Route,*FDateTime::UtcNow().ToString(TEXT("%Y%m%d_%H%M%S")));
        Check(FFileHelper::SaveStringToFile(L.Csv,*(FPaths::ProjectSavedDir()/File),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("MapCLap pace CSV"));
        if (L.Probe)
        {
            Check(L.Probe->Save(File),TEXT("P021 diagnostic CSV"));
            L.Probe.Reset();
        }
        if (PeakOverBudget>=0)
        {
            UE_LOG(LogTemp,Display,TEXT("G01 peakOverBudgetBytes=%lld"),PeakOverBudget);
            PeakOverBudget=-1;
        }
        L.Wall.Sort();
        UE_LOG(LogTemp,Display,TEXT("MapCLap pace frames=%d p50=%.3f p95=%.3f p99=%.3f max=%.3f csv=%s"),
            L.Wall.Num(),L.Wall[L.Wall.Num()/2],L.Wall[95*L.Wall.Num()/100],L.Wall[99*L.Wall.Num()/100],L.Wall.Last(),*File);
    }
    const auto Mem=FPlatformMemory::GetStats();
    if (TraceRide)
        Check(RideTrace.Save(L.Route) && (!L.Real || RideTrace.Views.Num()==L.Frames),TEXT("MapCLap ride traces"));
    if (L.Witness)
        Check(FFileHelper::SaveStringToFile(L.ContactLedger,*(FPaths::ProjectSavedDir()/TEXT("FarmContact.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Farm wheel ledger"));
    UE_LOG(LogTemp,Display,TEXT("MapCLap complete route=%d real=%d elapsed=%.3f frames=%d progress=%.2f peakMps=%.3f maxErrorM=%.3f legs=%d pad=%d shots=%d dropped=%d residentMiB=%.1f peakMiB=%.1f failures=%d"),
        L.Route,int32(L.Real),L.Elapsed,L.Frames,L.Meters[L.Index],L.Peak,L.Worst,L.NextLeg,int32(L.Pad),L.Shots,
        int32(R.Clock.DroppedSteps()-L.Dropped),Mem.UsedPhysical/1048576.,Mem.PeakUsedPhysical/1048576.,Failures);
    if (L.MotionStraight && FParse::Param(FCommandLine::Get(),TEXT("PoweredFrames")))
    {
        Check(MotionRecorder && PoweredShot==24 && MotionRecorder->Save(0),TEXT("Powered display frames"),PoweredShot);
        if (MotionRecorder) Bike.GetWorld()->GetGameViewport()->OnEndDraw().Remove(MotionRecorder->Handle);
        MotionRecorder.Reset();
    }
    if (L.Route==11 && !ExpansionPasses.IsEmpty() && !Failures && VergePassIndex+1<ExpansionPasses.Num())
    {
        ++VergePassIndex;
        Course=FStudyRoute{};
        Lap=FMapCLap{};
        DistrictRun.Settle=DistrictRun.Waiting=0;
        return;
    }
    if (L.Route==11 && ExpansionPasses.IsEmpty() && L.Real && !Failures && !LightingPace() &&
        FParse::Param(FCommandLine::Get(),TEXT("PaceSingle")) &&
        FCString::Stristr(FCommandLine::Get(),TEXT("VergeRoad=")) &&
        CountyGraphics::NextQualityStudy(VergePassIndex))
    {
        ++VergePassIndex;
        Frame=0;
        double Hour;
        if (FParse::Value(FCommandLine::Get(),TEXT("AfterDarkHour="),Hour))
            CountyClock::Seek(Bike.GetWorld(),Hour);
        Course=FStudyRoute{};
        Lap=FMapCLap{};
        return;
    }
    if (L.Route==11 && ExpansionPasses.IsEmpty() && !Failures && !FParse::Param(FCommandLine::Get(),TEXT("PaceSingle")) &&
        (LightingPace() || !FCString::Stristr(FCommandLine::Get(),TEXT("VergeRoad="))) &&
        ++VergePassIndex<(LightingPace() ? int32(UE_ARRAY_COUNT(LightingPasses)) : int32(UE_ARRAY_COUNT(VergePasses))))
    {
        if (LightingPace())
        {
            Frame=0; // stage and settle each independent segment anew
            double StartHour;
            if (FParse::Value(FCommandLine::Get(),TEXT("AfterDarkHour="),StartHour))
                CountyClock::Seek(Bike.GetWorld(),StartHour);
        }
        Course=FStudyRoute{};
        Lap=FMapCLap{};
        return;
    }
    // One warm county, independent starts. Route validation and clock
    // accounting still finish before advancing to the next subset.
    if (L.Route==25 && !Failures && MillSerial==MillFinal && FParse::Param(FCommandLine::Get(),TEXT("TerraceSweep")))
    {
        if (MillFinal==48) { MillSerial=36; MillFinal=42; }
        else if (MillFinal==42) { MillSerial=22; MillFinal=36; }
        else if (MillFinal==36) { MillSerial=3; MillFinal=6; }
    }
    if (L.Route==25 && !Failures && MillSerial<MillFinal)
    {
        ++MillSerial;
        MillWait=0;
        Frame=0;
        Course=FStudyRoute{};
        Lap=FMapCLap{};
        return;
    }
    if (L.bFieldSample && !Failures && FParse::Param(FCommandLine::Get(),TEXT("StandViews")))
    {
        // Share one launch with the small parked survey after the last
        // powered sample. Keep all image capture outside the timing passes.
        bWestViews=true;
        View=Wait=Frame=0;
        return;
    }
    if (L.Route>=12 && L.Route!=25 && !Failures && RepeatExpansion(Bike)) return;
    if (L.Real && !Failures && FParse::Param(FCommandLine::Get(),TEXT("P2Delivery")))
    {
        DeliveryDrain=10;
        return;
    }
    Finish();
}
