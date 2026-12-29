// Use the same full-footprint reservations as the existing farm accents.
// Separate random stream per root so this cannot reseed the county.
static void ShadePockets(FFlintScene& S,const FGuard& Guard,const TArray<uint8>& Bytes,uint32 Count)
{
	if (!Vegetation04::Enabled()) return;
	const auto& Land=FireTower::Data();
	Vegetation04::FWindow Farm;
	Farm.Bind(Land,false);
	FAccent Forms[7];
	AccentMeshes(S,Forms);

	for (uint32 I=0;I<Count;++I)
	{
		FSite Row;
		FMemory::Memcpy(&Row,Bytes.GetData()+12+I*sizeof(FSite),sizeof(Row));
		if (Row.Code>=32 || Row.Distance>48.) continue;
		const double Weight=Farm.Weight(Row.X,Row.Y);
		if (Weight<=0.) continue;
		FRandomStream Stream(int32(SeedAt(0x70617463,Row.X,Row.Y)));
		if (Stream.FRand()>Weight) continue;
		for (int32 J=0;J<9;++J)
		{
			const double Angle=Stream.FRand()*2.*UE_DOUBLE_PI;
			const double D=Stream.FRandRange(1.6f,7.3f);
			const double CX=Row.X+D*FMath::Cos(Angle),CY=Row.Y+D*FMath::Sin(Angle);
			const int32 Type=D<4.7 && Stream.FRand()<.74 ? 0 : Stream.FRand()<.13 ? 5:3;
			for (int32 K=0;K<(Type==0 ? 5:9);++K)
			{
				auto& F=Forms[Type+Stream.RandRange(0,Type ? 1:2)];
				const double X=CX+Stream.FRandRange(-1.42f,1.42f),Y=CY+Stream.FRandRange(-1.42f,1.42f);
				if (!F.Group || !Guard.Clear(X,Y) || Farm.Weight(X,Y)<=0.) continue;
				FireTowerData::Hit H;
				if (!Land.Query(X,Y,H) || H.Kind || H.NZ<.95) continue;
				const auto& Face=Land.Faces[H.FaceIndex];
				if (Saddle::Cover(Face.A)>2 || Saddle::Cover(Face.B)>2 || Saddle::Cover(Face.C)>2) continue;
				const FVector N(H.NX,H.NY,H.NZ);
				const auto Rot=FRotationMatrix::MakeFromZX(N,Horizontal(Stream.FRand()*6.283185)).ToQuat();
				const double Scale=FMath::Min(.79/F.Span,double(Stream.FRandRange(.72f,1.32f)));
				F.Poses.Emplace(Rot,FVector(X,Y,H.Z-.012)*100.,FVector(Scale));
			}
		}
	}
	for (auto& F:Forms)
	{
		if (!F.Group) continue;
		if (Detail05.bEnabled)
		{
			Detail05.Queue(F.Group,F.Poses,FVergeDetail::Accent);
			continue;
		}
		F.Group->AddInstances(F.Poses,false,false,false);
		UE_LOG(LogTemp,Display,TEXT("Veg04 FarmLane accent=%s material=%s far=%s live=%d"),
			*F.Group->GetStaticMesh()->GetPathName(),*F.Group->GetMaterial(0)->GetPathName(),
			*F.Group->GetMaterial(1)->GetPathName(),F.Group->GetInstanceCount());
	}
}
