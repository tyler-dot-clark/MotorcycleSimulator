// Private to the streamed scene. Use the class boundary in the approved
// face table, never a distance guessed from the nearest junction centre.
#include "Vegetation04.h"
namespace Farm3E
{
	struct FSurface
	{
		UMaterialInterface* Travel=nullptr;
		UMaterialInterface* Pasture=nullptr;
		UMaterialInterface* StandFinish=nullptr;
		TArray<TPair<FVector2D,FVector2D>> Seam;
		TMap<uint32,int32> Counts;
		// No road offset exists in private courts. Index only the shared
		// exterior, so a pass from a drive onto the turning pad stays whole.
		TMap<FIntPoint,TArray<TPair<FVector2D,FVector2D>>> Rim;
		// Shared by the two draw batches at a grass/gravel boundary. UV3.x is
		// signed metres into gravel. UV3.y protects the actual class edge.
		TMap<uint32,FVector2D> Margin;
		// A sealed crossover replaces a run of loose shoulder along a road.
		// Address by mesh vertex so both draw batches agree at tile seams.
		TMap<uint32,FVector2D> PavedOpening;
		static FIntPoint Cell(FVector2D P)
		{
			return {FMath::FloorToInt32(P.X/3.),FMath::FloorToInt32(P.Y/3.)};
		}
		int32 Fields=0,Drives=0,Nodes=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		Vegetation04::FWindow LeafEdge;
#endif

		void Prepare(bool ValidSkin)
		{
			#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			Stage=0;
			const TCHAR* Args=FCommandLine::Get();
			if (!FParse::Param(Args,TEXT("FlintCountyFarm3E"))) return;
			auto Reject=[](const TCHAR* Why){UE_LOG(LogTemp,Display,TEXT("Farm3E active=0 fallback=%s"),Why);};
			const bool Extended=Saddle::Expansion();
			if (!ValidSkin || !Saddle::IsPilot() || !County::Showcase() ||
				!Saddle::HasLivingCover() || (Saddle::Expansion02() ? Saddle::Roads().Num()<15 : Saddle::Roads().Num()!=(Extended ? 15 : 13)) || !FParse::Param(Args,TEXT("PaddlesParking")))
				return Reject(TEXT("requires Yard07 showcase and accepted skin"));
			TArray<uint8> Buffer;
			auto Match=[&](const FString& Path,uint32 Crc){
				return FFileHelper::LoadFileToArray(Buffer,*Path) && Saddle::CheckInput(*FPaths::GetCleanFilename(Path),FCrc::MemCrc32(Buffer.GetData(),Buffer.Num()),Crc);
			};
			FString Skin;
			const bool Revised=FParse::Param(Args,TEXT("LandingFields01"));
			if (!FParse::Value(Args,TEXT("RoadSkin="),Skin) || !Match(Skin,Extended ? 0x27deaaf3u : Revised ? 0x83468379u : 0xf21f6ac6u))
				return Reject(TEXT("skin"));
			const struct {const TCHAR* Name; uint32 Crc;} Inputs[]={
				{TEXT("Surface.bin"),Extended ? 0x3624fd47u : 0x0dfc88ecu},{TEXT("FaceInfo.bin"),Extended ? 0x8f455be9u : Revised ? 0x3ebf673du : 0xefa458d7u},
				{TEXT("RiverDetails.txt"),0x6005d2f2u},{TEXT("Water.txt"),0x0925bef4u},{TEXT("Woods.bin"),Extended ? 0x180ca783u : 0x00ccd1e4u},
				{TEXT("Roads.txt"),Extended ? 0x8dcaa033u : 0x2e9fe1d8u},{TEXT("FarmSites.txt"),0x0b84c58bu},
				{TEXT("Cover.bin"),Extended ? 0x69f25dcdu : Revised ? 0xc5892a1fu : 0xaf82c3ffu},{TEXT("Living.bin"),Extended ? 0xec6d3214u : Revised ? 0xbb96a1c2u : 0x06d5d8b0u},
				{TEXT("FieldRows.txt"),0x8a4b20b9u},{TEXT("Paddles.txt"),0x37557c94u}};
			for (const auto& Entry:Inputs)
				if (!Match(Saddle::Directory()/Entry.Name,Entry.Crc)) return Reject(Entry.Name);

			const auto& M=FireTower::Data();
			TMap<uint64,uint32> Seen;
			auto XY=[&](uint32 Id){const auto& V=M.Vertices[Id];return FVector2D(V.X,V.Y);};
			for (int32 I=0;I<int32(M.Faces.size());++I)
			{
				const auto& Info=Saddle::FaceInfo(I);
				if (Info.Role!=5) continue;
				const auto& F=M.Faces[I];
				const uint32 Id[]={F.A,F.B,F.C};
				for (int32 J=0;J<3;++J)
				{
					const uint32 A=Id[J],B=Id[(J+1)%3];
					const uint64 Key=(uint64(FMath::Min(A,B))<<32)|FMath::Max(A,B);
					if (const auto* Previous=Seen.Find(Key))
					{
						if ((*Previous==2)!=(Info.Material==2)) Seam.Emplace(XY(A),XY(B));
					}
					else Seen.Add(Key,Info.Material);
				}
			}
			if (Saddle::Expansion02() ? Seam.Num()<11 : Seam.Num()!=(Extended ? 20 : 11)) return Reject(TEXT("contact edges"));
			// Road-owned gravel parking has the same grass boundary as
			// private drives. Keep the public road ID for traction and routing.
			const bool bDistrict=Saddle::Expansion02();
			const bool bPavedLots=Saddle::Roads01();
			// Both contour and vertex classification must agree. A sealed West
			// Bank yard has a turf edge, even if another driveway uses gravel.
			const bool bTownLawns=FParse::Param(Args,TEXT("Town02"));
			auto GravelMargin=[bDistrict,bPavedLots,bTownLawns](const Saddle::FSurfaceInfo& Info,int32 FaceIndex)
			{
				if (bPavedLots && Info.Role==6 && Info.Material==1)
					return !(bTownLawns && FaceIndex>=8605477 && FaceIndex<=10248552);
				return Info.Material==2 && (!Info.Road || Info.Road==202 ||
					(bDistrict && Info.Role==6 /* region.YARD, before mesh role conversion */));
			};
			TSet<uint64> Outside;
			TSet<uint32> Shoulder;
			const bool bRoadside=Roadside();
			const bool bOpenings=bPavedLots && FParse::Param(Args,TEXT("LivingCounty011"));
			for (int32 I=0;I<int32(M.Faces.size());++I)
			{
				const auto& Info=Saddle::FaceInfo(I);
				const auto& F=M.Faces[I];
				if (bRoadside && Info.Road && Info.Role==2 && (Info.Material==2 || Info.Material==3))
				{
					Shoulder.Add(F.A); Shoulder.Add(F.B); Shoulder.Add(F.C);
				}
				if (bOpenings && Info.Role==2 && Info.Material==1)
				{
					const auto* Road=Saddle::ByRoad(Info.Road);
					if (Road && !Road->bFourLane)
					{
						for (uint32 Id:{F.A,F.B,F.C})
						{
							const double Offset=M.Deck[Id].Offset;
							PavedOpening.Add(Id,FVector2D(Offset,Road->HalfWidth));
						}
					}
				}
				if (!GravelMargin(Info,I)) continue;
				const uint32 Id[]={F.A,F.B,F.C};
				for (int32 J=0;J<3;++J)
				{
					const uint32 A=Id[J],B=Id[(J+1)%3];
					const uint64 Key=(uint64(FMath::Min(A,B))<<32)|FMath::Max(A,B);
					if (!Outside.Remove(Key)) Outside.Add(Key);
				}
			}
			// Leave each end on the original dirt margin. Interpolation
			// rolls the lip away over the first and last survey intervals.
			for (auto& Entry:PavedOpening)
			{
				if (Shoulder.Contains(Entry.Key)) continue;
				// Give BOTH rows the same distance from the dust mask. Leaving
				// the outer row on zero parking UVs cuts off a triangle of grit.
				auto& UV=Entry.Value;
				UV.X=FMath::Clamp(UV.X,-UV.Y,UV.Y);
				UV.Y+=.66; // clear the 38 cm dust band plus chip noise
			}
			if (bOpenings)
				UE_LOG(LogTemp,Display,TEXT("Living011 sealed road to apron shared edge samples=%d"),PavedOpening.Num());
			for (uint64 Key:Outside)
			{
				const FVector2D A=XY(uint32(Key>>32)),B=XY(uint32(Key));
				const auto L=Cell(A),R=Cell(B);
				for (int32 X=FMath::Min(L.X,R.X)-1;X<=FMath::Max(L.X,R.X)+1;++X)
					for (int32 Y=FMath::Min(L.Y,R.Y)-1;Y<=FMath::Max(L.Y,R.Y)+1;++Y)
						Rim.FindOrAdd(FIntPoint(X,Y)).Emplace(A,B);
			}
			// A face-class change on a regular terrain grid has a sawtooth
			// contour. Derive a continuous visual coverage field over BOTH
			// sides of the union. Exclude the seal, concrete and their joins.
			TSet<uint32> Stone,Grass,Lip;
			for (int32 I=0;I<int32(M.Faces.size());++I)
			{
				const auto& Info=Saddle::FaceInfo(I);
				const auto& F=M.Faces[I];
				if (GravelMargin(Info,I))
				{
					Stone.Add(F.A); Stone.Add(F.B); Stone.Add(F.C);
				}
				else if (!Info.Material)
				{
					for (uint32 Id:{F.A,F.B,F.C})
					{
						if (Rim.Contains(Cell(XY(Id)))) Grass.Add(Id);
						if (bRoadside && Info.Role==3 && Shoulder.Contains(Id)) Lip.Add(Id);
					}
				}
			}
			TSet<uint32> Border;
			for (uint32 Id:Stone) if (Grass.Contains(Id)) Border.Add(Id);
			TMap<uint32,TArray<uint32>> Neighbours;
			for (const auto& F:M.Faces)
			{
				if (!Border.Contains(F.A) && !Border.Contains(F.B) && !Border.Contains(F.C)) continue;
				for (uint32 I:{F.A,F.B,F.C})
				{
					const auto Q=XY(I);
					double D=2.;
					for (uint32 J:{F.A,F.B,F.C})
					{
						if (Border.Contains(J)) D=FMath::Min(D,(XY(J)-Q).Size());
						if (I!=J && Border.Contains(I)) Neighbours.FindOrAdd(I).AddUnique(J);
					}
					const double Sign=Stone.Contains(I) ? 1.:-1.;
					const double Old=Margin.Contains(I) ? FMath::Abs(Margin[I].X):2.;
					Margin.Add(I,FVector2D(Sign*FMath::Min(D,Old),Border.Contains(I) ? 1.:0.));
				}
			}
			// Relax inside corners inward and outside corners outward. Use
			// Jacobi updates so TMap iteration order cannot affect the result.
			for (int32 Pass=0;Pass<3;++Pass)
			{
				TMap<uint32,double> Next;
				for (const auto& Pair:Neighbours)
				{
					double Sum=0.,Weight=0.;
					for (uint32 J:Pair.Value)
					{
						const double W=1./FMath::Max(.2,(XY(J)-XY(Pair.Key)).Size());
						Sum+=Margin[J].X*W;
						Weight+=W;
					}
					Next.Add(Pair.Key,FMath::Clamp(Sum/FMath::Max(Weight,1.e-6),-.32,.32));
				}
				for (const auto& Pair:Next) Margin[Pair.Key].X=Pair.Value;
			}
			if (bRoadside)
			{
				// A road shoulder is much narrower than a track. Use the actual
				// shared apron vertices as its datum. Negative UV3.y distinguishes
				// this short fade from the relaxed, positive private-track lip.
				for (uint32 Id:Lip) Margin.Add(Id,FVector2D(0.,-1.));
				for (int32 I=0;I<int32(M.Faces.size());++I)
				{
					const auto& Info=Saddle::FaceInfo(I);
					if (Info.Role!=2 && Info.Role!=3) continue;
					const auto& F=M.Faces[I];
					if (!Lip.Contains(F.A) && !Lip.Contains(F.B) && !Lip.Contains(F.C)) continue;
					for (uint32 Id:{F.A,F.B,F.C})
					{
						if (Lip.Contains(Id)) continue;
						const auto* Existing=Margin.Find(Id);
						if (Existing && Existing->Y>0.) continue;
						double D=Existing ? FMath::Abs(Existing->X) : 2.;
						for (uint32 J:{F.A,F.B,F.C})
							if (Lip.Contains(J)) D=FMath::Min(D,(XY(Id)-XY(J)).Size());
						Margin.Add(Id,FVector2D(Shoulder.Contains(Id) ? D : -D,0.));
					}
				}
				UE_LOG(LogTemp,Display,TEXT("Roadside shoulder lip vertices=%d"),Lip.Num());
			}
			int32 Mode=3;
			if (FParse::Param(Args,TEXT("CountyTest")))
			{
				FParse::Value(Args,TEXT("FarmStudy="),Mode);
			}
			auto Load=[](const TCHAR* Name){
				const FString Path=FString(TEXT("/Game/County/"))+Name;
				return FPackageName::DoesPackageExist(Path) ?
					LoadObject<UMaterialInterface>(nullptr,*(Path+TEXT(".")+Name)) : nullptr;
			};
			auto* RoadArt=Load(Mode==0 ? TEXT("M_Farm3EMissingProbe") :
				bRoadside ? TEXT("M_RoadsideLane") : TEXT("M_Farm3ELane"));
			auto* CoverArt=Load(bRoadside ? TEXT("M_RoadsideField") : TEXT("M_Farm3EField"));
			if (!RoadArt || !CoverArt) return Reject(TEXT("optional county materials"));
			Stage=FMath::Clamp(Mode,1,3);
			Travel=RoadArt;
			if (Stage>=2) Pasture=CoverArt;
			// Select the private set as a unit, after the Roadside mesh and class
			// checks above. Never change which faces get a parking or travel UV.
			if (bRoadside && Stage==3 && FParse::Param(Args,TEXT("Materials01")))
			{
				auto Finish=[](const TCHAR* Name) {
					const FString Path=FString(TEXT("/Game/ArtLab/Materials01/"))+Name;
					return FPackageName::DoesPackageExist(Path) ?
						LoadObject<UMaterialInterface>(nullptr,*(Path+TEXT(".")+Name)) : nullptr;
				};
				auto* Lane=Finish(TEXT("M_Lane"));
				if (Saddle::Expansion02())
				{
					if (auto* Aggregate=Finish(TEXT("M_LaneAggregate"))) Lane=Aggregate;
					else UE_LOG(LogTemp,Warning,TEXT("Expansion aggregate unavailable, retaining Materials 01"));
				}
				if (Saddle::Expansion02() && FParse::Param(Args,TEXT("Miltown")))
				{
					if (auto* Court=Finish(TEXT("M_LaneCourt"))) Lane=Court;
					else UE_LOG(LogTemp,Warning,TEXT("Miltown court material unavailable"));
				}
				auto* Field=Finish(TEXT("M_Field"));
				auto* Strip=Finish(TEXT("M_Strip"));
				if (Lane && Field && Strip)
				{
					Travel=Lane;
					Pasture=Field;
					if (FParse::Param(Args,TEXT("Graphics01")))
					{
						if (auto* Meadow=Finish(TEXT("M_FieldDistance"))) Pasture=Meadow;
						else UE_LOG(LogTemp,Warning,TEXT("G01 distance pasture unavailable, using Materials 01"));
					}
					StandFinish=Strip;
					UE_LOG(LogTemp,Display,TEXT("Materials01 active=1 lane=%s field=%s parking=%s"),
						*Lane->GetPathName(),*Pasture->GetPathName(),*Strip->GetPathName());
				}
				else UE_LOG(LogTemp,Warning,TEXT("Materials01 active=0 incomplete private set, retaining Roadside"));
			}
			if (Vegetation04::Enabled()) LeafEdge.Bind(FireTower::Data(),false);
			#endif
		}

		void Dress(FProcMeshVertex& V,const FVector& P,const Saddle::FSurfaceInfo& Info,uint32 Id,bool Sealed) const
		{
			V.UV3=Margin.FindRef(Id);
			if (!Info.Material)
			{
				const uint8 Use=Saddle::Cover(Id);
				V.UV2=FVector2D(Use==5 ? 1. : 0.,Use);
                if (ValleyLand::Enabled())
                {
                    // Preserve the turf below working land without legacy hay-cut
                    // or distance-swath masks. Only M_Bed owns the crop finish.
                    const uint8 FarmUse=Saddle::LivingUse(P.X,P.Y);
                    const uint8 ParcelUse=ValleyLand::Use(P.X,P.Y);
                    if ((Use>=3 && Use<=5) || (FarmUse>=1 && FarmUse<=6) || ParcelUse==2 || ParcelUse==3)
                        V.UV2=FVector2D(0.,3.);
                }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
				// UV1 controls #07 in the existing Roadside field blend. Limit
				// leaf patches to unmanaged ground, leaving road UVs untouched.
				if (LeafEdge.bValid && Use<=2)
				{
					const double W=LeafEdge.Weight(P.X,P.Y);
					if (W>0.)
					{
						const double Shade=.51+.26*FMath::Sin(.43*P.X-.17*P.Y)+.23*FMath::Cos(.39*P.Y+.08*P.X);
						V.UV1.X=FMath::Max(V.UV1.X,.57*W*Shade);
					}
				}
#endif
				return;
			}
			if (Info.Material>4) return;
			double Distance=4.;
			if (Info.Role==5)
			{
				const FVector2D Q(P.X,P.Y);
				for (const auto& E:Seam)
				{
					const auto D=E.Value-E.Key;
					const double U=FMath::Clamp(FVector2D::DotProduct(Q-E.Key,D)/D.SizeSquared(),0.,1.);
					Distance=FMath::Min(Distance,(Q-E.Key-D*U).Size());
				}
			}
			if (const auto* Road=Saddle::ByRoad(Info.Road))
			{
				const auto& M=FireTower::Data();
				const double Offset=M.Deck[Id].Offset;
				const double Station=M.Stations[Id]-Road->Begin;
				const double Width=Station>=-.01 && Station<=Road->Length+.01 ? Road->HalfWidth : 0.;
				V.UV1=FVector2D(Offset,Width);
			}
			V.UV2=FVector2D(Sealed ? Distance : -Distance,Info.Material==3 ? 1. : 0.);
			if (Info.Material==2 && !Info.Road && !Info.Junction)
			{
				const FVector2D Q(P.X,P.Y);
				double Depth=3.;
				if (const auto* Nearby=Rim.Find(Cell(Q)))
					for (const auto& E:*Nearby)
					{
						const auto D=E.Value-E.Key;
						const double U=FMath::Clamp(FVector2D::DotProduct(Q-E.Key,D)/FMath::Max(1.e-9,D.SizeSquared()),0.,1.);
						Depth=FMath::Min(Depth,(Q-E.Key-U*D).Size());
					}
				V.UV1=FVector2D(Depth,-1.);
			}
		}

		void Report() const
		{
			if (!Travel) return;
			for (const auto& R:Saddle::Roads())
				UE_LOG(LogTemp,Display,TEXT("Farm3E road=%u owner=%s laneFaces=%d metres=%.4f"),
					R.Road,*R.SegmentKey,Counts.FindRef(R.Road),R.Length);
			UE_LOG(LogTemp,Display,TEXT("Farm3E active=1 roads=%d sites=21 stage=%d seams=%d junctionFaces=%d privateFaces=%d groundFaces=%d"),
				Counts.Num(),Stage,Seam.Num(),Nodes,Drives,Fields);
		}
	};
}
