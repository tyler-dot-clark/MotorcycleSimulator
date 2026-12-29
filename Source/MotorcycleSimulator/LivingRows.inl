// 4.5 m of a drill group in local X. The lower canopy stays present under
// the individual plants, so detail can fade without changing the row pattern.
namespace LivingRows
{
    struct FForm
    {
        TArray<FVector> Points;
        TArray<FLinearColor> Colors;
        void Face(FVector A,FVector B,FVector C,FLinearColor Tint)
        {
            Tint.A=.32f; // solid two-sided leaf tissue
            Points.Append({A,B,C});
            Colors.Append({Tint,Tint,Tint});
        }

        void Make(int32 Kind,int32 Variant,bool Detail)
        {
            const bool Corn=Kind==1,Soy=Kind==2,Stubble=Kind==3,Hay=Kind==4;
            const int32 Drills=Hay ? 1:Corn || Soy ? 3:2;
            const double Width=Hay ? .48:Corn ? .146:Soy ? .29:Stubble ? .238:.445;
            const double Height=Hay ? .157:Corn ? 1.38:Soy ? .53:Stubble ? .06:.118;
            const FLinearColor Hues[]={{.106f,.217f,.034f},{.061f,.161f,.028f},{.245f,.134f,.066f},
                {.463f,.319f,.096f},{0.f,0.f,0.f},{.062f,.137f,.056f}};
            const auto Hue=Hues[Kind-1]*(.94f+.057f*Variant);
            const FLinearColor Straw(.62f,.449f,.141f);
            const FVector Up=FVector::UpVector;
            FRandomStream Rand(Variant*113+Kind*761);
            for (int32 Row=0;Row<Drills;++Row)
            {
                const double Y=(Row-.5*(Drills-1))*2.6/Drills;
                if (!Detail && (Corn || Soy))
                {
                    // Stagger raised leaf clusters. A solid folded strip at
                    // this height would read like a continuous hedge up close.
                    const int32 N=Corn ? 8:7;
                    for (int32 I=0;I<N;++I)
                    {
                        const double X=-2.25+4.5*(I+.28+.44*Rand.FRand())/N;
                        const FVector Root(X,Y+.12*(Rand.FRand()-.5),0.);
                        const double Phase=6.28*Rand.FRand();
                        const double Growth=.88+.24*Rand.FRand();
                        const FVector Heart=Root+Up*(Height*.65*Growth);
                        const FVector Out(FMath::Cos(Phase),FMath::Sin(Phase),0.);
                        const FVector Crest=Root+Up*(Height*Growth)+Out*.115;
                        const FVector V(-Out.Y,Out.X,0.);
                        const FVector L=Heart-Out*Width,R=Heart+Out*Width;
                        Face(Root-Up*.092,L,R,Hue*.61f);
                        Face(L,Crest,R,Hue*.83f);
                        if (Corn)
                        {
                            // Give the middle distance a broken trellis of blades
                            // rather than the same bright triangular top on each stalk.
                            Face(Heart-V*.095,Crest+V*(.22*Growth),Heart+V*.079,Hue*.92f);
                            Face(Heart+Up*.104-Out*.079,Crest-Up*.198-V*.367,Heart+Out*.11,Hue*.85f);
                            Face(Crest-Up*.28-Out*.037,Crest+V*.082+Up*.369,Crest+Out*.051,Hue*.91f);
                        }
                        else Face(Heart-V*Width,Crest+V*.14,Heart+V*Width,Hue*1.03f);
                        if(!Corn) Face(Heart-V*Width,R,Heart+V*Width,Hue*.8f);
                    }
                    continue;
                }
                if (!Detail)
                {
                    // Break windrows into loose strips with varied heights.
                    if (Hay || Stubble)
                    {
                        const int32 Pieces=Hay ? 19:11;
                        for(int32 I=0;I<Pieces;++I)
                        {
                            const double AtX=-2.25+4.5*(I+.5)/Pieces;
                            const double Shift=Rand.FRand()-.5;
                            const FVector Foot(AtX,Y+Shift*Width,-.019);
                            const FVector Tip=Foot+FVector(.17,Shift*.26,Height*(.54+.96*Rand.FRand()));
                            const auto Blade=Hue*(.49f+.44f*Rand.FRand());
                            Face(Foot-FVector(.26,.13,.017),Tip,Foot+FVector(.26,.12,0.),Blade);
                            Face(Foot+FVector(-.21,.21,.018),Tip+Up*.023,Foot+FVector(.2,-.21,.01),Blade*.76f);
                        }
                        continue;
                    }
                    // Uneven shoulders and a darker foot on both flanks.
                    // End heights agree across all variants.
                    const int32 Segments=2;
                    FVector Left=FVector::ZeroVector,Right=Left,Crest=Left;
                    for(int32 I=0;I<=Segments;++I)
                    {
                        const bool Edge=I==0 || I==Segments;
                        const double X=-2.24+4.48*I/Segments;
                        const FVector L(X,Y-Width*(Edge ? 1.:.81+.36*Rand.FRand()),-.11);
                        const FVector R(X,Y+Width*(Edge ? 1.:.84+.33*Rand.FRand()),-.11);
                        const FVector Top(X,Y+(Edge ? 0.:Width*(.54*Rand.FRand()-.27)),
                            Height*(Edge ? 1.:.76+.47*Rand.FRand()));
                        if (I)
                        {
                            Face(Left,L,Top,Hue*.72f);
                            Face(Left,Top,Crest,Hue*.96f);
                            Face(Crest,Top,R,Hue);
                            Face(Crest,R,Right,Hue*.67f);
                        }
                        else Face(L,Top,R,Hue*.72f);
                        if (I==Segments) Face(L,R,Top,Hue*.72f);
                        Left=L;
                        Right=R;
                        Crest=Top;
                    }
                    continue;
                }

                const int32 N=Corn ? 8:Soy ? 7:Hay || Stubble ? 25:5;
                for(int32 I=0;I<N;++I)
                {
                    const double X=-2.25+4.5*(I+.28+.44*Rand.FRand())/N;
                    const FVector Root(X,Y+.12*(Rand.FRand()-.5),0.);
                    const double Phase=6.28*Rand.FRand();
                    const double Growth=.88+.24*Rand.FRand();
                    const auto Green=Hue*float(Growth);
                    if(Hay || Stubble)
                    {
                        const double Offset=(Rand.FRand()-.5)*1.75;
                        const FVector P=Root+FVector(0.,Offset*Width,Height*(1.-FMath::Abs(Offset))-.034);
                        if(Stubble)
                        {
                            const FVector Tip=P+FVector(.035,.035,.17)*Growth;
                            Face(P-Up*.092,P+FVector(.046,.015,-.092),Tip,Straw*.74f);
                            Face(P-Up*.092,P+FVector(0.,-.053,-.092),Tip,Straw);
                        }
                        else
                        {
                            Face(P-FVector(.11,.085,.055),P+FVector(.08,.087,.135),P+FVector(.334,-.033,.045),Straw);
                            Face(P-FVector(.11,.085,.055),P+FVector(.334,-.033,.045),P+FVector(.142,-.15,-.046),Green);
                        }
                        continue;
                    }
                    if(Corn)
                    {
                        const FVector Head=Root+Up*(1.86*Growth);
                        for (FVector A:{FVector(.047,0.,0.),FVector(0.,.047,0.)})
                        {
                            Face(Root-A-Up*.06,Root+A-Up*.06,Head,Green*.68f);
                            Face(Head-Up*.21,Head+A,Head+Up*.18,Straw);
                        }
                    }
                    const int32 Leaves=Corn ? 8:Soy ? 7:9;
                    for(int32 J=0;J<Leaves;++J)
                    {
                        const double A=Phase+J*(Corn ? 3.48:2.4);
                        const FVector Reach(FMath::Cos(A),FMath::Sin(A),0.);
                        const FVector Cross(-Reach.Y,Reach.X,0.);
                        const double U=double(J)/Leaves;
                        const auto Leaf=Green*float(.8+.51*U);
                        if (Corn)
                        {
                            const FVector Base=Root+Up*((.26+1.57*U)*Growth);
                            const FVector K=Base+Reach*(.296-.135*U)+Up*.22;
                            const FVector V=Cross*(.109-.051*U);
                            Face(Base,K-V,K+V,Leaf*.88f);
                            Face(K-V,Base+Reach*(.55-.28*U)+Up*(.44*U-.125),K+V,Leaf);
                        }
                        else
                        {
                            // Broad paired soybean leaflets or low trailing vines.
                            const FVector P=Root+Up*((Soy ? .26+.32*U:.028+.081*U)*Growth);
                            const FVector End=P+Reach*(Soy ? .278:.51)+Up*(Soy ? .16:.077);
                            const FVector Bend=(P+End)*.5+Up*.163;
                            const FVector V=Cross*(Soy ? .132:.177);
                            Face(P,Bend-V,End,Leaf);
                            Face(P,End,Bend+V,Leaf*.91f);
                            if(!Soy && J%3==0) Face(Root-Up*.046,Bend-V,Bend+V,Leaf*.64f);
                        }
                    }
                }
            }
        }
    };

    static void Build(FFlintScene& S,const TArray<FVector4>& Rows)
    {
        if(!FApp::CanEverRender() || Rows.IsEmpty()) return;
        TArray<FTransform> Batches[6][3];
        int32 Skipped=0;
        for (const auto& Row:Rows)
        {
            const int32 Kind=int32(Row.W*.001);
            if (Kind==5) continue;
            FireTowerData::Hit Bed;
            if(Kind<1 || Kind>6 || !FireTower::Data().Query(Row.X,Row.Y,Bed) ||
                Bed.Role!=FireTowerData::Ground || Bed.Kind!=0 || Bed.NZ<.90)
            {
                ++Skipped;
                continue;
            }
            const uint32 Identity=HashCombine(GetTypeHash(Row.X),GetTypeHash(Row.Y));
            const FRotator Heading(0.,Row.W-Kind*1000.,0.);
            const FQuat Pose=FRotationMatrix::MakeFromZX(FVector(Bed.NX,Bed.NY,Bed.NZ),Heading.Vector()).ToQuat();
            const double Scale=.934+.132*double(Identity&255u)/255.;
            Batches[Kind-1][(Identity>>8)%3].Add(FTransform(Pose,FVector(Row.X,Row.Y,Bed.Z),FVector(1.,1.,Scale)));
        }

        int32 Drawn=0;
        for(int32 Kind=1;Kind<=6;++Kind)
        for(int32 V=0;V<3;++V)
        {
            const auto& Poses=Batches[Kind-1][V];
            if (Poses.IsEmpty()) continue;
            TArray<FTransform> Rest(Poses.GetData()+1,Poses.Num()-1);
            for(auto& T:Rest) T.ScaleTranslation(100.);
            for(bool Detail:{false,true})
            {
                FForm Form;
                Form.Make(Kind,V,Detail);
                const FName Name(*FString::Printf(TEXT("ValleyGrassLiving%s%dV%d"),
                    Detail ? TEXT("Detail"):TEXT("Core"),Kind,V));
                S.Plant(Name,Poses[0],Form.Points,Form.Colors);
                auto* Group=S.Impl.Plants.FindRef(Name);
                if (!Group || !Group->GetStaticMesh() || !Group->GetMaterial(0))
                {
                    UE_LOG(LogTemp,Error,TEXT("LivingRows missing %s"),*Name.ToString());
                    continue;
                }
                if(!Rest.IsEmpty()) Group->AddInstances(Rest,false,false,false);
                S.Impl.Instances+=Rest.Num();
                Group->SetCastShadow(false);
                Drawn+=Group->GetInstanceCount();
                UE_LOG(LogTemp,Display,TEXT("LivingRows mesh=%s material=%s count=%d triangles=%d endCm=%d"),
                    *Name.ToString(),*GetPathNameSafe(Group->GetMaterial(0)),Group->GetInstanceCount(),
                    Form.Points.Num()/3,Group->InstanceEndCullDistance);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("LivingRows groups=%d skipped=%d instances=%d"),Rows.Num(),Skipped,Drawn);
    }
}
