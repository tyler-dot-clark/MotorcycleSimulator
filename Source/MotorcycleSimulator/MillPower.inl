// Merge the independently fitted extension only after the original graph passes.
// Keep underground edges in the topology, never in the overhead conductor batch.
if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
{
    TArray<FString> Branch;
    if (!FFileHelper::LoadFileToStringArray(Branch,*(FPaths::GetPath(Path)/TEXT("MillPower.txt"))) ||
        Branch.Num()!=465 || !IDs.Contains(TEXT("VL1841"))) return false;
    TMap<FString,int32> Reached;
    Reached.Add(TEXT("VL1841"),IDs.FindChecked(TEXT("VL1841")));
    int32 Air=0,ServicesBelow=0,BoxesBelow=0,TransformersNew=0;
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
        if (Node.Kind==5) ++TransformersNew;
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
    if (Air!=273 || BoxesBelow!=85 || ServicesBelow!=107 || TransformersNew!=80) return false;
}
