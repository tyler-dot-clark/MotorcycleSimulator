// Only compiled for the opt-in Development Editor comparison. Pin the
// verified QT fixture just like M1, including every independently read cell.
namespace FireTower
{
    struct FCellFile { const TCHAR* File; int32 Bytes; const TCHAR* Digest; };
    static constexpr FCellFile Files[]={
        {TEXT("NW.cell"),5709772,TEXT("DA236F4A69D892B251F13709BEAF9FB4A66A00E4")},
        {TEXT("NE.cell"),836892,TEXT("9E6E7F37E2845E200AA813BA11B740C0DC8FE677")},
        {TEXT("SW.cell"),7212524,TEXT("DC1E9D0150B5BA9BEF346A70C951882113D8BE26")},
        {TEXT("SE.cell"),4571436,TEXT("ADF3C9DD6E4FD1321017FBD625BD8F4AB9B3B211")}
    };

    bool ReadCell(const FString& Directory,int32 Id,FireTowerData::Mesh& Cell)
    {
        TArray<uint8> Bytes;
        if (M5()) return ReadJoined(Directory,Id,Bytes) &&
            FireTowerData::Resident::Piece({Bytes.GetData(),SIZE_T(Bytes.Num())},Cell,Id,true);
        const auto& File=Files[Id];
        const FString Path=Directory/File.File;
        return IFileManager::Get().FileSize(*Path)==File.Bytes &&
            FFileHelper::LoadFileToArray(Bytes,*Path) && Bytes.Num()==File.Bytes &&
            FSHA1::HashBuffer(Bytes.GetData(),File.Bytes).ToString().Equals(File.Digest,ESearchCase::IgnoreCase) &&
            FireTowerData::Resident::Piece({Bytes.GetData(),SIZE_T(Bytes.Num())},Cell,Id);
    }

    static bool LoadResident(const FString& Directory, FireTowerData::Mesh& Result, TArray<double>& Mask)
    {
        using namespace FireTowerData;
        TArray<uint8> Bytes;
        auto Read=[&](const TCHAR* Name,int32 Size,const TCHAR* Digest)
        {
            const FString Path=Directory/Name;
            if (IFileManager::Get().FileSize(*Path)!=Size || !FFileHelper::LoadFileToArray(Bytes,*Path) ||
                Bytes.Num()!=Size || !FSHA1::HashBuffer(Bytes.GetData(),Size).ToString().Equals(Digest,ESearchCase::IgnoreCase))
            {
                UE_LOG(LogTemp,Error,TEXT("FireTowerM2 rejected %s missing or changed. Rebuild with Tools/VerifyFireTowerM2.ps1"),*Path);
                return false;
            }
            return true;
        };
        Mesh Local;
        std::vector<double> Planting;
        if (!M5() && !Read(TEXT("manifest.json"),2531,TEXT("8B5AEF3A803949D80A61AD3AA55674A7EF0C6E7B"))) return false;
        if (!Read(TEXT("QT.route"),2826584,TEXT("4E264F487E094CA701D7A75FC48DBA656033695C")) ||
            !Resident::Route({Bytes.GetData(),SIZE_T(Bytes.Num())},Local,Planting)) return false;
        Local.Tiles.resize(4);
        for (uint32 Id=0;Id<4;++Id)
        {
            const auto& File=Files[Id];
            auto& T=Local.Tiles[Id];
            if (!ReadCell(Directory,Id,T)) return false;
            // Exercise the same dispatch used by both tires against a child face.
            const auto& F=T.Faces.front();
            const auto& A=T.Vertices[F.A]; const auto& B=T.Vertices[F.B]; const auto& C=T.Vertices[F.C];
            const double X=(A.X+B.X+C.X)/3.,Y=(A.Y+B.Y+C.Y)/3.;
            Hit H;
            if (Owner(X,Y)!=Id || !Local.Query(X,Y,H) || H.FaceIndex!=T.Parents.front()) return false;
            UE_LOG(LogTemp,Display,TEXT("FireTowerM2 tile=%s vertices=%d faces=%d queryParent=%u"),
                File.File,int32(T.Vertices.size()),int32(T.Faces.size()),H.FaceIndex);
        }
        Mask.Append(Planting.data(),int32(Planting.size()));
        Result=std::move(Local);
        UE_LOG(LogTemp,Display,TEXT("FireTower%s resident QTCELL%s stations=%d rootFaces=%d from %s"),
            M5()?TEXT("M5"):TEXT("M2"),M5()?TEXT("05"):TEXT("02"),
            int32(Result.Samples.size()),int32(Result.Faces.size()),*Directory);
        return true;
    }
}
