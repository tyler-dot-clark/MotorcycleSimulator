// Included inside MapCPlaces. Use final contact heights, even across a slope.
// Each panel includes both end posts. A rail is never a hidden solid wall.
static void RiverBale(const FSite& B,double H)
{
	const double R=H*.5;
	const FLinearColor Straw(.52f,.323f,.102f);
	auto Strand=[&](double X,double Ring,double Step)
	{
		const double A=UE_TWO_PI*Step/24.;
		return B.At(X*R,R*Ring*FMath::Cos(A),R*(.93+Ring*FMath::Sin(A)));
	};
	for (int32 I=0;I<24;++I)
	{
		B.S.Quad(Strand(-1.,1.,I),Strand(-1.,1.,I+1),Strand(1.,1.,I+1),Strand(1.,1.,I),
			Straw*float(.83+.14*FMath::Sin(5.*I)));
		for (double Side:{-1.,1.})
		{
			B.S.Tri(Strand(Side,0.,0),Strand(Side,1.,I),Strand(Side,1.,I+1),Straw);
			for (double K:{.32,.54,.71,.92})
			{
				const double X=Side*1.011;
				B.S.Quad(Strand(X,K,I),Strand(X,K,I+1),Strand(X,K+.04,I+1),Strand(X,K+.04,I),Straw*.61f);
			}
			B.S.Quad(Strand(.65*Side,1.01,I),Strand(.65*Side,1.01,I+1),
				Strand(.69*Side,1.01,I+1),Strand(.69*Side,1.01,I),Pine);
		}
	}
	B.S.Obstacle(B.At(0.,0.,R*.93),{H,H*.90,H*.86},B.T.Rotation().Yaw,ECountyLayer::Wood);
}

static void RiverDetails(FFlintScene& S,const FarmCraft::FSet& Finishes)
{
	TArray<TArray<double>> Rows;
	if (!Load(TEXT("RiverDetails.txt"),5,Rows) || Rows.IsEmpty())
	{
		UE_LOG(LogTemp,Error,TEXT("Boathouse detail inventory missing"));
		return;
	}
	int32 Built=0;
	for (const auto& Row:Rows)
	{
		FireTowerData::Hit Ground;
		if (!FireTower::Data().Query(Row[1],Row[2],Ground)) continue;
		const double Angle=FMath::DegreesToRadians(Row[3]), H=Row[4];
		const FVector T(FMath::Cos(Angle),FMath::Sin(Angle),0.);
		const FSite B{S,{Row[1],Row[2],Ground.Z},T,{-T.Y,T.X,0.}};
		if (ValleyLand::Farm && Row[0]==4. && FMath::Abs(Row[1]+6170.)<60. && FMath::Abs(Row[2]-6600.)<30.) { ++Built; continue; }
		if (Row[0]==1.)
		{
			B.Box(0.,0.,H*.5-.16,{.48,.48,H+.32},{.41f,.146f,.084f},ECountyLayer::Brick,true);
			B.Box(0.,0.,H,{.57,.57,.12},Cream,ECountyLayer::Concrete);
			B.Box(0.,0.,H+.087,{.45,.45,.06},Cream,ECountyLayer::Concrete);
			B.Box(-.248,0.,H-.27,{.03,.29,.14},Slate);
		}
		else if (Row[0]==2. || Row[0]==3.)
		{
			const FLinearColor Finish=Row[0]==2. ? Cream*.79f : Pine*.78f;
			const auto Wood=ECountyLayer::Wood;
			FarmCraft::FBatch Batch{B,Finishes,TEXT("fence")};
			const bool Timber=Finishes.Ready && Row[0]==3.;
			FVector Ends[2];
			for (int32 I=0;I<2;++I)
			{
				const FVector End=B.At(I ? 1.32 : -1.32,0.,0.);
				FireTowerData::Hit G;
				if (!FireTower::Data().Query(End.X,End.Y,G)) return;
				Ends[I]={End.X,End.Y,G.Z};
				if (Timber) Batch.Box(FarmCraft::Timber,I ? 1.32 : -1.32,0.,G.Z-Ground.Z+.5*H-.12,{.135,.135,H+.24},true);
				else B.Box(I ? 1.32 : -1.32,0.,G.Z-Ground.Z+.5*H-.12,{.135,.135,H+.24},Finish,Wood,true);
			}
			const FSite Panel{S,(Ends[0]+Ends[1])*.5,T,B.R};
			for (double F:{.25,.56,.87})
			{
				TGuardValue<ECountyLayer> Layer(S.Layer,Wood);
				const FVector Up(0.,0.,H*F);
				if (Timber)
				{
					Batch.Bar(FarmCraft::Timber,{-1.32,0.,Ends[0].Z-Ground.Z+H*F},{1.32,0.,Ends[1].Z-Ground.Z+H*F},.083,.133);
					for (int32 I=0;I<2;++I)
					{
						const double Z=Ends[I].Z-Ground.Z+H*F,X=I ? 1.32 : -1.32;
						Batch.Rod(FarmCraft::Iron,{X,-.079,Z},{X,.079,Z},.012);
					}
				}
				else S.Beam(Ends[0]+Up,Ends[1]+Up,.083,.133,Finish);
				S.Obstacle(Panel.At(0.,0.,H*F),{2.64,.083,.133},T.Rotation().Yaw,Wood);
			}
			if (Timber) Batch.FinishBatch();
		}
		else if (Row[0]==4. && Finishes.Ready)
		{
			// Scale the source's measured bounds about the same partially
			// buried centre as the original bale. Never use mesh collision.
			FarmCraft::FBatch Batch{B,Finishes,TEXT("hay-roll")};
			const FBox Bounds=Finishes.Straw->GetBoundingBox();
			const FVector Scale=FVector(H*100.)/Bounds.GetSize();
			const FQuat Facing=T.Rotation().Quaternion();
			const FVector Centre=B.At(0.,0.,H*.465);
			Batch.Part(FarmCraft::Roll,FTransform(Facing,Centre*100.-Facing.RotateVector(Bounds.GetCenter()*Scale),Scale));
			Batch.FinishBatch();
			S.Obstacle(Centre,{H,H*.90,H*.86},T.Rotation().Yaw,ECountyLayer::Wood);
		}
		else if (Row[0]==4.) RiverBale(B,H);
		else continue;
		++Built;
	}
	if (Built!=Rows.Num()) UE_LOG(LogTemp,Error,TEXT("Boathouse detail support failed"));
	UE_LOG(LogTemp,Display,TEXT("River details supported=%d"),Built);
}
