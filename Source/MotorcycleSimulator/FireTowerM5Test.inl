// Private to FFireTowerVerification, Win64 Development Editor only.
using FStudyHit=FireTowerData::Hit;
static FVector StudyPoint(const FireTowerData::Mesh& Route,double S,double Offset=0.)
{
    const auto K=Route.At(S);
    return FVector(K.X-Offset*K.TY,K.Y+Offset*K.TX,K.Z);
}
static FVector StudyAxis(const FireTowerData::Mesh& Route,double S,int32 Sign)
{
    const auto K=Route.At(S);
    return FVector(K.TX*Sign,K.TY*Sign,0.);
}
static double SpurEnd() { return FireTower::Spur().Samples.back().S; }
static double SpurCut()
{
    const auto& Points=FireTower::Spur().Samples;
    for (size_t I=1;I<Points.size();++I)
    {
        const auto& A=Points[I-1];
        const auto& B=Points[I];
        if ((A.Y<FireTowerData::CutY)!=(B.Y<FireTowerData::CutY))
            return A.S+(B.S-A.S)*(FireTowerData::CutY-A.Y)/(B.Y-A.Y);
    }
    return -1.;
}

// Deliberately stage off-lane cases and views independently of the recovery API.
bool StudyPose(FVector P,FVector F,FTransform& Pose) const
{
    FStudyHit H;
    if (!FireTower::Data().Query(P.X,P.Y,H)) return false;
    P.Z=H.Z;
    FRotator Facing=F.Rotation();
    if (!RideSupport::GroundPitch(P,Facing,{})) return false;
    Pose=FTransform(Facing,P*100.+FVector(0,0,96));
    return true;
}

#include "FireTowerM5TestSweep.inl"
#include "FireTowerM5TestDrive.inl"
#include "FireTowerM5TestViews.inl"
#include "FireTowerM6TestViews.inl"

bool M5TestTick(AMotorcyclePawn& Bike,float Dt)
{
    const auto* Args=FCommandLine::Get();
    const bool Cycle=FParse::Param(Args,TEXT("FireTowerM5Cycle"));
    const bool Timing=FParse::Param(Args,TEXT("FireTowerM5Pace"));
    const bool Views=FParse::Param(Args,TEXT("FireTowerM5Views"));
    const bool Riding=FParse::Param(Args,TEXT("FireTowerM5Drive"));
    const bool Compare=FParse::Param(Args,TEXT("FireTowerM6Views"));
    if (!Cycle && !Timing && !Views && !Riding && !Compare) return false;
    if (Frame<60) return true;
    if (!FireTower::Streaming() || (!Timing && !FireTower::M5()) || Frame>30000)
    {
        Check(false,TEXT("M5 test requires streaming, verified route and bounded runtime"));
        Finish();
    }
    else if (Cycle)
    {
        const int32 Result=FireTower::M5Cycle();
        if (Result)
        {
            Check(Result==1,TEXT("M5 forced release and reload"));
            UE_LOG(LogTemp,Display,TEXT("M5Cycle %s"),Result==1 ? TEXT("PASSED") : TEXT("FAILED"));
            Finish();
        }
    }
    else if (Compare) ComparisonViews(Bike);
    else if (Timing) StudyPace(Bike,Dt);
    else if (Views) StudyViews(Bike);
    else StudyRide(Bike,Dt);
    return true;
}
