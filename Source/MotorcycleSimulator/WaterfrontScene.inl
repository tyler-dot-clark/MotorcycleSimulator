// Included by MapCPlaces. The hydraulic layer receives light but never casts
// a shadow or participates in suspension, crash, visibility or recovery queries.
static void Flow(FFlintScene& S)
{
	auto* Source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Waterfront.M_Waterfront"));
	if (!Source) Source=S.Impl.Layers[int32(ECountyLayer::Water)];
	if (!Source) return;
	auto* Finish=UMaterialInstanceDynamic::Create(Source,&S.Owner());
	int32 Chunks=0,Triangles=0;
	for (const auto& C:Waterfront::Channels())
	{
		const int32 Across=C.Stream() ? 16:28;
		// Neighbouring sections duplicate exactly one row. Use integer multiples
		// of the longitudinal shader period when rebasing metre coordinates.
		for (int32 First=0;First+1<C.Rows.Num();First+=64)
		{
			FProcMeshSection Part;
			const int32 End=FMath::Min(First+64,C.Rows.Num()-1);
			constexpr double Period=20.*UE_DOUBLE_PI;
			const double Base=FMath::FloorToDouble(C.Rows[First].Station/Period)*Period;
			for (int32 I=First;I<=End;++I)
			{
				const auto& Row=C.Rows[I];
				for (int32 J=0;J<=Across;++J)
				{
					const double Lateral=C.Extent(I)*(2.*J/Across-1.);
					const FVector P=Row.Center+Lateral*Row.Right;
					FireTowerData::Hit Hit{};
					const double Depth=FireTower::Data().Query(P.X,P.Y,Hit,P.Z) ? P.Z-Hit.Z:0.;
					const uint32 N=Part.ProcVertexBuffer.Num();
					auto& V=Part.ProcVertexBuffer.AddDefaulted_GetRef();
					V.Position=P*100.;
					V.Normal=FVector::UpVector;
					V.Tangent=FProcMeshTangent(Row.Right,true);
					V.UV0=FVector2D(Lateral,Row.Station-Base);
					V.UV1=FVector2D(Depth,C.Stream() ? 1.:0.);
					Part.SectionLocalBox+=V.Position;
					if (J && I>First)
					{
						const uint32 A=N-uint32(Across)-2;
						Part.ProcIndexBuffer.Append({A,A+1,N,A,N,N-1});
						Triangles+=2;
					}
				}
			}
			auto* M=S.Impl.Part<UProceduralMeshComponent>();
			M->SetCastShadow(false);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetMaterial(0,Finish);
			M->SetProcMeshSection(0,Part);
			M->RegisterComponent();
			++Chunks;
		}
	}
	UE_LOG(LogTemp,Display,TEXT("Waterfront surface chunks=%d faces=%d material=%s"),Chunks,Triangles,*Source->GetName());

	// Cosmetic only. Compare the chassis height with the water before driving
	// the material so the deck overhead cannot disturb the creek below.
	AActor* Owner=&S.Owner();
	FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(Owner,
		[Owner,Mat=TWeakObjectPtr<UMaterialInstanceDynamic>(Finish),Gain=0.f,Anchor=FVector::ZeroVector](UWorld* W,ELevelTick,float Dt) mutable
	{
		if (W!=Owner->GetWorld() || !Mat.IsValid() || !W->GetFirstPlayerController()) return;
		APawn* Pawn=W->GetFirstPlayerController()->GetPawn();
		if (!Pawn) return;
		const FVector P=Pawn->GetActorLocation()*.01;
		Waterfront::FWater Water;
		const double Speed=FVector::Dist2D(Anchor,P)/FMath::Max(.002f,Dt);
		const bool InWater=Waterfront::Sample(P,Water) && Water.Depth<.65 && P.Z<Water.Surface+1.2;
		const float Target=InWater && Speed<35. ? float(FMath::SmoothStep(.12,2.,Speed)):0.f;
		Anchor=P;
		if (!Target && !Gain) return;
		Gain=FMath::FInterpConstantTo(Gain,Target,Dt,Target>Gain ? 6.f:2.f);
		Mat->SetVectorParameterValue(TEXT("Disturbance"),FLinearColor(P.X,P.Y,Gain));
	});
}

// A single retired outfitter canoe on two weathered trestles, outside
// the hand-carry width. A separate proxy follows the body, not the path.
static void BankCradle(FFlintScene& S)
{
	FVector P(-6992.,7421.15,0.);
	FireTowerData::Hit Bed{};
	if (!FireTower::Data().Query(P.X,P.Y,Bed)) return;
	P.Z=Bed.Z;
	const FSite B{S,P,FVector::RightVector,-FVector::ForwardVector};
	const auto Timber=ECountyLayer::Wood;
	for (double X:{-1.32,1.32})
	{
		for (double Y:{-.42,.42})
			B.Box(X,Y,.18,{.114,.114,.66},Pine,Timber);
		B.Box(X,0.,.47,{.12,1.27,.12},Pine,Timber);
	}
	TGuardValue<ECountyLayer> Paint(S.Layer,ECountyLayer::Base);
	const FLinearColor Hull(.387f,.058f,.019f),Interior(.317f,.278f,.175f),Ash(.46f,.326f,.161f);
	auto Rib=[&](int I,double Side,int K)
	{
		const double U=I/14., Tip=FMath::Pow(FMath::Abs(U),4.);
		const double Beam=.45*(1.-.72*U*U-.25*Tip);
		const double Width[]={.0,.69,.96,1.};
		const double Depth[]={.0,.04,.18,.36};
		return B.At(2.38*U,Side*Width[K]*Beam,.53+Depth[K]+Tip*.21);
	};
	for (double Side:{-1.,1.})
	{
		for (int I=-14;I<14;++I)
		{
			for (int K=0;K<3;++K)
			{
				const auto A=Rib(I,Side,K),C=Rib(I+1,Side,K),D=Rib(I+1,Side,K+1),E=Rib(I,Side,K+1);
				S.Quad(A,C,D,E,Hull);
				auto Inner=[&](FVector V){return V+FVector(.01*Side,0.,.007);};
				S.Quad(Inner(A),Inner(E),Inner(D),Inner(C),Interior);
			}
			S.Rod(Rib(I,Side,3),Rib(I+1,Side,3),.023,Ash);
		}
		B.Box(Side*1.18,0.,.824,{.247,.72,.042},Ash,Timber);
	}
	B.Box(0.,0.,.878,{.067,.89,.032},Ash,Timber);
	S.Obstacle(B.At(0.,0.,.68),{4.55,.79,.52},90.,Timber);
	for (double Side:{-1.,1.})
	{
		// Short erosion checks at the flare. Leave the working bank open.
		for (int I=0;I<4;++I)
		{
			const double X=-7012.-I*2.65;
			auto At=[&](double East)
			{
				const double Y=7425.+Side*(2.56+.12*I);
				FireTowerData::Hit H{};
				FireTower::Data().Query(East,Y,H);
				return FVector(East,Y,H.Z+.017);
			};
			const auto A=At(X),D=At(X-2.49);
			S.Beam(A,D,.145,.132,Pine,false,Timber);
			S.Cylinder(A,.066,.26,Pine);
		}
	}
}
