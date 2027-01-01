#include "Saddle.h"
#include "ExpansionBridge.h"
#include "County.h"
#include "FireTower.h"
#include "FireTowerMesh.h"
#include "Misc/FileHelper.h"
#include "Async/Async.h"
#include "Misc/CoreDelegates.h"

namespace FireTowerData
{
	struct SaddleImport
	{
		static void ClearIndex(Mesh& Data)
        {
            Data.Starts={}; Data.Ids={};
            Data.Starts.shrink_to_fit(); Data.Ids.shrink_to_fit();
        }
        static bool Index(Mesh& Data) { return Data.Build(); }
        static bool IndexPlacement(Mesh& Data)
        {
            // The complete district plus its terrain horizon exceeds four
            // million 6 m cells. Coarsen only this temporary lookup. Every
            // face is still indexed and all contact leaves use 6 m cells.
            if (FParse::Param(FCommandLine::Get(),TEXT("Expansion03")))
            {
                // West Bank spans 19.9 x 19.6 km. Its temporary 10 m bins
                // fit the four-million-cell limit without dropping any faces.
                Data.Cell=FParse::Param(FCommandLine::Get(),TEXT("WestBank01")) ? 10. : 8.;
            }
            return Data.Build();
        }
	};
}

namespace Saddle
{
	static double First=0.,Last=0.,Entry=0.,Return=0.;
	static double West=0.,North=0.,Size=1.;
	static int32 Rows=1,Columns=1;
	static bool Survey=false;
	bool SurveyActive() { return Survey; }
	void EndSurvey() { Survey=false; }
	static FString RoadId, RoadName;
	const FString& Id() { return RoadId; }
	const FString& Name() { return RoadName; }
	double MinStation() { return First; }
	double MaxStation() { return Last; }

	const FString& Directory()
	{
		static const FString Path=[]{
			FString Result;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			FParse::Value(FCommandLine::Get(),TEXT("SaddleGap="),Result);
#endif
			return Result;
		}();
		return Path;
	}

	bool Enabled() { return !Directory().IsEmpty(); }

	// Rendering experiments never remove instances, contacts or receiving geometry.
	bool OmitCaster(const TCHAR* Category)
	{
		static const FString Omit=[]{
			FString Name;
			if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
				FParse::Value(FCommandLine::Get(),TEXT("SaddleOmit="),Name);
			return Name;
		}();
		return Omit==Category;
	}

	int32 Layer()
	{
		static const int32 Value=[]{
			int32 Level=4;
			FParse::Value(FCommandLine::Get(),TEXT("SaddleLayer="),Level);
			return FMath::Clamp(Level,0,4);
		}();
		return Value;
	}

	double StartStation(int32 Direction)
	{
		double S=Direction>0 || IsNetwork() ? Entry : Return;
		FParse::Value(FCommandLine::Get(),TEXT("SaddleStart="),S);
		return S;
	}

	// Map C's kilometre index, half open on shared edges.
	int32 Cell(FVector P)
	{
		const int32 Row=FMath::Clamp(FMath::FloorToInt((P.Y+North)/Size),0,Rows-1);
		const int32 Col=FMath::Clamp(FMath::FloorToInt((P.X-West)/Size),0,Columns-1);
		return 100*Row+Col;
	}

#include "MapCIndex.inl"
    namespace Access17
    {
        static TArray<FAccessFace> Faces;
        static TMap<uint32,FIntPoint> Ranges;
        static TMap<FIntPoint,FVector2f> Trees;
        static FIntPoint Key(float X,float Y){return {FMath::RoundToInt(X*100.f),FMath::RoundToInt(Y*100.f)};}
        static bool Load()
        {
            Faces.Reset();Ranges.Reset();Trees.Reset();
            if (!FParse::Param(FCommandLine::Get(),TEXT("Access17"))) return true;
            TArray<uint8> B;
            static_assert(sizeof(FAccessFace)==80);
            if (!FFileHelper::LoadFileToArray(B,*(Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town03")) ? TEXT("Town03/Mesh.bin") : TEXT("Town02/Mesh.bin")) : TEXT("HR/Access.bin")))) ||
                B.Num()<80 || B.Num()>48000000 || B.Num()%80) return false;
            Faces.SetNumUninitialized(B.Num()/80);
            FMemory::Memcpy(Faces.GetData(),B.GetData(),B.Num());
            for (int32 J=0;J<Faces.Num();++J)
            {
                const auto& F=Faces[J];
                if (F.Parent>=10249017 || (J && Faces[J-1].Parent>F.Parent) || F.Code>13) return false;
                if (!J || Faces[J-1].Parent!=F.Parent) Ranges.Add(F.Parent,FIntPoint(J,J+1));
                else Ranges.FindChecked(F.Parent).Y=J+1;
            }
            if (!FFileHelper::LoadFileToArray(B,*(Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? TEXT("Town02/Trees.bin") : TEXT("HR/AccessTrees.bin")))) || B.Num()%16) return false;
            for(int32 J=0;J<B.Num();J+=16)
            {
                float Q[4]; FMemory::Memcpy(Q,B.GetData()+J,16);
                Trees.Add(Key(Q[0],Q[1]),FVector2f(Q[2],Q[3]));
            }
            UE_LOG(LogTemp,Display,TEXT("Access17 faces=%d receivers=%d stems=%d"),Faces.Num(),Ranges.Num(),Trees.Num());
            return true;
        }
    }
    const TArray<FAccessFace>& AccessFaces(){return Access17::Faces;}
    bool AdjustAccessTree(float& X,float& Y)
    {
        if (Access17::Trees.Num())
            if (auto* Q=Access17::Trees.Find(Access17::Key(X,Y)))
            {
                if (Q->X==0.f && Q->Y==0.f) return false;
                X=Q->X;Y=Q->Y;
            }
        return true;
    }
    uint32 AccessAt(uint32 Parent,double X,double Y,double& Z,double& NX,double& NY,double& NZ)
    {
        if (Access17::Ranges.Num())
        if (const auto* R=Access17::Ranges.Find(Parent))
            for (int32 J=R->X;J<R->Y;++J)
            {
                const auto& F=Access17::Faces[J];
                // A subdivided public receiver keeps the exact original road identity,
                // surface and normal. Its marking is a finish only.
                if (F.Code==12 && FParse::Param(FCommandLine::Get(),TEXT("Town03"))) continue;
                const auto& A=F.V[0];
                const FVector B=F.V[1]-A,C=F.V[2]-A;
                const double D=B.X*C.Y-B.Y*C.X;
                const double U=(X-A.X)*C.Y-(Y-A.Y)*C.X;
                const double V=B.X*(Y-A.Y)-B.Y*(X-A.X);
                if (D<1.e-9 || U<-1.e-10 || V<-1.e-10 || U+V>D+1.e-10) continue;
                if (F.Code&8)
                {
                    const FVector N=FVector::CrossProduct(B,C).GetSafeNormal(1.e-20);
                    if (N.Z>.5) {Z=A.Z+(U*B.Z+V*C.Z)/D;NX=N.X;NY=N.Y;NZ=N.Z;}
                }
                // Code 8 explicitly restores turf on a retired lot. Zero means no contact edit.
                return (F.Code&7) ? F.Code&7 : (F.Code==8 && FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? 8u : 0u);
            }
        return 0;
    }


	bool Load(FireTowerData::Mesh& Data)
	{
		using namespace FireTowerData;
		static_assert(sizeof(Sample)==48 && sizeof(Vertex)==24 && sizeof(Face)==16 && PLATFORM_LITTLE_ENDIAN);
		Survey=FParse::Param(FCommandLine::Get(),TEXT("SaddleCheck"));
		TArray<FString> Route,Bounds,Grid;
		FString Limits,Layout;
		if (!FFileHelper::LoadFileToStringArray(Route,*(Directory()/TEXT("Route.txt"))) || Route.Num()!=2 ||
			!FFileHelper::LoadFileToString(Limits,*(Directory()/TEXT("Limits.txt"))) || Limits.ParseIntoArrayWS(Bounds)!=4 ||
			!FFileHelper::LoadFileToString(Layout,*(Directory()/TEXT("Grid.txt"))) || Layout.ParseIntoArrayWS(Grid)!=5)
			return false;
		West=FCString::Atod(*Grid[0]); North=FCString::Atod(*Grid[1]);
		Columns=FCString::Atoi(*Grid[2]); Rows=FCString::Atoi(*Grid[3]); Size=FCString::Atod(*Grid[4]);
		Entry=FCString::Atod(*Bounds[2]); Return=FCString::Atod(*Bounds[3]);
		if (Rows<1 || Rows>100 || Columns<1 || Columns>100 || !(Size>0.)) return false;
		RoadId=Route[0]; RoadName=Route[1];
		First=FCString::Atod(*Bounds[0]); Last=FCString::Atod(*Bounds[1]);
		TArray<uint8> Surface,Address;
		if (!FFileHelper::LoadFileToArray(Surface,*(Directory()/TEXT("Surface.bin"))) || Surface.Num()<20 ||
			FMemory::Memcmp(Surface.GetData(),"SADDLE01",8)!=0 ||
			!FFileHelper::LoadFileToArray(Address,*(Directory()/TEXT("Address.bin")))) return false;
		uint32 N[3];
		FMemory::Memcpy(N,Surface.GetData()+8,sizeof(N));
		if (N[0]<2 || !N[1] || !N[2] || 20ull+48ull*N[0]+24ull*N[1]+16ull*N[2]!=uint64(Surface.Num()) ||
			uint64(Address.Num())!=16ull*N[1]) return false;
		const uint8* Bytes=Surface.GetData()+20;
		auto Read=[&](auto& Items,uint32 Count)
		{
			Items.resize(Count);
			const size_t ByteCount=Count*sizeof(Items.front());
			FMemory::Memcpy(Items.data(),Bytes,ByteCount);
			Bytes+=ByteCount;
		};
		Read(Data.Samples,N[0]); Read(Data.Vertices,N[1]); Read(Data.Faces,N[2]);
		if (!(First>=0. && First<=Entry && Entry<Return && Return<=Last && Last>First+4. && Last<=Data.Samples.back().S+.001)) return false;
		Data.Stations.resize(N[1]); Data.Deck.resize(N[1]);
		for (uint32 I=0;I<N[1];++I)
		{
			double A[2];
			FMemory::Memcpy(A,Address.GetData()+16*I,16);
			const auto& V=Data.Vertices[I];
			if (!(FMath::Abs(V.X)<20000. && FMath::Abs(V.Y)<20000. && FMath::Abs(V.Z)<5000.) ||
				!FMath::IsFinite(A[0]) || !FMath::IsFinite(A[1])) return false;
			Data.Stations[I]=A[0];
			Data.Deck[I]={0,0,A[1]};
		}
		Data.Tags.reserve(N[2]);
		Pilot=RoadId==TEXT("MapC02");
		HymnalRegion=RoadId==TEXT("MapC03");
		Network=HymnalRegion || Pilot || RoadId==TEXT("MapC01");
		if (Network && !ReadNetwork(Data)) return false;
        District::OriginalKinds.Reset();
        if (!Access17::Load()) return false;
        if (Network && FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")))
        {
            // A delta only has meaning against its exact parent topology.
            TArray<uint8> Change;
            const bool Extend=FParse::Param(FCommandLine::Get(),TEXT("ScaleHouse01"));
            if (Data.Faces.size()!=10249017 || Data.Vertices.size()!=5149449 ||
                !FFileHelper::LoadFileToArray(Change,*(Directory()/(Extend ? TEXT("HR/ScaleContact.bin") : TEXT("HR/Contact.bin")))) ||
                Change.Num()<8 || Change.Num()%8!=0) return false;
            uint32 Prior=0;
            int32 Retired=0,Service=0,Gravel=0;
            for (int32 K=0; K<Change.Num(); K+=8)
            {
                uint32 Pair[2];
                FMemory::Memcpy(Pair,Change.GetData()+K,8);
                const uint32 I=Pair[0];
                if (I<=Prior || I>=Data.Faces.size() || Pair[1]>(Extend ? 2u : 1u)) return false;
                Prior=I;
                // Preserve both ends of the contact change for streamed page validation.
                District::OriginalKinds.Add(I,Pair[1] ? (Pair[1]<<8) : 1u);
                auto& Info=Surfaces[I];
                if (Info.Road || Info.Junction || (Info.Role!=0 && Info.Role!=6)) return false;
                if (!Pair[1])
                {
                    if (Info.Role!=6 || Info.Material!=1) return false;
                    Info={0,0,0,0}; Data.Faces[I].Kind=0; ++Retired;
                }
                else
                {
                    if (Info.Role!=0 || Info.Material!=0) return false;
                    Info={0,0,Pair[1],6}; Data.Faces[I].Kind=2;
                    if (Pair[1]==2) ++Gravel;
                    else ++Service;
                }
            }
            if (Extend && Gravel!=5) return false;
            UE_LOG(LogTemp,Display,TEXT("Scale House private gravel extensions=%d"),Gravel);
            UE_LOG(LogTemp,Display,TEXT("Hemingway turf faces=%d service=%d"),Retired,Service);
        }
		for (auto& F:Data.Faces)
		{
			if (F.A>=N[1] || F.B>=N[1] || F.C>=N[1] || F.Kind>4) return false;
			const auto& A=Data.Vertices[F.A]; const auto& B=Data.Vertices[F.B]; const auto& C=Data.Vertices[F.C];
			if (!((B.X-A.X)*(C.Y-A.Y)>(B.Y-A.Y)*(C.X-A.X))) return false;
			if (Network)
			{
				if (!TagNetworkFace(Data,F)) return false;
				continue;
			}
			// Road identity is the active edge. A gravel lane has full travel and
			// recovery rights, while its earthen shoulder is off-road contact.
			const bool Travel=F.Kind==1;
			Data.Tags.push_back({uint8(Travel ? WO : NoRoad),uint8(F.Kind==4 ? uint32(Bank):F.Kind),uint8(Travel),0});
			F.Kind=Travel ? 2 : (F.Kind==4 ? 3 : 0);
		}
		UE_LOG(LogTemp,Display,TEXT("Saddle %s %.2f..%.2f m axis=%u vertices=%u faces=%u layer=%d"),
			*RoadId,First,Last,N[0],N[1],N[2],Layer());
		if (Expansion02() && (!Network || !ExpansionBridge::Load(Data))) return false;
		return Network ? IndexNetwork(Data) : SaddleImport::Index(Data);
	}
}
