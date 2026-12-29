// Development-only visual trial. Included inside MapCPlaces. The source ribs
// still determine the planted area. Every sample is in east/south/up metres.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace CropTrial
{
	constexpr int32 Variants=3;

	// Alpha .32 selects solid, wind-responsive two-sided tissue in M_Leaves.
	// Retain leaf mass at a distance without an atlas, WPO shadows or LOD swaps.
	struct FForm
	{
		TArray<FVector> Points;
		TArray<FLinearColor> Colors;
		void Tri(FVector A,FVector B,FVector C,FLinearColor Hue)
		{
			Points.Append({A,B,C});
			Hue.A=.32f;
			Colors.Append({Hue,Hue,Hue});
		}
		void Stem(FVector A,FVector B,double R,FLinearColor Hue)
		{
			for (const FVector& Axis:{FVector::ForwardVector,FVector::RightVector})
			{
				const FVector Half=Axis*R;
				Tri(A-Half,A+Half,B+Half*.45,Hue);
				Tri(A-Half,B+Half*.45,B-Half*.45,Hue);
			}
		}

		void Grow(bool Corn,int32 Variant)
		{
			const FVector Z=FVector::UpVector;
			const FLinearColor Straw(.68f,.48f,.148f),Bark(.18f,.13f,.03f);
			const FLinearColor Hue=Corn ? FLinearColor(.132f,.258f,.033f) : FLinearColor(.068f,.153f,.042f);
			const float Tone=.82f+Variant*.18f;
			const double Phase=Variant*1.63;
			auto Radial=[](double Angle){ return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.); };
			Stem(-Z*.043,Z*(Corn ? 1.89 : .86),Corn ? .028 : .017,Corn ? Hue*1.15f : Bark);
			if (Corn)
			{
				// Alternating sheaths with a broad folded knee and falling tip.
				for (int32 J=0;J<10;++J)
				{
					const double U=J/9.;
					const FVector D=Radial(Phase+3.42*J);
					const FVector Side(-D.Y,D.X,.24*FMath::Sin(J+Phase));
					const FVector Base=Z*(.21+1.39*U);
					const double Reach=.58-.29*U*U;
					const FVector Knee=Base+D*(Reach*.57)+Z*(.21+.13*U);
					const FVector Half=Side*(.098-.046*U);
					const FVector Ridge=Knee+Z*.038;
					const FVector Tip=Base+D*Reach+Side*.057+Z*(.57*U-.16);
					const auto Tint=Hue*(Tone*float(.61+.69*U));
					Tri(Base,Knee-Half,Ridge,Tint);
					Tri(Base,Ridge,Knee+Half,Tint*.79f);
					Tri(Knee-Half,Tip,Ridge,Tint*1.16f);
					Tri(Ridge,Tip,Knee+Half,Tint*.95f);
				}
				for (int32 J=0;J<7;++J)
				{
					const FVector D=Radial(Phase+2.4*J);
					const FVector Side(-D.Y,D.X,0.);
					const FVector Bend=Z*1.92+D*.064;
					const auto Tint=Straw*(.77f+.08f*J);
					Tri(Z*1.76,Bend-Side*.022,Bend+Side*.022,Tint);
					Tri(Bend-Side*.022,Z*(2.11-.025*J)+D*.137,Bend+Side*.022,Tint);
				}
				return;
			}
			for (int32 J=0;J<7;++J)
			{
				const double U=J/6.;
				const FVector D=Radial(Phase+2.40*J);
				const FVector Side(-D.Y,D.X,0.);
				const FVector Base=Z*(.09+.59*U);
				const FVector Node=Base+D*(.32-.16*U)+Z*.28;
				Tri(Base-Side*.014,Base+Side*.014,Node,Bark);
				Tri(Base-Z*.017,Base+Z*.017,Node,Bark);
				// Stagger fans above and below the branch. The middle lobe
				// sits proud of two shorter, downturned side lobes.
				for (double Hand:{-1.,1.})
				{
					const FVector StemEnd=FMath::Lerp(Base,Node,Hand<0. ? .70 : 1.);
					const FVector Out=D*.146+Side*(Hand*.12)+Z*.026;
					const FVector Mid=StemEnd+Out+Z*.08;
					const FVector Edge(-Out.Y,Out.X,0.);
					const auto Leaf=Hue*(Tone*float(.74+.69*U+.12*Hand));
					for (double Wing:{-1.,1.})
					{
						const FVector Ear=StemEnd+Out*.83+Edge*(Wing*.85)-Z*.029;
						Tri(StemEnd,Ear,Mid,Leaf);
						Tri(Ear,Mid,StemEnd+Out*1.60-Z*.018,Leaf*1.15f);
					}
				}
				if ((J+Variant)%3==1 || J==6)
				{
					const FVector C=Node+Z*.047, A=C+D*.066, B=C-D*.05-Side*.052, E=C-D*.05+Side*.052;
					const auto Lint=FLinearColor(.87f,.81f,.67f);
					Tri(A,B,E,Lint*.67f);
					Tri(A,B,C+Z*.059,Lint);
					Tri(B,E,C+Z*.059,Lint*.91f);
					Tri(E,A,C+Z*.059,Lint);
				}
			}
		}
	};

	struct FPlot
	{
		TArray<FTransform> Roots[Variants];
		TArray<int32> Ends;
		FBox Extent{ForceInit};
		uint32 Digest=0;
		int32 Count=0;

		// A band stands for several drills. Keep roots inside the former
		// triangle footprint and leave the authored equipment gaps untouched.
		bool Survey(const TArray<TArray<double>>& Rows,bool Corn,bool WholeField)
		{
			double Along=0.;
			bool Selected=false;
			for (int32 I=1;I<Rows.Num();++I)
			{
				const auto& A=Rows[I-1];
				const auto& B=Rows[I];
				if (A[0]!=B[0] || A[4]!=(Corn ? 2. : 1.)) continue;
				if (I==1 || Rows[I-2][0]!=A[0])
				{
					Along=0.;
					// Select row heads on the two visible frontages, independently
					// of the row serial or the order in which the bake lists them.
					Selected=Corn ? A[1]>=-6173. && A[1]<-6089. && A[2]>6220. :
						A[1]>=-6311.5 && A[1]<-6222. && A[2]>6440.;
				}
				if (!WholeField && !Selected) continue;
				const FVector Start(A[1],A[2],0.), Delta(B[1]-A[1],B[2]-A[2],0.);
				const double Length=Delta.Size();
				Along+=Length;
				if (!WholeField && Along>32.) continue;
				if (Length<.25 || Length>5.1) return false;
				const FVector Across(-Delta.Y/Length,Delta.X/Length,0.);
				const int32 N=FMath::Max(1,FMath::RoundToInt32(Length/(Corn ? .59 : .77)));
				const int32 Drills=Corn ? 2 : 3;
				const int32 Key[]={int32(A[4]),FMath::RoundToInt32(A[1]*1000.),FMath::RoundToInt32(A[2]*1000.)};
				FRandomStream R(int32(FCrc::MemCrc32(Key,sizeof(Key))));
				for (int32 D=0;D<Drills;++D)
				for (int32 K=0;K<N;++K)
				{
					const double U=(K+R.FRandRange(.25f,.75f))/N;
					const double Shift=(D-(Drills-1)*.5)*.92+R.FRandRange(-.081f,.081f);
					FVector P=Start+Delta*U+Across*Shift;
					FireTowerData::Hit Bed;
					if (!FireTower::Data().Query(P.X,P.Y,Bed) || Bed.Role!=FireTowerData::Ground || Bed.Kind!=0)
						return false;
					P.Z=Bed.Z;
					const int32 V=R.RandRange(0,Variants-1);
					const double Yaw=R.FRandRange(-180.f,180.f);
					const double Spread=R.FRandRange(.82f,1.08f);
					const double H=R.FRandRange(.84f,1.05f)+.057*FMath::Sin(.21*P.X+.17*P.Y);
					Roots[V].Add(FTransform(FRotator(0.,Yaw,0.),P,FVector(Spread,Spread,H)));
					const double Data[]={A[4],P.X,P.Y,P.Z,Yaw,Spread,H,double(V)};
					Digest=FCrc::MemCrc32(Data,sizeof(Data),Digest);
					++Count;
				}
				Extent+=Start;
				Extent+=Start+Delta;
				Ends.Add(I);
			}
			return Count>0;
		}

		bool Render(FFlintScene& S,bool Corn,bool WholeField) const
		{
			TArray<UInstancedStaticMeshComponent*> Made;
			int32 Placed=0;
			for (int32 I=0;I<Variants;++I)
			{
				if (Roots[I].IsEmpty()) continue;
				const FName Model(*FString::Printf(TEXT("Boathouse%s%d"),Corn ? TEXT("Corn") : TEXT("Cotton"),I));
				FForm Form;
				Form.Grow(Corn,I);
				// Register the normal mesh, material and draw distances once.
				// Full fields are non-colliding annuals. Upload the remaining
				// roots in one local-space batch per variant.
				if (WholeField) S.Plant(Model,Roots[I][0],Form.Points,Form.Colors);
				else for (const auto& T:Roots[I]) S.Plant(Model,T,Form.Points,Form.Colors);
				auto* Group=S.Impl.Plants.FindRef(Model);
				if (!Group) break;
				if (WholeField && Roots[I].Num()>1)
				{
					TArray<FTransform> Batch(Roots[I].GetData()+1,Roots[I].Num()-1);
					for (auto& T:Batch) T.ScaleTranslation(100.);
					Group->AddInstances(Batch,false,false,false);
					S.Impl.Instances+=Batch.Num();
				}
				Made.Add(Group);
				Group->SetCastShadow(false);
				const UStaticMesh* Mesh=Group->GetStaticMesh();
				const auto* LOD=Mesh ? Mesh->GetRenderData() : nullptr;
				if (!LOD || LOD->LODResources.IsEmpty() || LOD->LODResources[0].Sections.IsEmpty() ||
					!Group->GetMaterial(0) || Group->GetInstanceCount()!=Roots[I].Num()) break;
				Placed+=Group->GetInstanceCount();
			}
			if (Placed==Count) return true;
			for (auto* Group:Made) Group->ClearInstances();
			return false;
		}

		// Optional local object path, in this project. +Z up, cm, bottom centre.
		// Match the nominal envelope and keep the artist's existing material/LODs.
		bool ReplaceCorn(FFlintScene& S,const FString& Path) const
		{
			FString Package,Name;
			if (!(Path.StartsWith(TEXT("/Game/")) || Path.StartsWith(TEXT("/Engine/"))) ||
				!Path.Split(TEXT("."),&Package,&Name) || Name.IsEmpty() || Package.Contains(TEXT("//")) ||
				FPaths::GetCleanFilename(Package)!=Name) return false;
			for (const TCHAR Char:Package)
				if (!(FChar::IsAlnum(Char) || Char=='/' || Char=='_' || Char=='-')) return false;
			auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_Quiet|LOAD_NoWarn);
			if (!Mesh || !Mesh->GetRenderData() || Mesh->GetRenderData()->LODResources.IsEmpty() ||
				Mesh->GetRenderData()->LODResources[0].Sections.IsEmpty() || Mesh->GetStaticMaterials().IsEmpty())
				return false;
			for (const auto& Slot:Mesh->GetStaticMaterials()) if (!Slot.MaterialInterface) return false;
			const FBox Box=Mesh->GetBoundingBox();
			const FVector Size=Box.GetSize();
			if (!Box.IsValid || Size.ContainsNaN() || Size.GetMin()<1. || Size.GetMax()>1000.) return false;
			const FVector Pivot(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z);
			const FVector Fit=FVector(105.,105.,210.)/Size;
			auto* Group=S.Impl.Part<UInstancedStaticMeshComponent>();
			Group->SetStaticMesh(Mesh);
			Group->SetCastShadow(false);
			Group->SetVisibleInRayTracing(false);
			for (const auto& Set:Roots)
			for (const FTransform& T:Set)
			{
				const FVector Scale=Fit*T.GetScale3D();
				const FVector Base=T.GetTranslation()*100.-FVector::UpVector*2.;
				Group->AddInstance(FTransform(T.GetRotation(),Base-T.GetRotation().RotateVector(Pivot*Scale),Scale));
			}
			if (Group->GetInstanceCount()!=Count) return false;
			Group->RegisterComponent();
			return Group->IsRegistered();
		}
	};

	static void Build(FFlintScene& S,const TArray<TArray<double>>& Rows,TBitArray<>& Covered)
	{
		const TCHAR* Args=FCommandLine::Get();
		if (!FParse::Param(Args,TEXT("BoathouseCropTrial"))) return;
		const bool WholeField=FParse::Param(Args,TEXT("LandingFields01"));
		FString Skin;
		auto Matches=[](const FString& File,uint32 CRC)
		{
			TArray<uint8> Bytes;
			return FFileHelper::LoadFileToArray(Bytes,*File) && Saddle::CheckInput(*FPaths::GetCleanFilename(File),FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()),CRC);
		};
		if (!Saddle::IsPilot() || !County::Showcase() || !FParse::Param(Args,TEXT("PaddlesParking")) ||
			!FParse::Param(Args,TEXT("PaddlesMargins")) || !FParse::Value(Args,TEXT("RoadSkin="),Skin) ||
			!Matches(Skin,Saddle::Expansion() ? 0x27deaaf3u : WholeField ? 0x83468379u : 0xf21f6ac6u) || !Matches(Saddle::Directory()/TEXT("FieldRows.txt"),0x8a4b20b9u) ||
			!Matches(Saddle::Directory()/TEXT("Paddles.txt"),0x37557c94u))
		{
			UE_LOG(LogTemp,Display,TEXT("BoathouseCrop active=0 fallback=expected-Yard07-and-Land12"));
			return;
		}
		Covered.Init(false,Rows.Num());
		for (bool Corn:{false,true})
		{
			const TCHAR* Label=Corn ? TEXT("POINT") : TEXT("BEND");
			FPlot Plot;
			FString Path;
			const bool Custom=Corn && FParse::Value(Args,TEXT("BoathouseCornMesh="),Path);
			const bool Grounded=Plot.Survey(Rows,Corn,WholeField);
			if (!Grounded || !(Custom ? Plot.ReplaceCorn(S,Path) : Plot.Render(S,Corn,WholeField)))
			{
				const TCHAR* Why=!Grounded ? TEXT("invalid-root") : Custom ? TEXT("unavailable-mesh") : TEXT("invalid-form");
				UE_LOG(LogTemp,Display,TEXT("BoathouseCrop %s active=0 fallback=%s retained-original"),Label,Why);
				continue;
			}
			for (int32 I:Plot.Ends) Covered[I]=true;
			UE_LOG(LogTemp,Display,TEXT("BoathouseCrop %s active=1 segments=%d plants=%d digest=%08x extent=%.2f,%.2f..%.2f,%.2f mesh=%s"),
				Label,Plot.Ends.Num(),Plot.Count,Plot.Digest,Plot.Extent.Min.X,Plot.Extent.Min.Y,
				Plot.Extent.Max.X,Plot.Extent.Max.Y,Custom ? *Path : TEXT("original"));
		}
	}
}
#endif
