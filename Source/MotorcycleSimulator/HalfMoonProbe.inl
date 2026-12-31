// Called only by the private parked survey after the last still. The game
// tick is disabled on this rig. Drive the real crash transfer and reset path.
void TestClayReset(AMotorcyclePawn& Bike,const FTransform& Lane)
{
    auto& R=Bike.TestRide();
    Bike.SafePose=Lane;
    Bike.SafeTowerLane=FireTower::Locate(Lane.GetLocation()*.01,Lane.GetRotation().GetForwardVector(),{},true);
    Bike.OvalSense=0;
    for (int32 Case=0;Case<3;++Case)
    {
        FTransform Start=Lane;
        const int32 Sense=Case==0 ? 1:-1;
        if (Case<2)
        {
            const FVector Anchor=Case==0 ? FVector(5880.,4259.,261.) : FVector(5799.965,4295.,261.);
            if (!Bike.ClayLanding(Anchor,Sense,Start)) { Check(false,TEXT("H1 landing"),Case); return; }
        }
        R.Park(Start);
        for (int32 J=0;J<6;++J) R.Advance(1.f/120,FRiderCommands{},nullptr);
        Bike.TrackRecovery();
        Check(Bike.OvalSense==(Case==2 ? 0:Sense),TEXT("H1 enter and clear"),Case,Bike.OvalSense);
        const auto Anchor=Bike.GetSafePose();
        FTransform Slide=Start;
        if (Case==1)
        {
            FVector Beyond(5810.,4295.,261.);
            const auto Grass=FireTower::Probe(Beyond,Start.GetRotation().GetForwardVector(),{});
            Check(Grass.bValid && Grass.Road.MaterialId!=2,TEXT("H1 infield impact"));
            Beyond.Z=Grass.Z+1.04;
            Slide.SetLocation(Beyond*100.);
        }
        R.Transfer(Slide,true,TEXT("H1Witness"));
        for (int32 J=0;J<12;++J) R.Advance(1.f/120,FRiderCommands{},nullptr);
        Bike.TrackRecovery();
        Check(R.IsCrashed() && Anchor.Equals(Bike.GetSafePose(),.1),TEXT("H1 hold through impact"),Case);
        const auto Before=Bike.ResetCount;
        Bike.RequestRecovery();
        Bike.Tick(1.f/60);
        const bool Landing=Bike.GetActorLocation().Equals(Anchor.GetLocation(),3.) &&
            Bike.GetActorForwardVector().Dot(Anchor.GetRotation().GetForwardVector())>.998 &&
            Bike.TowerClear(Anchor,Case<2);
        Check(Bike.ResetCount==Before+1 && Landing && !R.IsFallen() &&
            FMath::Abs(R.GetSignedSpeedKmh())<.01 && FMath::Abs(Bike.GetActorRotation().Roll)<.1,
            TEXT("H1 stopped reset"),Case,R.GetSignedSpeedKmh());
        UE_LOG(LogTemp,Display,TEXT("HalfMoon reset case=%d sense=%d clear=%d speed=%.4f at=%s"),
            Case,Bike.OvalSense,int32(Landing),R.GetSignedSpeedKmh(),*(Bike.GetActorLocation()*.01).ToString());
    }
}
