// On the separately baked hillside branch. Probe the flowing channel
// longitudinally, then the highway across it. Neither supplies the other's Z.
void InspectCulvert(AMotorcyclePawn& Bike,const ExpansionBridge::FSpan& Span)
{
	const auto& R=*Saddle::ByRoad(Span.Road);
	double Minimum=1.e6;
	int32 Roads=0,Points=0;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(ExpansionCulvert),true,&Bike);
	auto Ray=[&](FVector A,FVector B,double Z)
	{
		FHitResult Hit;
		return Bike.GetWorld()->LineTraceSingleByChannel(Hit,A*100.,B*100.,ECC_Visibility,Params) &&
			FMath::Abs(Hit.ImpactPoint.Z*.01-Z)<.01;
	};
	const FVector Up(0.,0.,1.);
	for (int32 I=1;I<Span.Sections.Num();++I)
	{
		const auto& A=Span.Sections[I-1];
		const auto& B=Span.Sections[I];
		const FVector P=FMath::Lerp(A.Left,A.Right,.53),Q=FMath::Lerp(B.Left,B.Right,.53);
		const FVector F=(Q-P).GetSafeNormal2D();
		Check(Q.Z<=P.Z,TEXT("culvert flow downhill"),I);
		for (double Fraction:{.15,.51,.83})
		{
			FVector W=FMath::Lerp(FMath::Lerp(A.Left,A.Right,Fraction),FMath::Lerp(B.Left,B.Right,Fraction),.41);
			double Water=0.;
			Check(ExpansionBridge::WaterHeight(W,Water),TEXT("covered by water"),I,Fraction);
			W.Z=Water;
			const auto Bottom=CountySurface::Query(W,F,{});
			const auto Over=CountySurface::Query(W+3.*Up,F,{});
			Check(Bottom.bValid && !Bottom.Road.bValid && Over.bValid &&
				FMath::Abs(Bottom.Z-W.Z+.27)<.002,TEXT("culvert invert and water"),I,Fraction);
			const double Cover=Over.Z-W.Z-1.;
			Check(Cover>=-.003,TEXT("culvert roof below cover"),I,Cover);
			if (Over.Road.bValid)
			{
				Check(Cover>=.56 && Over.Road.RoadId==72,TEXT("FC72 cover"),I,Cover);
				Minimum=FMath::Min(Minimum,Cover);
				++Roads;
			}
			Check(Ray(W+.4*Up,W-.45*Up,Bottom.Z) && Ray(W+.4*Up,W+.9*Up,W.Z+.80),
				TEXT("box floor and soffit"),I,Fraction);
			++Points;
		}
	}
	Check(Roads>0,TEXT("box crosses highway"));
	for (double D=Span.Start-1.;D<Span.Stop+1.;D+=.20)
	{
		const auto K=FireTower::Data().At(R.Begin+D);
		const FVector F(K.TX,K.TY,0.),Side(-K.TY,K.TX,0.);
		for (double Offset:{-R.HalfWidth-.25,-1.65,0.,1.65,R.HalfWidth+.25})
		{
			const FVector Q=FVector(K.X,K.Y,K.Z)+Side*Offset;
			FWheelContact Pair;
			CountySurface::FHit Front,Rear;
			CountySurface::Sample(Q,F,{},Pair,Front,Rear);
			Check(Pair.Front && Pair.Rear && Front.Road.RoadId==72 && Rear.Road.RoadId==72 &&
				Front.Kind==(FMath::Abs(Offset)>R.HalfWidth ? Kind::Gravel : Kind::Asphalt),
				TEXT("box lane and shoulder support"),D,Offset);
		}
	}
	UE_LOG(LogTemp,Display,TEXT("ExpansionCulvert W15 samples=%d road=%d minimumCoverM=%.4f failures=%d"),Points,Roads,Minimum,Failures);
}
