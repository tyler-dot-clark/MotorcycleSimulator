// Part of FFireTowerVerification. Exercise both paths from the game world,
// including Chaos's cooked deck rather than only the authoring triangles.
	static bool Straddles(FVector P,FVector Forward,int32 Crossing)
	{
		const auto Half=Forward*(.5*WheelDynamics::WheelbaseM);
		const bool EastCut=Crossing==6;
		const double D=EastCut ? P.X-FireTowerData::CutX : P.Y-FireTowerData::CutY;
		return FMath::Abs(D)<FMath::Abs(EastCut ? Half.X : Half.Y);
	}

	void CheckBoundaries(AMotorcyclePawn& Bike)
	{
		const auto& Tile=FireTower::Data();
		auto& World=*Bike.GetWorld();
		FCollisionQueryParams Params(SCENE_QUERY_STAT(FireTowerBoundary),true,&Bike);
		int32 ByTile[4]={}, Sliver=0;
		static const FName Tags[]={TEXT("QT_NW"),TEXT("QT_NE"),TEXT("QT_SW"),TEXT("QT_SE")};
		for (int32 I=0; I<9; ++I)
		{
			const auto& Cross=FireTowerData::Crossings[I];
			const bool EastCut=I==6;
			const int32 Axis=EastCut ? 0 : 1;
			const double Plane=EastCut ? FireTowerData::CutX : FireTowerData::CutY;
			double WorstMm=-1.,WorstStep=0.;
			FVector WorstPoint=FVector::ZeroVector;
			int32 Traces=0;
			auto Cooked=[&](FVector P,uint32 Type)
			{
				FireTowerData::Hit H;
				if (!Tile.Query(P.X,P.Y,H) || H.Kind!=Type)
				{
					Check(false,TEXT("seam CPU kind"),P.X,P.Y);
					return;
				}
				P.Z=H.Z;
				const FVector A=P*100.+FVector(0,0,10),B=P*100.-FVector(0,0,10);
				FHitResult Hit;
				if (!World.LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Params) || !Hit.GetComponent())
				{
					UE_LOG(LogTemp,Error,TEXT("FireTowerM2 cooked gap at %.10f %.10f parent=%u"),P.X,P.Y,H.FaceIndex);
					Check(false,TEXT("seam visibility gap"),H.S,H.Offset);
					return;
				}
				++Traces;
				const double Mm=FMath::Abs(Hit.ImpactPoint.Z-P.Z*100.)*10.;
				if (Mm>WorstMm) { WorstMm=Mm; WorstPoint=P; }
				Check(Mm<=1. && Hit.ImpactNormal.Z>.9,TEXT("seam cooked height"),H.S,H.Offset);
				// A ray exactly on a shared edge can legally hit either panel.
				// Just inside either half, there must be only one owner.
				if (!Tile.Tiles.empty())
				{
					const unsigned Owner=FireTowerData::Owner(P.X,P.Y);
					const unsigned Adjacent=Owner^(EastCut ? 1u : 2u);
					if (Hit.GetComponent()->ComponentHasTag(Tags[Owner])) ++ByTile[Owner];
					else if (P[Axis]==Plane && Hit.GetComponent()->ComponentHasTag(Tags[Adjacent])) ++ByTile[Adjacent];
					else Check(false,TEXT("unexpected collision tile"),H.S,H.Offset);
				}
				if (P[Axis]!=Plane)
				{
					auto Other=Params;
					Other.AddIgnoredComponent(Hit.GetComponent());
					FHitResult Duplicate;
					Check(!World.LineTraceSingleByChannel(Duplicate,A,B,ECC_Visibility,Other),
						TEXT("overlapping panel interiors"),H.S,H.Offset);
				}
			};

			for (double L:{-3.70,-1.75,0.,1.75,3.70})
			{
				// Solve the lateral address along the actual cut. Interpolating
				// the survey tangent alone can miss the seam on tight curves.
				const auto K=Tile.At(Cross[1]);
				FVector P(K.X,K.Y,K.Z);
				P[Axis]=Plane;
				FireTowerData::Hit H;
				for (int32 Iter=0;Iter<12;++Iter)
				{
					if (!Tile.Query(P.X,P.Y,H) || FMath::Abs(L-H.Offset)<1.e-9) break;
					const auto T=Tile.At(H.S);
					P[1-Axis]+=(L-H.Offset)/(EastCut ? T.TX : -T.TY);
				}
				const uint32 Type=FMath::Abs(L)>3.5 ? 2u : 1u;
				Check(H.Kind==Type && FMath::Abs(L-H.Offset)<1.e-6,TEXT("cut lateral address"),Cross[1],L);
				for (double Shift:{-.02,-.0002,0.,.0002,.02})
				{
					P[Axis]=Plane+Shift;
					Cooked(P,Type);
				}
				if (Type==2) continue;
				const int32 Lane=L<0. ? 0 : L>0. ? 2 : 1;
				Check(FMath::Abs(H.S-Cross[Lane])<.001,TEXT("cut station"),H.S,L);
				P[Axis]=Plane;
				P.Z=H.Z;
				const auto T=Tile.At(H.S);
				for (int32 Sign:{-1,1})
				{
					auto Heading=FVector(Sign*T.TX,Sign*T.TY,0.).Rotation();
					double Last=0.;
					for (int32 J=-100;J<=100;++J)
					{
						// Move along the local tangent, taking a cross section
						// every cm while each wheel rolls onto the next piece.
						const auto Q=P+FVector(Sign*T.TX,Sign*T.TY,0.)*(.01*J);
						FWheelContact Pair;
						CountySurface::FHit Front,Rear;
						const bool OK=RideSupport::GroundPitch(Q,Heading,{});
						CountySurface::Sample(Q,Heading.Vector(),{},Pair,Front,Rear);
						const double Angle=FMath::RadiansToDegrees(FMath::Asin(Pair.SlopeSin));
						if (!OK || !Pair.Front || !Pair.Rear || Front.Kind!=Kind::Asphalt || Rear.Kind!=Kind::Asphalt ||
							FMath::Abs(Angle-Heading.Pitch)>.003)
						{
							Check(false,TEXT("boundary contact sweep"),H.S,L);
							break;
						}
						if (!J) Check(Straddles(Q,Heading.Vector(),I),TEXT("split patch pair"),H.S,L);
						if (J>-100) WorstStep=FMath::Max(WorstStep,FMath::Abs(Heading.Pitch-Last));
						Last=Heading.Pitch;
					}
				}
			}
			if (I==7)
			{
				// Clipped north-side centroids of QT parents 347702 and 347703,
				// independently reconstructed from M1. Areas 0.570 and 0.055 mm².
				const int32 Before=Traces;
				Cooked(FVector(1486.5021890769597,-100.18757982130323,0.),1);
				Cooked(FVector(1486.5027221491707,-100.18757982130323,0.),1);
				for (double Shift:{-.00078157538428,0.,.0002})
					Cooked(FVector(1486.5023508914246,Plane+Shift,0.),1);
				Sliver=Traces-Before;
			}
			Check(WorstStep<.01,TEXT("pitch step at cut"),Cross[1],WorstStep);
			UE_LOG(LogTemp,Display,TEXT("FireTowerM2 seam=%d traces=%d maxMm=%.6f x=%.9f y=%.9f stepDeg=%.7f"),
				I+1,Traces,WorstMm,WorstPoint.X,WorstPoint.Y,WorstStep);
		}
		if (!Tile.Tiles.empty())
			for (int32 Count:ByTile) Check(Count>0,TEXT("tile contributed cooked hits"));
		UE_LOG(LogTemp,Display,TEXT("FireTowerM2 cooked NW=%d NE=%d SW=%d SE=%d sliver=%d"),
			ByTile[0],ByTile[1],ByTile[2],ByTile[3],Sliver);
		for (double DX:{-.0001,0.,.0001})
		for (double DY:{-.0001,0.,.0001})
		{
			const FVector P(FireTowerData::CutX+DX,FireTowerData::CutY+DY,0.);
			const auto Ground=CountySurface::Query(P,FVector::ForwardVector,{});
			Check(Ground.bValid && Ground.Kind==Kind::Grass && FMath::Abs(Ground.Z-FCounty::Get().Ground(P))<.001,
				TEXT("terrain corner"),P.X,P.Y);
		}
	}
