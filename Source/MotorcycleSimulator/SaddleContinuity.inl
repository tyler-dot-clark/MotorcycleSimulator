// Part of FFireTowerVerification. Offline driver for R07 display comparisons.
// One line per pose: course, sample, station, sign, mode (warm, pair, motion).
TArray<FString> ShadowPath;
int32 ShadowRow=0, ShadowTick=0;
FString PoseRecord;

// Runs after the world camera update. Use the cached view for THIS render,
// not the new pawn transform which will be picked up on the next tick.
void RoadCamera(AMotorcyclePawn& Rider,int32 CourseId,int32 Sample)
{
    const auto& V=Rider.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraCacheView();
    UE_LOG(LogTemp,Display,TEXT("SG camera c=%d i=%d x=%.5f y=%.5f z=%.5f pitch=%.5f yaw=%.5f roll=%.5f fov=%.5f"),
        CourseId,Sample,V.Location.X,V.Location.Y,V.Location.Z,V.Rotation.Pitch,V.Rotation.Yaw,V.Rotation.Roll,V.FOV);
}

bool ShadowReplay(AMotorcyclePawn& Rider)
{
    const auto Args=FCommandLine::Get();
    if (Frame==60)
    {
        FString Path;
        FParse::Value(Args,TEXT("SaddlePath="),Path);
        FParse::Value(Args,TEXT("SaddleHour="),SaddleHour);
        Rider.SetActorTickEnabled(false);
        CountyClock::Seek(Rider.GetWorld(),SaddleHour);
        FFileHelper::LoadFileToStringArray(ShadowPath,*Path);
        Check(!ShadowPath.IsEmpty(),TEXT("replay load"));
        Saddle::TraceChanges=true;
    }
    if (!ShadowPath.IsValidIndex(ShadowRow))
    {
        Saddle::TraceChanges=Saddle::HoldWindow=false;
        if (!FScreenshotRequest::IsScreenshotRequested())
        {
            Check(FFileHelper::SaveStringToFile(PoseRecord,*(FPaths::ProjectSavedDir()/TEXT("SGPoses.txt"))),TEXT("pose log"));
            Finish();
        }
        return true;
    }
    TArray<FString> Fields;
    ShadowPath[ShadowRow].ParseIntoArrayWS(Fields);
    if (Fields.Num()!=5) { Check(false,TEXT("pose fields")); Finish(); return true; }
    const int32 RouteId=FCString::Atoi(*Fields[0]), Index=FCString::Atoi(*Fields[1]);
    const double Station=FCString::Atod(*Fields[2]);
    const int32 Sign=FCString::Atoi(*Fields[3]), Mode=FCString::Atoi(*Fields[4]);
    const bool Pair=Mode==1;
    Saddle::HoldWindow=Pair && ShadowTick<9;
    if (!ShadowTick)
    {
        FTransform Pose;
        if (!FireTower::Spawn(Station,Sign,Pose)) { Check(false,TEXT("replay spawn"),Station); Finish(); return true; }
        if (!ShadowRow)
        {
            Rider.TestRide().Park(Pose);
            Rider.UpdateView(0.f,0.f);
        }
        Rider.SetActorTransform(Pose);
        // The mode moves the bike after camera evaluation. For a helmet
        // movie latch it again without integrating another simulation step.
        if (FParse::Param(Args,TEXT("SaddleHelmet")))
            Rider.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.f);
        PoseRecord.Appendf(TEXT("%s %s\n"),*ShadowPath[ShadowRow],*Pose.ToString());
        UE_LOG(LogTemp,Display,TEXT("SG pose frame=%llu c=%d i=%d s=%.4f dir=%d hour=%.5f ms=%.3f"),
            GFrameCounter,RouteId,Index,Station,Sign,CountyClock::Hour(Rider.GetWorld()),(FPlatformTime::Seconds()-LastFrame)*1000.);
    }
    LastFrame=FPlatformTime::Seconds();
    if (Mode==3) CountyClock::Advance(Rider.GetWorld(),1.f/60.f);
    if (Mode>=2 || (Pair && (ShadowTick==8 || ShadowTick==17)))
    {
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("capture ready"));
        RoadCamera(Rider,RouteId,Index);
        const FString File=FString::Printf(TEXT("SG_%03d_%04d_%d"),RouteId,Index,Pair ? ShadowTick/9 : 2);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }
    if (++ShadowTick>=(Pair ? 18 : (Mode==0 ? 12 : 1)))
    {
        ++ShadowRow;
        ShadowTick=0;
    }
    return true;
}
