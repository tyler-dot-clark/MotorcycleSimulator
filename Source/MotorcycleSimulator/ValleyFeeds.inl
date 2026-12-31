// ReadPower() already accepted the legacy graph, checksums and every original service.
// Reconnect only degree-one terminations, so all network backbones stay attached.
if (FParse::Param(FCommandLine::Get(),TEXT("ValleyLife")))
{
    TArray<FString> FeedRows;
    if (!FFileHelper::LoadFileToStringArray(FeedRows,*(FPaths::GetPath(Path)/TEXT("ValleyFeeds.txt"))) ||
        FeedRows.Num()!=44) return false;
    TSet<int32> DoneFeeds;
    for (const FString& RowText:FeedRows)
    {
        TArray<FString> Fields;
        if (RowText.ParseIntoArrayWS(Fields)!=8) return false;
        const int32* Pole=IDs.Find(Fields[0]);
        const int32* Mast=IDs.Find(Fields[1]);
        if (!Pole || !Mast || DoneFeeds.Contains(*Mast) || ParsedPower.Nodes[*Pole].Kind!=5) return false;
        auto& Meter=ParsedPower.Nodes[*Mast];
        if (!Meter.IsMast() || Links[*Mast].Num()!=1) return false;
        double ValleySag,CapZ;
        FVector Contact;
        if (!LexTryParseString(Contact.X,*Fields[2]) || !LexTryParseString(Contact.Y,*Fields[3]) ||
            !LexTryParseString(Contact.Z,*Fields[4]) || !LexTryParseString(Meter.H,*Fields[5]) ||
            !LexTryParseString(ValleySag,*Fields[6]) || !LexTryParseString(CapZ,*Fields[7]) ||
            Contact.ContainsNaN() || !(Meter.H>0. && Meter.H<12.) || !(ValleySag>0. && ValleySag<5.) ||
            !(CapZ>Contact.Z && CapZ<=Contact.Z+Meter.H+.001) ||
            FVector::Dist2D(Contact,Meter.P)>38. ||
            FVector::Dist2D(Contact,ParsedPower.Nodes[*Pole].P)>85.) return false;
        Meter.P=Contact;
        Meter.Kind=4;
        Meter.Seed=0x564C01u;
        Meter.Arm=FVector(0.,0.,Contact.Z+Meter.H-CapZ);
        for (auto& Tap:ParsedPower.Spans)
        {
            if (!Tap.bDrop || Tap.B!=*Mast) continue;
            Tap.A=*Pole;
            Tap.Sag=ValleySag;
            DoneFeeds.Add(*Mast);
            break;
        }
    }
    if (DoneFeeds.Num()!=FeedRows.Num()) return false;
    for (auto& Link:ParsedPower.Spans)
    {
        if (!Link.bDrop) continue;
        // Existing transformer capacity can stay available on a service extension.
        if (!ParsedPower.Nodes[Link.B].IsMast() || ParsedPower.Nodes[Link.A].IsMast()) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Valley service caps bound=%d"),DoneFeeds.Num());
}
