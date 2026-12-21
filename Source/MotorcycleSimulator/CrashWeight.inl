// Inside FCrashReview. Recreated approaches on the actual JD and DE bends.
// Station and heading come from minimap fits. They are not recorded inputs.
const bool Weight=FParse::Param(FCommandLine::Get(),TEXT("CrashWeight"));
FVector WitnessEye, WitnessAim;
FString Loads=TEXT("case,tick,serial,part,kind,id,hit,closing,slip,ns,tangent,work,repair,time,x,y,z,nx,ny,nz,lx,ly,lz,vx,vy,vz,ax,ay,az,wx,wy,wz,ox,oy,oz,ix,iy,iz,fx,fy,fz,trunk,yielded\n");
FString Budget=TEXT("case,tick,body,support,kinetic,height,gravity,drag,contact,repair,damping,buoyancy,caps,brush,ground,metal,grass,gravel,cues,seconds,wood,stone,neutral\n");
FString Voices=TEXT("case,tick,generation,serial,seconds,surface,strength,slip,part,id,ns,closing,loss\n");
uint32 Seen=0, Heard=0;
void WeightStart(AMotorcyclePawn& Bike,FVector& P,double& Yaw,double& Pitch,double& Speed,double& Roll)
{
	Seen=Heard=0;
	auto* PC=CastChecked<ARiderController>(Bike.GetController());
	PC->Experience->Settings.EnvironmentMix[int32(FlintMix::ELayer::Wind)]=1.5f;
	const bool Bluff=Scene==Bush || Scene==BushSide;
	const bool Bank=Scene==Downhill;
	const auto& Map=FCounty::Get();
	const auto& E=Map.Edges[Map.FindEdge(Bluff ? TEXT("DE") : TEXT("JD"))];
	double D=Bank ? 2791. : Bluff ? 228. : 2159.;
	const double Offset=Bank ? -5.132 : Bluff ? 4.714 : 4.494;
	const double Angle=Bank ? 124.75 : Bluff ? 169.25 : 168.25;
	const auto A=E.At(D);
	const auto Ahead=E.At(D+(Bluff ? 34. : 42.));
	WitnessEye=Ahead.P-Ahead.R*3.8+FVector(0.,0.,8.);
	WitnessAim=E.At(D+(Bluff ? 19. : 26.)).P+FVector(0.,0.,.4);
	if (Scene==Driveway || Scene==BrushRail || Scene==Scrub || Scene==WheelPair) return;
	if (Scene==TreeStrike || Scene==SteelStrike)
	{
		// Head-on, equal release speed and upright posture against existing
		// shapes. Choose an open trunk on the level valley floor.
		Speed=16.;
		if (Scene==SteelStrike)
		{
			const auto Guard=E.At(2166.);
			P=Guard.P+Guard.R*1.8+FVector(0.,0.,.96);
			Yaw=Guard.R.Rotation().Yaw;
			return;
		}
		double Best=1.e9;
		for (const FVector& Root:Bike.GetWorld()->GetSubsystem<UCrashScenery>()->Trunks)
		{
			if (FMath::Abs(Root.Z)>2. || Root.X<150. || Root.X>1100. || FMath::Abs(Root.Y)>260.) continue;
			const FVector Start=Root-FVector(3.4,0.,0.);
			const auto Land=CountySurface::Query(Start,FVector::ForwardVector,{});
			if (!Land.bValid || Land.Kind!=CountySurface::EKind::Grass || Land.Normal.Z<.9996) continue;
			const double Score=FMath::Abs(Root.Z-Land.Z)+.001*FMath::Abs(Root.Y);
			if (Score>=Best) continue;
			Best=Score;
			P={Start.X,Start.Y,Land.Z+.96};
		}
		bValid &= Best<1.e9;
		Yaw=0.;
		return;
	}
	P=A.P+A.R*Offset+FVector(0.,0.,.96);
	Yaw=Angle;
	Pitch=FMath::RadiansToDegrees(FMath::Atan(E.Grade(D)));
	Speed=Bank ? 46.94 : Bluff ? 42. : 35.35;
	Roll=Bank ? .53 : Bluff ? -.74 : -.53;
	UE_LOG(LogTemp,Display,TEXT("Approach %s station=%.2f xy=%.3f,%.3f yaw=%.3f road=%.3f grade=%.4f"),Shots[Scene].Name,D,P.X,P.Y,Yaw,A.T.Rotation().Yaw,E.Grade(D));
}

void WeightStep(const UAssistedRide& R)
{
	const auto& C=R.Crash;
	const auto& S=R.CrashSound;
	const TCHAR* Name=Shots[Scene].Name;
	if (Seen>C.EventCount) Seen=0;
	bValid &= C.EventCount-Seen<=C.EventCapacity;
	while (Seen<C.EventCount)
	{
		const auto& E=C.Events[Seen++%C.EventCapacity];
		Loads.Appendf(TEXT("%s,%d,%u,%d,%d,%u,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.7f,%.7f"),
			Name,Steps,Seen,int32(E.Part),int32(E.Material),E.ObjectId,int32(E.bStrike),E.NormalMps,E.SlipMps,
			E.NormalNs,E.TangentNs,E.WorkJ,E.RepairM,E.Time);
		for (const FVector& V:{E.PointM,E.Normal,E.ArmM,E.BeforeVelocity,E.AfterVelocity,E.BeforeSpin,E.AfterSpin,E.InstancePoint,E.InstanceNormal})
			Loads.Appendf(TEXT(",%.6f,%.6f,%.6f"),V.X,V.Y,V.Z);
		Loads.Appendf(TEXT(",%d,%d\n"),int32(E.bTrunk),int32(E.bYielded));
	}
	if (Heard>S.Hits.Total) Heard=0;
	while (Heard<S.Hits.Total)
	{
		const auto& H=S.Hits.Events[Heard++%S.Hits.Capacity];
		Voices.Appendf(TEXT("%s,%d,%u,%u,%.6f,%d,%.5f,%.4f,%d,%u,%.5f,%.5f,%.4f\n"),Name,Steps,S.Generation,Heard,H.Seconds,int32(H.Surface),H.Strength,H.Slip,
			int32(H.Part),H.ObjectId,H.ImpulseNs,H.ClosingMps,H.LossJ);
	}
	const auto Pose=C.Root();
	const auto O=Pose.GetRotation().UnrotateVector(C.Omega);
	const double K=.5*C.MassKg*(C.Velocity.SizeSquared()+O.Dot(O*C.InertiaPerKg()))+C.WheelJ();
	Budget.Appendf(TEXT("%s,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%u,%.5f,%.5f,%.5f,%.5f,%u,%.6f,%.5f,%.5f,%.5f\n"),
		Name,Steps,int32(R.bDynamic),int32(C.bSupported),K,(Pose.GetLocation().Z*.01-.39*Pose.GetRotation().GetAxisZ().Z),
		C.GravityJ,C.DragJ,C.ContactJ,C.RepairJ,C.DampingJ,C.BuoyancyJ,C.Exhausted,C.BrushSerial,S.Scrape,S.MetalDrag,S.GrassDrag,S.GravelDrag,S.Hits.Total,S.Hits.Seconds,S.WoodDrag,S.StoneDrag,S.BarrierDrag);
}

void SaveWeight()
{
	for (auto Pair:{TPair<const TCHAR*,FString*>(TEXT("Loads"),&Loads),{TEXT("Budget"),&Budget},{TEXT("Cues"),&Voices}})
		bValid &= FFileHelper::SaveStringToFile(*Pair.Value,*(FPaths::ProjectSavedDir()/FString(Pair.Key)+TEXT(".csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
