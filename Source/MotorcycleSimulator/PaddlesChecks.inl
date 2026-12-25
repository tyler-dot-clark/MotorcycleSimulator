// Review-only probe. No simulated traffic. Sweep the complete study envelope
// over the runtime support mesh against the same blockers as recovery.
void PaddlesSurvey(AMotorcyclePawn& Bike)
{
    TArray<FString> Data;
    if (!FFileHelper::LoadFileToStringArray(Data,*(Saddle::Directory()/TEXT("Trailer-path.csv"))) || Data.Num()!=4293)
    {
        Check(false,TEXT("Missing R2 forward loop"));
        return;
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PaddlesClearance),false,&Bike);
    int32 Blocked=0,Missing=0,Load=0,Probes=0;
    double PeakRelief=0.,PeakHitchAngle=0.,Low=1.e6;
    auto Floor=[&](FVector P)
    {
        FireTowerData::Hit G{};
        ++Probes;
        if (!FireTower::Data().Query(P.X,P.Y,G)) ++Missing;
        return G.Z;
    };
    for (int32 I=1;I<Data.Num();++I)
    {
        TArray<FString> F;
        if (Data[I].ParseIntoArray(F,TEXT(","),false)!=9)
        {
            Check(false,TEXT("Trailer row"),I);
            return;
        }
        auto Point=[&](int32 N){return FVector(FCString::Atod(*F[N]),-FCString::Atod(*F[N+1]),0.);};
        const FVector Rear=Point(2),Hitch=Point(4),Axle=Point(6);
        Load+=FCString::Atoi(*F[8]);
        const FVector A=(Rear-Hitch).GetSafeNormal(),B=(Hitch-Axle).GetSafeNormal();
        const double HitchZ=Floor(Hitch);
        PeakHitchAngle=FMath::Max(PeakHitchAngle,FMath::RadiansToDegrees(FMath::Acos(A.Dot(B))));
        auto Box=[&](FVector Mid,FVector Axis,double Length,double Width)
        {
            const FVector Cross(-Axis.Y,Axis.X,0.);
            double Min=1.e6,Max=-1.e6;
            for (int32 Along=-2;Along<=2;++Along)
                for (int32 Side=-1;Side<=1;++Side)
                {
                    const double Z=Floor(Mid+Axis*(Length*.25*Along)+Cross*(Width*.5*Side));
                    Min=FMath::Min(Min,Z); Max=FMath::Max(Max,Z);
                }
            PeakRelief=FMath::Max(PeakRelief,Max-Min);
            // Include even low bollards and allow a conservative 3.2 m load.
            const double Radius=(Max-Min+3.2)*.5;
            Mid.Z=Min+Radius;
            if (Bike.GetWorld()->OverlapBlockingTestByChannel(Mid*100.,Axis.Rotation().Quaternion(),ECC_Pawn,
                FCollisionShape::MakeBox(FVector(Length*50.,Width*50.,Radius*100.)),Params))
            {
                if (!Blocked) UE_LOG(LogTemp,Warning,TEXT("Paddles path blocked sample=%d center=%s"),I,*Mid.ToString());
                ++Blocked;
            }
        };
        Box(Rear+A*1.475,A,5.15,2.10);
        Box(Hitch-B*3.125,B,6.25,2.16);
        // Provisional drawbar at 45 cm over axle support, checking tail strike
        // as well as the crown under the span. No dynamic suspension claim.
        const double AxleZ=Floor(Axle);
        for (int32 J=0;J<=25;++J)
        {
            const double S=J*.25;
            Low=FMath::Min(Low,HitchZ+(AxleZ-HitchZ)*S/4.25+.45-Floor(Hitch-B*S));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Paddles trial poses=%d stops=%d probes=%d missing=%d blocked=%d relief=%.4f tongue=%.4f articulation=%.3f"),
        Data.Num()-1,Load,Probes,Missing,Blocked,PeakRelief,Low,PeakHitchAngle);
    Check(Load>0 && !Missing && !Blocked && Low>.12 && PeakHitchAngle<50.,TEXT("Static towing trial"),Low,Blocked);
}
