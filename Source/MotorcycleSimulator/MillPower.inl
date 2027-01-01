// Merge the independently fitted extension only after the original graph passes.
// Keep underground edges in the topology, never in the overhead conductor batch.
if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
{
    TArray<FString> Branch;
    if (!FFileHelper::LoadFileToStringArray(Branch,*(FPaths::GetPath(Path)/TEXT("MillPower.txt"))) ||
        Branch.Num()!=465 || !IDs.Contains(TEXT("VL1841"))) return false;
    const bool WestBank=FParse::Param(FCommandLine::Get(),TEXT("WestBank01"));
    if (WestBank)
    {
        // Emit the extension in feed order. Six additional buried loop closures
        // live in GIS only. There is no overhead span or repeated support there.
        TArray<FString> WestRows;
        if (!FFileHelper::LoadFileToStringArray(WestRows,*(FPaths::GetPath(Path)/(FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? TEXT("Town02Power.txt") : TEXT("HRPower.txt")) : TEXT("WBPower.txt")))) ||
            WestRows.Num()!=946 || !WestRows[0].StartsWith(TEXT("ML-P081-13 "))) return false;
        Branch.Append(MoveTemp(WestRows));
    }
    TMap<FString,int32> Reached;
    Reached.Add(TEXT("VL1841"),IDs.FindChecked(TEXT("VL1841")));
    int32 Air=0,ServicesBelow=0,BoxesBelow=0,TransformersNew=0,PadMounted=0;
    for (const FString& MillEdge:Branch)
    {
        TArray<FString> W;
        if (MillEdge.ParseIntoArrayWS(W)!=11 || !Reached.Contains(W[0]) || Reached.Contains(W[1])) return false;
        const int32 Source=Reached.FindChecked(W[0]);
        FPowerNode Node;
        double Dip;
        if (!LexTryParseString(Node.Kind,*W[3]) || !LexTryParseString(Node.P.X,*W[4]) ||
            !LexTryParseString(Node.P.Y,*W[5]) || !LexTryParseString(Node.P.Z,*W[6]) ||
            !LexTryParseString(Node.H,*W[7]) || !LexTryParseString(Node.Arm.X,*W[8]) ||
            !LexTryParseString(Node.Arm.Y,*W[9]) || !LexTryParseString(Dip,*W[10]) ||
            Node.P.ContainsNaN() || Node.Arm.ContainsNaN() || !FMath::IsFinite(Dip) ||
            !FMath::IsNearlyEqual(Node.Arm.SizeSquared(),1.,.001)) return false;
        // The grounded cabinet is an authored instance with its own
        // contact proxy. No aerial conductor may terminate at this role.
        if (WestBank && (Node.Kind==7 || Node.Kind==8))
        {
            const bool Terminal=Node.Kind==8;
            if (W[2]!=(Terminal ? TEXT("service") : TEXT("duct"))) return false;
            Node.Kind=4;
            Node.Seed=Terminal ? 0x574201u : 0u;
        }
        else if (Node.Kind==6)
        {
            if (W[2]!=TEXT("duct") || Node.H>1.5) return false;
            Node.Kind=4;
            Node.Seed=0x4D4C02u;
            ++PadMounted;
            ++TransformersNew;
        }
        else if (Node.Kind==5) ++TransformersNew;
        const bool Pole=Node.Kind==0 || Node.Kind==5;
        if (!Pole && Node.Kind!=4) return false;
        if (!(Node.H>0. && Node.H<=18.)) return false;
        const int32 Index=ParsedPower.Nodes.Add(Node);
        Reached.Add(W[1],Index);
        if (W[2]==TEXT("overhead"))
        {
            if (!Pole || ParsedPower.Nodes[Source].IsMast() || Dip<=0. || Dip>5.) return false;
            ParsedPower.Spans.Add(FPowerSpan{Source,Index,Dip,false});
            ++Air;
        }
        else if (W[2]==TEXT("service")) ++ServicesBelow;
        else if (W[2]==TEXT("duct")) ++BoxesBelow;
        else return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Miltown VL1841 overhead=%d duct=%d service=%d transformer=%d"),
        Air,BoxesBelow,ServicesBelow,TransformersNew);
    UE_LOG(LogTemp,Display,TEXT("Miltown pad mounted=%d aerial transformers=%d"),PadMounted,TransformersNew-PadMounted);
    // Only the terminal pedestal is a node. Retain buried alignments
    // separately for GIS. As with other services, never draw overhead drops.
    if (FParse::Param(FCommandLine::Get(),TEXT("TerraceMilk")))
    {
        TArray<FString> Feeds;
        if (!FFileHelper::LoadFileToStringArray(Feeds,*(FPaths::GetPath(Path)/TEXT("TMFeeds.txt"))) || Feeds.Num()!=2) return false;
        for (int32 I=0;I<Feeds.Num();++I)
        {
            TArray<FString> W;
            if (Feeds[I].ParseIntoArrayWS(W)!=8 || W[0]!=(I ? TEXT("VL3773") : TEXT("ML-P075-57")) ||
                W[1]!=(I ? TEXT("T10") : TEXT("T02"))) return false;
            const auto* Source=I ? IDs.Find(W[0]) : Reached.Find(W[0]);
            if (!Source || ParsedPower.Nodes[*Source].IsMast()) return false;
            FVector P[2];
            for (int32 J=0;J<2;++J)
                for (int32 K=0;K<3;++K)
                    if (!LexTryParseString(P[J][K],*W[2+3*J+K]) || !FMath::IsFinite(P[J][K])) return false;
            if (!P[0].Equals(ParsedPower.Nodes[*Source].P,.01) || P[1].GetAbsMax()>12000.) return false;
            FPowerNode Meter;
            Meter.P=P[1]; Meter.Kind=4; Meter.H=1.; Meter.Arm=FVector::ForwardVector;
            Reached.Add(W[1],ParsedPower.Nodes.Add(Meter));
            UE_LOG(LogTemp,Display,TEXT("TM01 service %s to %s underground"),*W[0],*W[1]);
        }
    }
    if (WestBank)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Town02")))
        {
            if (PadMounted!=61 || Air!=775 || BoxesBelow!=242 || ServicesBelow!=394 || TransformersNew!=158) return false;
            UE_LOG(LogTemp,Display,TEXT("Town02 power 513 poles, 502 spans, 31 cabinets, 287 meters"));
        }
        else
        {
        if (PadMounted!=252 || Air!=652 || BoxesBelow!=365 || ServicesBelow!=394 || TransformersNew!=327) return false;
        UE_LOG(LogTemp,Display,TEXT("WestBank01 verified feed ML-P081-13 with 388 poles, 379 spans, 222 cabinets, 287 meters"));
        }
    }
    else if (PadMounted!=30 || Air!=273 || BoxesBelow!=85 || ServicesBelow!=107 || TransformersNew!=80) return false;
}
