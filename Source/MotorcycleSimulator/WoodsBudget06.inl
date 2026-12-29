// Development Editor V06 only. No ownership of roots, physics, culling or shadows.
// Patches and plant batches are immutable after Build except for the active ID
// prefixes. The scheduler is reset on each Build before the next world tick.
struct FWoodsBudget06
{
	// Limit both individual ISM writes and the number of dirty group submissions.
	static constexpr int32 Writes=1024, Calls=3;
	static constexpr double AheadM=16., RetainM=49., TravelM=40.;
	struct FJob
	{
		FBatch* Batch;
		FIntVector Cell;
		double Priority;
		bool bAdd;
	};
	TSet<FIntVector> Tracked;
	TArray<FJob> Jobs;
	bool bEnabled=false;
	int32 Late=0,Cancelled=0;
	bool bDeferred=false;

	static double Distance(const FIntVector& Cell,const FVector& P)
	{
		const double M=Cell.Z;
		const double X=FMath::Max(0.,FMath::Abs(P.X-(Cell.X+.5)*M)-M*.5);
		const double Y=FMath::Max(0.,FMath::Abs(P.Y-(Cell.Y+.5)*M)-M*.5);
		return FMath::Sqrt(X*X+Y*Y);
	}

	static double Band(int32 M)
	{
		return M==BladeM ? CountyGraphics::BladeResidencyM() : Floor.bSplit && M==CrownM ? 450. : 205.;
	}

	void Refresh(const FVector& P)
	{
		// Look up potentially entering cells by grid address. Include partially
		// loaded and retiring cells in reconsideration, even after a teleport.
		for (int32 M:{BladeM,DetailM,CrownM})
		{
			const double D=Band(M)+AheadM;
			for (int32 X=FMath::FloorToInt32((P.X-D)/M);X<=FMath::FloorToInt32((P.X+D)/M);++X)
				for (int32 Y=FMath::FloorToInt32((P.Y-D)/M);Y<=FMath::FloorToInt32((P.Y+D)/M);++Y)
				{
					const FIntVector Cell(X,Y,M);
					if (Floor.Patches.Contains(Cell) && Distance(Cell,P)<D) Tracked.Add(Cell);
				}
		}
		for (const auto& Job:Jobs)
			if (Job.bAdd!=(Distance(Job.Cell,P)<Band(Job.Cell.Z)+(Job.bAdd ? RetainM:AheadM))) ++Cancelled;
		Jobs.Reset();
		for (auto It=Tracked.CreateIterator();It;++It)
		{
			const FIntVector Cell=*It;
			auto& Patch=Floor.Patches.FindChecked(Cell);
			// Compare slack before the original V05 load window. The smallest
			// slack is urgent. Removals wait behind all additions, in all headings.
			const double Slack=Distance(Cell,P)-Band(Cell.Z);
			const bool Load=Slack<(Patch.bResident ? RetainM:AheadM);
#if WITH_DEV_AUTOMATION_TESTS
			if (Load!=Patch.bResident) Saddle::ResidentBlocks+=Load ? 1:-1;
#endif
			Patch.bResident=Load;
			bool HasWork=false;
			for (auto& Pair:Patch.Plants)
			{
				auto& B=Pair.Value;
				if (B.Active.Num()==(Load ? B.Poses.Num():0)) continue;
				// On a long trip additions can otherwise starve every
                // removal. Reclaim expired groups before speculative work.
                const bool Expired=Saddle::Expansion02() && !Load && Slack>120.;
                Jobs.Add(FJob{&B,Cell,Load ? Slack:Expired ? -Slack:RetainM+1.,Load});
				HasWork=true;
			}
			if (!HasWork && !Load) It.RemoveCurrent();
		}
		Jobs.Sort([](const FJob& A,const FJob& B){ return A.Priority>B.Priority; });
		Floor.Last=P;
		Floor.bStarted=true;
	}

	void Tick(const FVector& P)
	{
		const double Move2=FVector::DistSquared2D(Floor.Last,P);
		const bool Jump=!Floor.bStarted || Move2>TravelM*TravelM;
		if (!Jump && Move2<64. && Jobs.IsEmpty()) return;
		const double Start=FPlatformTime::Seconds();
		if (Jump || Move2>=64.) Refresh(P);
		// The rear pass submitted last frame overlaps this frame's uploads.
		// Give that pass a clear interval when there's still a full
		// eight-metre streaming stride to spare. Never wait twice, on a jump
		// or for pending visible coverage. No dependency in the other direction.
		static const bool Pace=Saddle::Performance02() && !FParse::Param(FCommandLine::Get(),TEXT("P2Immediate"));
		const bool Busy=Pace && GFrameCounter>0 && Saddle::RearSubmission==GFrameCounter-1;
		if (Busy && !Jump && !bDeferred && !Jobs.IsEmpty() &&
			(!Jobs.Last().bAdd || Jobs.Last().Priority>=8.+FMath::Sqrt(FVector::DistSquared2D(P,Floor.Last))))
		{
			bDeferred=true;
			return;
		}
		bDeferred=false;
		int32 Added=0,Removed=0,Groups=0;
        // The powered harness may take twenty simulation updates per render.
        // Scale the bounded queue by actual backlog, never by a route or flag.
        const int32 Rate=Saddle::Expansion02() && Jobs.Num()>96 ? 3:1;
		while (!Jobs.IsEmpty() && (Jump || (Added+Removed<Rate*Writes && Groups<Rate*Calls)))
		{
			const auto Job=Jobs.Last();
			auto& B=*Job.Batch;
			auto* Mesh=B.Mesh.Get();
			if (!ensure(Mesh))
			{
				Jobs.Pop(EAllowShrinking::No);
				continue;
			}
			const int32 Live=B.Active.Num();
			const int32 Need=Job.bAdd ? B.Poses.Num()-Live:Live;
			// Keep an ordinary group in a single submission. Only oversized
			// batches should dirty the same component split over several frames.
			if (!Jump && Groups && Need>Rate*Writes-Added-Removed) break;
			const int32 N=Jump ? Need:FMath::Min(Rate*Writes-Added-Removed,Need);
			// Keep a prefix of poses in stable ID order, regardless of the
			// component's internal remove-swap order. Reversals resume from it.
			if (Job.bAdd)
			{
				const TArrayView<const FTransform> Poses(B.Poses.GetData()+Live,N);
				B.Active.Append(Mesh->AddInstancesById(Poses,false,false));
				Added+=N;
			}
			else
			{
				const TArrayView<const FPrimitiveInstanceId> Ids(B.Active.GetData()+Live-N,N);
				Mesh->RemoveInstancesById(Ids,false);
				B.Active.SetNum(Live-N,EAllowShrinking::No);
				Removed+=N;
			}
			if (Need==N) Jobs.Pop(EAllowShrinking::No);
			++Groups;
		}
		Floor.Live+=Added-Removed;
#if WITH_DEV_AUTOMATION_TESTS
		Saddle::ForestFrame=GFrameCounter;
		Saddle::ForestAdded=Added;
		Saddle::ForestRemoved=Removed;
		Saddle::ForestLive=Floor.Live;
#endif
		if (Detail05.bAudit && Groups)
		{
			// A pending addition closer than the old band's 8 m update stride
			// risks visible holes, even if the current graphics preset hides it.
			for (const auto& Job:Jobs)
				if (Job.bAdd && Distance(Job.Cell,P)<Band(Job.Cell.Z)-8.) { ++Late; break; }
			UE_LOG(LogTemp,Display,TEXT("V06 floor jump=%d x=%.1f y=%.1f add=%d release=%d active=%d pending=%d calls=%d cancelled=%d late=%d ms=%.4f"),
				Jump,P.X,P.Y,Added,Removed,Floor.Live,Jobs.Num(),Groups,Cancelled,Late,(FPlatformTime::Seconds()-Start)*1000.);
		}
	}

	// Opt-in, isolated from ride timing. Exercise the same ISMs before the
	// first visible frame, including a jump while requests are still pending.
	void Audit()
	{
		if (!bEnabled || !Detail05.bAudit || !FParse::Param(FCommandLine::Get(),TEXT("WoodsAudit"))) return;
		const auto* Lane=Saddle::ByRoad(202);
		if (!Lane || Lane->Length<225.) { UE_LOG(LogTemp,Error,TEXT("V06 floor audit needs FC-0202")); return; }
		auto At=[Lane](double D)
		{
			const auto Q=FireTower::Data().At(Lane->Begin+D);
			return FVector(Q.X,Q.Y,Q.Z);
		};
		int32 Errors=0;
		auto Inspect=[&](FVector P)
		{
			for (int32 N=0;N<128 && !Jobs.IsEmpty();++N) Tick(P);
			if (!Jobs.IsEmpty()) ++Errors;
			TMap<UInstancedStaticMeshComponent*,TSet<int32>> Seen;
			int32 Checked=0;
			for (const auto& Pair:Floor.Patches)
			{
				const auto& Patch=Pair.Value;
				const double Slack=Distance(Pair.Key,P)-Band(Pair.Key.Z);
				if ((!Patch.bResident && Slack<0.) || (Patch.bResident && Slack>RetainM+8.)) ++Errors;
				for (const auto& Entry:Patch.Plants)
				{
					const auto& B=Entry.Value;
					auto* Mesh=B.Mesh.Get();
					if (!Mesh || B.Active.Num()!=(Patch.bResident ? B.Poses.Num():0)) { ++Errors; continue; }
					auto& Ids=Seen.FindOrAdd(Mesh);
					for (int32 I=0;I<B.Active.Num();++I)
					{
						const auto Id=B.Active[I];
						FTransform Actual;
						if (Ids.Contains(Id.Id) || !Mesh->IsValidId(Id) ||
							!Mesh->GetInstanceTransform(Mesh->GetInstanceIndexForId(Id),Actual) ||
							!Actual.GetLocation().Equals(B.Poses[I].GetLocation(),.15) ||
							!Actual.GetScale3D().Equals(B.Poses[I].GetScale3D(),.001) ||
							!Actual.GetRotation().Equals(B.Poses[I].GetRotation(),.001)) ++Errors;
						Ids.Add(Id.Id);
						++Checked;
					}
				}
			}
			for (const auto& Pair:Seen)
				if (Pair.Key->GetInstanceCount()!=Pair.Value.Num()) ++Errors;
			if (Checked!=Floor.Live) ++Errors;
			UE_LOG(LogTemp,Display,TEXT("V06 floor audit x=%.1f y=%.1f checked=%d errors=%d pending=%d cancelled=%d late=%d"),
				P.X,P.Y,Checked,Errors,Jobs.Num(),Cancelled,Late);
		};
		const FVector Start=At(140.),Empty=Start+FVector(8000.,0.,0.);
		Tick(Start);
		Inspect(Start);
		const int32 Initial=Floor.Live;
		for (int32 I=1;I<=340;++I) Tick(At(140.+I*.25));
		Inspect(At(225.));
		for (int32 I=1;I<=340;++I) Tick(At(225.-I*.25));
		Inspect(Start);
		for (int32 I=1;I<=340;++I)
		{
			Tick(At(140.+I*.25));
			if (!Jobs.IsEmpty() && Jobs.Last().bAdd) break;
		}
		Tick(Empty);
		Inspect(Empty);
		if (Floor.Live || !Cancelled) ++Errors;
		Tick(Start);
		Inspect(Start);
		if (Initial!=Floor.Live || Late) ++Errors;
		Tick(Empty);
		if (Errors || Floor.Live) UE_LOG(LogTemp,Error,TEXT("V06 floor audit failed errors=%d remaining=%d"),Errors,Floor.Live);
		Floor.bStarted=false;
		Tracked.Reset();
		Cancelled=Late=0;
	}
};
static FWoodsBudget06 WoodsBudget06;
