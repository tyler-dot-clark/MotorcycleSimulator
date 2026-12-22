// Static local metre coordinates tied to the accepted D survey, so changed
// grade, stationing or nearest-road queries cannot move an E camera.
void ComparisonViews(AMotorcyclePawn& Bike)
{
    struct FSurveyView { const TCHAR* Name; FVector Eye, Aim; float Fov; };
    const FSurveyView Shots[]={
        {TEXT("Bend"),{411.,-60.,102.},{411.,-102.,39.},77.f},
        {TEXT("Footprint"),{422.,-93.,59.},{422.,-101.,39.},69.f},
        {TEXT("Pad"),{365.,-151.,61.},{358.,-153.,34.},67.f},
        {TEXT("Junction"),{464.,100.,81.},{447.,119.,51.},72.f}
    };
    if (View==UE_ARRAY_COUNT(Shots) || Failures)
    {
        UE_LOG(LogTemp,Display,TEXT("M6Views captures=%d failures=%d"),View,Failures);
        Finish();
        return;
    }
    const auto& Shot=Shots[View];
    auto& PC=*Bike.GetWorld()->GetFirstPlayerController();
    if (!Wait)
    {
        CountyClock::Seek(Bike.GetWorld(),12.);
        if (!StudyCamera.IsValid()) StudyCamera=Bike.GetWorld()->SpawnActor<ACameraActor>();
        if (!StudyCamera.IsValid())
        {
            Check(false,TEXT("M6 survey camera"));
            Finish();
            return;
        }
        Bike.SetActorHiddenInGame(true);
        Bike.SetActorTickEnabled(false);
        StudyCamera->GetCameraComponent()->bConstrainAspectRatio=false;
        StudyCamera->GetCameraComponent()->SetFieldOfView(Shot.Fov);
        StudyCamera->SetActorLocationAndRotation(Shot.Eye*100.,(Shot.Aim-Shot.Eye).Rotation());
        PC.SetViewTarget(StudyCamera.Get());
    }
    if (++Wait==70)
    {
        FVector Eye;
        FRotator Facing;
        PC.GetPlayerViewPoint(Eye,Facing);
        Check(PC.GetViewTarget()==StudyCamera.Get() && Eye.Equals(Shot.Eye*100.,.1) &&
            Facing.Vector().Dot((Shot.Aim-Shot.Eye).GetSafeNormal())>.99999,TEXT("M6 fixed camera"),View);
        UE_LOG(LogTemp,Display,TEXT("M6View %s eyeCm=%s facing=%s fov=%.2f"),
            Shot.Name,*Eye.ToString(),*Facing.ToString(),Shot.Fov);
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("M6_%s"),Shot.Name),false,false);
    }
    if (Wait>73 && !FScreenshotRequest::IsScreenshotRequested()) { ++View; Wait=0; }
}
