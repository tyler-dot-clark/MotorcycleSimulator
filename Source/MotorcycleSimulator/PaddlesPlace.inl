// Gate this optional kit on its own manifest. The measured sites own the ground
// and placement. A finish or a mesh can change without moving a functional core.
static UTexture2D* PaddlesPaint(const FString& File)
{
	TArray64<uint8> PNG, Pixels;
	auto Decoder=FModuleManager::LoadModuleChecked<IImageWrapperModule>("ImageWrapper").CreateImageWrapper(EImageFormat::PNG);
	if (!FFileHelper::LoadFileToArray(PNG,*File) || !Decoder || !Decoder->SetCompressed(PNG.GetData(),PNG.Num())
		|| Decoder->GetWidth()>4096 || Decoder->GetHeight()>4096 || !Decoder->GetRaw(ERGBFormat::BGRA,8,Pixels)) return nullptr;
	int32 W=Decoder->GetWidth(),H=Decoder->GetHeight();
	auto* T=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
	if (!T) return nullptr;
	// Runtime PNGs normally have just one mip. Filter painted lettering down
	// before upload to avoid strobing strokes through the approach.
	while (W>1 && H>1)
	{
		for (int32 Y=0;Y<H/2;++Y)
			for (int32 X=0;X<W/2;++X)
				for (int32 K=0;K<4;++K)
				{
					const auto* A=&Pixels[8*(Y*W+X)+K];
					Pixels[4*(Y*(W/2)+X)+K]=(A[0]+A[4]+A[W*4]+A[W*4+4]+2)/4;
				}
		W/=2; H/=2;
		auto* Level=new FTexture2DMipMap(W,H,1);
		T->GetPlatformData()->Mips.Add(Level);
		Level->BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Level->BulkData.Realloc(W*H*4),Pixels.GetData(),W*H*4);
		Level->BulkData.Unlock();
	}
	T->SRGB=true;
	T->NeverStream=true;
	T->AddressX=T->AddressY=TA_Clamp;
	T->Filter=TF_Trilinear;
	T->UpdateResource();
	return T;
}

static void PaddlesSign(const FSite& B,int32 Id,double X,double Y,double Z,double W,double H)
{
	if (!FApp::CanEverRender()) return;
	const FString Key=Id ? FString::Printf(TEXT("PB%02d"),Id) : TEXT("CL01");
	auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_PaintedBoard.M_PaintedBoard"));
	auto* Artwork=Paint ? PaddlesPaint(Saddle::Directory()/TEXT("Signs")/(Key+TEXT(".png"))) : nullptr;
	if (!Artwork)
	{
		static const TCHAR* const Copy[]={TEXT("CANOE LANDING"),TEXT("PADDLES & BAIT"),TEXT("PADDLES & BAIT"),
			TEXT("CANOE LANDING"),TEXT("RENTALS"),TEXT("OPEN"),TEXT("CLOSED"),TEXT("07"),TEXT("RETURNS")};
		UE_LOG(LogTemp,Warning,TEXT("Missing outfitter artwork %s"),*Key);
		B.Letter(X-.009,Y,Z,FMath::Min(H*.68,W/10.),Copy[Id],Cream);
		return;
	}
	auto* Finish=UMaterialInstanceDynamic::Create(Paint,&B.S.Owner());
	Finish->SetTextureParameterValue(TEXT("Lettering"),Artwork);
	const float Return=Id==2 || Id==3 ? .17f:.067f;
	CountyClock::Window(*Finish,TEXT("SkyBounce"),FLinearColor(Return,Return,Return),
		FLinearColor(.015f,.013f,.01f),.01f);
	FProcMeshSection Face;
	for (const FVector2D UV:{FVector2D(0.,0.),FVector2D(1.,0.),FVector2D(1.,1.),FVector2D(0.,1.)})
	{
		auto& V=Face.ProcVertexBuffer.AddDefaulted_GetRef();
		V.Position=B.At(X,Y+(UV.X-.5)*W,Z+(.5-UV.Y)*H)*100.;
		V.Tangent=FProcMeshTangent(B.R,true);
		V.Normal=-B.T;
		V.UV0=UV;
		V.Color=FColor::White;
		Face.SectionLocalBox+=V.Position;
	}
	Face.ProcIndexBuffer.Append({0,2,1,0,3,2});
	auto* Part=B.S.Impl.Part<UProceduralMeshComponent>();
	Part->SetCastShadow(false);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetMaterial(0,Finish);
	Part->SetProcMeshSection(0,Face);
	Part->RegisterComponent();
}

static void PaddlesLamp(const FSite& B,double X,double Y,double Z,double Strength)
{
	if (!FApp::CanEverRender()) return;
	const FLinearColor Amber(1.f,.59f,.277f);
	const auto Lens=B.At(X,Y,Z);
	CountyFixtures::FCircuit Bulb(B.S,Amber*float(4.5*Strength),-.45f,Cream);
	Bulb.Panel(Lens,{.125,.128,.034},B.T.Rotation().Yaw);
	// Aim back into the porch so the green door and the last vest catch light.
	CountyFixtures::Pool(B.S,Lens,B.At(-.13,Y,.63),Amber,3.24f*Strength,5.5f,31.f,69.f,-.45f,115.f);
}

struct FPaddlesAnchor { FVector P,T,R; double W,H; };
struct FPaddlesFrame
{
	const FSite& B;
	const TMap<FString,FPaddlesAnchor>& Rows;
	FVector Pin(const TCHAR* Key) const
	{
		const FVector D=Rows.FindChecked(Key).P-B.P;
		return {D.Dot(B.T),D.Dot(B.R),D.Z};
	}
};

#include "PaddlesShop.inl"

static void PaddlesBoard(const FSite& B,int32 Graphic,double W,double H)
{
	constexpr auto Wood=ECountyLayer::Wood;
	const double Mid=Graphic==3 ? 1.54 : 1.32;
	B.Box(0.,0.,Mid,{.16,W+.08,H+.08},Pine,Wood,true);
	for (double Side:{-1.,1.})
	{
		B.Box(0.,Side*(W*.5+.105),.92,{.138,.14,2.42},Pine,Wood,true);
		B.Box(0.,Side*(W*.5+.105),2.14,{.18,.18,.055},Fir,ECountyLayer::Metal);
		B.Box(0.,0.,Mid+Side*(H*.5+.035),{.205,W+.11,.065},Fir,Wood);
		for (double D:{-.31,.31})
			B.S.Rod(B.At(-.102,Side*(W*.5+.105),Mid+D),B.At(.102,Side*(W*.5+.105),Mid+D),.019,Zinc);
	}
	PaddlesSign(B,Graphic,-.087,0.,Mid,W,H);
	if (Graphic==2) PaddlesSign({B.S,B.P,-B.T,-B.R},Graphic,-.087,0.,Mid,W,H);
}

// Twin open-sided liveries, with timber knees and individual sloping tin sheets.
static void PaddlesBarn(const FSite& B,int32 Run)
{
	constexpr auto Wood=ECountyLayer::Wood;
	TGuardValue<ECountyLayer> Paint(B.S.Layer,Wood);
	auto Beam=[&](double X,double Y,double Z,double U,double V,double L,double W,double H,FLinearColor C)
	{
		B.S.Beam(B.At(X,Y,Z),B.At(U,V,L),W,H,C);
	};
	for (double Side:{-1.,1.})
	{
		B.Box(0.,Side*1.94,2.48,{14.95,.15,.23},Pine,Wood);
		for (double X:{-7.,-4.,-1.,2.,5.,7.})
		{
			B.Box(X,Side*1.94,1.02,{.176,.176,2.76},Pine,Wood,true);
			B.Box(X,Side*1.94,.04,{.255,.255,.41},Slate,ECountyLayer::Concrete);
			Beam(X,Side*1.94,1.87,X,Side*1.34,2.43,.1,.105,Pine);
			if (Side>0.) B.Box(X,0.,2.44,{.122,3.9,.15},Pine,Wood);
		}
		for (double X:{-5.36,.04,5.12})
		{
			const FSite Rack{B.S,B.At(X,.81*Side,0.),B.T,B.R};
			for (double End:{-1.29,1.29})
			{
				Rack.Box(End,Side*.62,1.05,{.114,.114,2.56},Pine,Wood,true);
				for (double Height:{.45,1.19}) Rack.Box(End,0.,Height-.047,{.112,1.32,.094},Pine,Wood);
			}
            if (Saddle::LivingCounty() && X< -5.2 && Side>0. && Run==1)
            {
                // Sun-faded life jackets hung on the empty bay rail.
                for (int32 I=0;I<4;++I)
                {
                    const double U=-.84+I*.538;
                    const auto Fabric=I==1 ? FLinearColor(.133f,.332f,.41f) : Ember;
                    Rack.Box(U,.26,.91,{.413,.127,.49},Fabric);
                    for (double Hand:{-1.,1.})
                        Rack.Box(U+.127*Hand,.268,1.144,{.155,.174,.202},Fabric);
                    for(double Z:{.766,.955}) Rack.Box(U,.262,Z,{.419,.144,.042},Slate);
                }
            }
			if (FMath::Abs(X)<5.2) Canoe(Rack,.45,Run==1 ? Fir:Ember);
			if ((X>0.)!=(Side<0.)) Canoe(Rack,1.19,X<0 ? Zinc:Fir);
		}
		TGuardValue<ECountyLayer> Metal(B.S.Layer,ECountyLayer::Metal);
		Beam(0.,0.,3.12,0.,Side*2.22,2.59,15.,.084,Run==1 ? Fir : Slate);
		for (int32 I=-20;I<=20;++I) Beam(I*.368,0.,3.17,I*.368,Side*2.22,2.64,.036,.045,Fir);
	}
	B.Box(0.,0.,3.182,{15.01,.154,.09},Fir,ECountyLayer::Metal);
}

static void PaddlesRepair(const FSite& B,double Depth,double Width)
{
	constexpr auto Metal=ECountyLayer::Metal;
	const double X=Depth*.5,Y=Width*.5;
	const FLinearColor Tin(.19f,.235f,.216f);
	B.Box(.05,0.,1.58,{Depth-.1,Width,4.8},Tin,Metal,true);
	B.Box(0.,0.,.01,{Depth+.04,Width+.04,1.16},Slate,ECountyLayer::Concrete);
	for (double Sign:{-1.,1.})
	{
		for (int32 I=0;I<53;++I) B.Box(-X+.12+I*.38,Sign*Y,2.24,{.043,.075,3.41},Zinc,Metal);
		for (int32 I=0;I<16;++I)
		{
			const double D=(I+.5)*Y/16.;
			const double H=1.62*(1.-D/Y);
			B.Box(0.,D*Sign,3.97+H*.5,{Depth,Y/16.,H+.046},Tin,Metal);
		}
		TGuardValue<ECountyLayer> Paint(B.S.Layer,Metal);
		B.S.Beam(B.At(0.,0.,5.7),B.At(0.,Sign*(Y+.54),4.),Depth+1.,.151,Fir);
		for (int32 I=-26;I<=26;++I) B.S.Beam(B.At(I*.4,0.,5.79),B.At(I*.4,Sign*(Y+.54),4.09),.039,.061,Slate);
		const double V=Sign*3.;
		B.Box(-X-.056,V,1.8,{.149,4.5,3.62},Glass,Metal);
		for (int32 J=0;J<9;++J)
		{
			const double Z=.211+J*.395;
			B.Box(-X-.142,V,Z,{.055,4.19,.38},J==5 ? Glass : Zinc,Metal);
			if (J==5) for (int32 N=-2;N<=2;++N) B.Box(-X-.18,V+N*.81,Z,{.047,.062,.38},Slate,Metal);
		}
		for (double D:{-2.18,2.18}) B.Box(-X-.135,V+D,1.81,{.182,.131,3.64},Fir,Metal);
		B.Box(-X-.17,V,3.61,{.18,4.61,.128},Fir,Metal);
		B.Box(-X-.25,V,3.85,{.52,.67,.086},Slate,Metal);
	}
	B.Box(0.,0.,5.82,{Depth+1.05,.217,.137},Fir,Metal);
}

static bool PaddlesAnchors(TMap<FString,FPaddlesAnchor>& Rows)
{
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/TEXT("Paddles.txt")))) return false;
	for (const FString& Line:Lines)
	{
		TArray<FString> V;
		if (Line.ParseIntoArrayWS(V)!=7 || Rows.Contains(V[0])) return false;
		double A[6];
		for (int32 I=0;I<6;++I) if (!LexTryParseString(A[I],*V[I+1]) || !FMath::IsFinite(A[I])) return false;
		const FVector U=FRotator(0.,A[3],0.).Vector();
		Rows.Add(V[0],FPaddlesAnchor{{A[0],A[1],A[2]},U,FVector(-U.Y,U.X,0.),A[4],A[5]});
	}
	return true;
}

// Surveyed concrete is already flush. Give only those faces the finish,
// using the same frame as the grader in Tools/MapC/paddles.py.
struct FPaddlesParking
{
	FPaddlesAnchor Strip{};
	UMaterialInterface* Material=nullptr;
	int32 Faces=0;
	double Area=0.;

	static bool Requested()
	{
		return Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("PaddlesParking"));
	}

	FPaddlesParking()
	{
		if (!Requested() || !FApp::CanEverRender()) return;
		TMap<FString,FPaddlesAnchor> Rows;
		if (!PaddlesAnchors(Rows)) return;
		const auto* Hard=Rows.Find(TEXT("HARD"));
		if (!Hard || Hard->W<=0. || Hard->H<=0.) return;
		Strip=*Hard;
		Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Kickstand.M_Kickstand"));
	}

	FVector2D Local(FVector P) const
	{
		const FVector D=P-Strip.P;
		return {D.Dot(Strip.T),D.Dot(Strip.R)};
	}

	bool Contains(FVector A,FVector B,FVector C)
	{
		if (!Material) return false;
		// Allow 1 mm for rounding the surveyed heading and dimensions.
		for (FVector V:{A,B,C})
		{
			const FVector2D Q=Local(V);
			if (FMath::Abs(Q.X)>Strip.W*.5+.001 || FMath::Abs(Q.Y)>Strip.H*.5+.001) return false;
		}
		++Faces;
		Area+=.5*FMath::Abs(FVector::CrossProduct(B-A,C-A).Z);
		return true;
	}

	void Coordinates(FProcMeshVertex& V,FVector P) const
	{
		V.UV1=Local(P);
		V.UV2=FVector2D(Strip.W*.5,Strip.H*.5);
	}

	void Report() const
	{
		if (!Requested() || !FApp::CanEverRender()) return;
		if (!Material || !Faces || FMath::Abs(Area-Strip.W*Strip.H)>.01)
		{
			UE_LOG(LogTemp,Warning,TEXT("Incomplete Paddles parking finish faces=%d area=%.4f"),Faces,Area);
		}
		else
		{
			UE_LOG(LogTemp,Display,TEXT("Paddles parking finish=%s faces=%d area=%.4f"),*Material->GetName(),Faces,Area);
		}
	}
};

static bool PaddlesBuild(FFlintScene& S)
{
	TMap<FString,FPaddlesAnchor> Rows;
	if (!PaddlesAnchors(Rows)) return false;
	for (auto* Name:{TEXT("REF0066"),TEXT("GARAGE"),TEXT("BAY1"),TEXT("BAY2"),TEXT("FORK"),TEXT("ENTRY"),
		TEXT("ROOF"),TEXT("SILL"),TEXT("TASK"),TEXT("WINDOW"),TEXT("ICE"),TEXT("HATCH"),TEXT("DOOR"),TEXT("RAIL"),TEXT("STOCK")})
		if (!Rows.Contains(Name)) return false;
	TGuardValue<bool> Shade(S.bCastLandscapeShadows,true);
	const auto& Shop=Rows.FindChecked(TEXT("REF0066"));
	const double Hour=CountyClock::Hour(S.Owner().GetWorld());
	const bool Closed=Hour>=18. || Hour<7.;
	const FSite Front{S,Shop.P-Shop.R*Shop.H*.5+FVector(0.,0.,.12),Shop.R,-Shop.T};
	PaddlesShop(Front,Closed,{Front,Rows});
	const auto& Garage=Rows.FindChecked(TEXT("GARAGE"));
	PaddlesRepair({S,Garage.P,-Garage.T,-Garage.R},Garage.W,Garage.H);
	for (int32 I:{1,2})
	{
		const auto& Bay=Rows.FindChecked(I==1 ? TEXT("BAY1"):TEXT("BAY2"));
		PaddlesBarn({S,Bay.P,Bay.R,-Bay.T},I);
		const auto& Board=Rows.FindChecked(I==1 ? TEXT("FORK"):TEXT("ENTRY"));
		PaddlesBoard({S,Board.P,Board.R,-Board.T},I==1 ? 3:2,Board.W,Board.H);
	}
	UE_LOG(LogTemp,Display,TEXT("Paddles outfitter anchors=%d hour=%.2f closed=%d"),Rows.Num(),Hour,int32(Closed));
	// All twelve envelopes are clearance studies. Keep the old paint
	// exclusively for the existing control shortcuts.
	if (FPaddlesParking::Requested()) return true;
	TGuardValue<bool> NoTickShadow(S.bCastLandscapeShadows,false);
	for (const auto& Row:Rows)
	{
		const bool Bike=Row.Key.StartsWith(TEXT("BIKE"));
		if (!Bike && !Row.Key.StartsWith(TEXT("CAR"))) continue;
		const auto& Slot=Row.Value;
		for (double End:{-1.,1.})
		{
			const FVector Center=Slot.P+Slot.R*(End*Slot.H*.45);
			FVector A=Center-Slot.T*(Slot.W*.28), D=Center+Slot.T*(Slot.W*.28);
			FireTowerData::Hit L{},R{};
			if (FireTower::Data().Query(A.X,A.Y,L) && FireTower::Data().Query(D.X,D.Y,R))
			{
				A.Z=L.Z+.003; D.Z=R.Z+.003;
				S.Beam(A,D,Bike ? .055:.064,.0015,Bike ? Cream:Zinc);
			}
		}
	}
	return true;
}
