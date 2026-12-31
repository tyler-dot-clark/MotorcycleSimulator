// H1 uses private ground, never a road or a travel destination. Only a
// supported approach on the ring arms this memory. Keep the last lane as
// a separate, still-valid recovery point for the exit through H25.
namespace HalfMoonRecovery
{
    static FVector Normal(FVector P)
    {
        return {P.X-FMath::Clamp(P.X,5835.965,5924.035),P.Y-4295.,0.};
    }
    // Network tag conversion maps GIS role 6 to Cap, retains material 3, and gives both tires gravel grip.
    static bool OnClay(FVector P,FVector Forward,double& Height)
    {
        const double D=Normal(P).SizeSquared();
        if (D<30.*30. || D>42.*42.) return false;
        const int32 Cell=Saddle::Cell(P);
        const int32 Active=Saddle::Generation(Cell);
        if (Active<=0) return false;
        const auto Support=FireTower::Probe(P,Forward,{});
        Height=Support.Z;
        return Support.bValid && Support.Road.SurfaceRole==FireTowerData::Cap && Support.Road.MaterialId==3 &&
            Active==Saddle::Generation(Cell);
    }
}

bool AMotorcyclePawn::ClayLanding(FVector P,int32 Sense,FTransform& Out) const
{
    using namespace HalfMoonRecovery;
    const FVector R=Normal(P);
    if (R.IsNearlyZero()) return false;
    const FVector N=R.GetSafeNormal();
    const FVector F(-N.Y*Sense,N.X*Sense,0.);
    // Project onto the mid-line at the last supported station. This leaves
    // clearance to both rails even for a high-side on the outside line.
    P=P-R+N*36.;
    double Height=0.;
    if (!OnClay(P,F,Height)) return false;
    P.Z=Height+.96;
    FTransform Candidate(F.Rotation(),P*100.);
    if (!RideSupport::AlignSpawn(Candidate) || !TowerClear(Candidate,true)) return false;
    Out=Candidate;
    return true;
}

bool AMotorcyclePawn::ResolveClay()
{
    FTransform Landing;
    const FVector P=SafePose.GetLocation()*.01;
    if (!ClayLanding(P,OvalSense,Landing) &&
        !ClayLanding({5880.,4259.,P.Z},OvalSense,Landing) &&
        !ClayLanding({5880.,4331.,P.Z},OvalSense,Landing)) return false;
    SafePose=Landing;
    return true;
}

bool AMotorcyclePawn::RememberClay()
{
    if (Ride->IsFallen() || Ride->IsAirborne() || Ride->IsBlocked() || Ride->IsStranded() ||
        (Ride->UsesCoupled() && (!Ride->Wheels().Front.bContact || !Ride->Wheels().Rear.bContact)))
        return OvalSense!=0;
    const FVector P=GetActorLocation()*.01;
    const FVector F=GetActorForwardVector();
    const double D=HalfMoonRecovery::Normal(P).Size();
    if (D>43. || D<29.)
    {
        if (OvalSense)
        {
            SafePose=ApproachLane;
            OvalSense=0;
        }
        return false;
    }
    double Height=0.;
    for (double Side:{0.,-.5,.5})
    {
        const FVector Q=P+F*(Side*WheelDynamics::WheelbaseM);
        if (!HalfMoonRecovery::OnClay(Q,F,Height) || FMath::Abs(Q.Z-.96-Height)>.32)
            return OvalSense!=0;
    }
    const FVector N=HalfMoonRecovery::Normal(P).GetSafeNormal();
    const double Alignment=N.X*F.Y-N.Y*F.X;
    if (FMath::Abs(Alignment)<.32 && OvalSense) return true;
    const int32 Sense=Alignment<0. ? -1:1;
    FTransform Candidate;
    if (ClayLanding(P,Sense,Candidate))
    {
        if (!OvalSense) ApproachLane=SafePose;
        OvalSense=Sense;
        SafePose=Candidate;
    }
    return OvalSense!=0;
}
