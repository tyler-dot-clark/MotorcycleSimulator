#pragma once
#if WITH_EDITOR
#include "County.h"
#include "MotorWorks.h"
#include "HAL/FileManager.h"

// Orthographic draw list recorded before mesh batching or view-dependent culling.
// Matching reader in Tools/AtlasBake.cpp. Only runs in a dedicated bake process.
struct FAtlasSurvey
{
	TUniquePtr<FArchive> Out;
	TMap<FName,float> Heights;
	bool Roads=false;
	FAtlasSurvey()
	{
		Out.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir()/TEXT("Atlas22.bin"))));
		check(Out);
		const auto& Map=FCounty::Get();
		for(int32 J=0;J<=4096;++J)
		{
			float Row[4097*2];
			for(int32 I=0;I<=4096;++I)
			{
				FVector P(I*3-6144,J*3-6144,0);
				P.Z=Map.Ground(P);
				Row[I*2]=float(P.Z);
				Row[I*2+1]=float(County::ForestCover(P));
			}
			Out->Serialize(Row,sizeof(Row));
		}
	}
	void Draw(FVector A,FVector B,FVector C,FVector D,FColor Color,uint8 Kind)
	{
		// Sub-texel paint on the private test deck. Preserve the original
		// strip endpoints for coverage sampling across multiple atlas tiles.
		if (Kind==2 && !C.Equals(D) && FVector::DistSquared(A,D)<.31*.31 &&
			FMath::Abs(A.Z-C.Z)<.001 && Works::Paved(A))
		{
			double Z=0.,Grip=0.;
			FVector Normal;
			bool bLoose=false;
			if (Works::Sample(A,Z,Normal,Grip,bLoose) && A.Z>Z && A.Z<Z+.018)
				Kind=6;
		}
		const FVector3f Points[]={FVector3f(A),FVector3f(B),FVector3f(C),FVector3f(D)};
		Out->Serialize((void*)Points,sizeof(Points));
		Color.A=Kind;
		Out->Serialize(&Color,4);
	}
	void Shape(const FTransform& T,FLinearColor Tint,bool Round)
	{
		FVector Size=T.GetScale3D();
		if(Size.GetMax()<.2 || (Size.X<.075 && Size.Y<.075)) return;
		const FVector Mid=T.GetTranslation()*.01;
		// The workshop's 47 mm standing seams would expand to six times
		// their width and alias into bright bands. Retain the patinated roof.
		if(Size.Y<.075 && Size.Z<.075 && Works::Clear(Mid,1.)) return;
		// Preserve markings narrower than a texel at the finest scale.
		const FVector X=T.GetUnitAxis(EAxis::X)*FMath::Max(.15,Size.X*.5);
		const FVector Y=T.GetUnitAxis(EAxis::Y)*FMath::Max(.15,Size.Y*.5);
		const FVector Z=T.GetUnitAxis(EAxis::Z)*Size.Z*.5;
		FColor Col=Tint.ToFColor(true);
		if(Round && FMath::Abs(Z.Z)>.2 && Size.X>.6) {Draw(Mid+Z,X,Y,{},Col,4);return;}
		auto Face=[&](FVector N,FVector U,FVector V)
		{
			if(FMath::Abs(FVector::CrossProduct(U,V).Z)<.0001) return;
			FVector P=Mid+(N.Z<0 ? -N:N);
			Draw(P-U-V,P+U-V,P+U+V,P-U+V,Col,2);
		};
		Face(Z,X,Y); Face(X,Y,Z); Face(Y,X,Z);
	}
	void Tree(FName Name,const FTransform& T,const TArray<FVector>& V)
	{
		float* Height=Heights.Find(Name);
		if(!Height) Height=&Heights.Add(Name,float(FBox(V).Max.Z));
		const double H=*Height*T.GetScale3D().Z;
		if(H>1.2) Draw(T.GetLocation(),FVector(H,0,0),{},{},FColor::White,3);
	}
};
#endif
