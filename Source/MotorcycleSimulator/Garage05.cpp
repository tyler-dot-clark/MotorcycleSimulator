#include "Garage05.h"
#include "Async/Async.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "PlayerExperience.h"
#include "AssistedRide.h"
#include "CountyArt.h"
#include "RiderController.h"
#include "MotorcyclePawn.h"
#include "InputKeyEventArgs.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Saddle.h"
#include "BikeVisuals.h"
#include "UnrealClient.h"

namespace Garage05
{
using V=FVector2D;
using C=FLinearColor;
using Art=CountyCartography::FArt;
static C GarageColor(uint32 N){return C::FromSRGBColor(FColor(N>>16,(N>>8)&255,N&255));}
static C Paper(){return GarageColor(0xfcf6e4);}
static C Ink(){return Options().Contrast?C::Black:GarageColor(0x142426);}
static C Orange(){return GarageColor(0xfc632d);}
FSettings& Options(){static FSettings S; return S;}
#if WITH_DEV_AUTOMATION_TESTS
bool PreviewRecovery=false;
#endif
void RidingNotice(UCanvas& Canvas,const FString& Message,const FString& Key,const FString& Action,bool Raised)
{
	const double S=FMath::Min(Canvas.SizeY/1080.,Canvas.SizeX/1500.);
	if(S<=0.) return;
	Art A(Canvas,S);
	const double Pt=Options().Text*.165;
	const double Badge=Key.IsEmpty()?0.:FMath::Max(36.*S,A.Measure(Key,Pt).X+22*S);
	const double Label=A.Measure(Message,Pt).X;
	const double Width=Label+40*S+(Badge>0?Badge+32*S+A.Measure(Action,Pt).X:0.);
	const V Origin((Canvas.SizeX-Width)*.5,Canvas.SizeY-(Raised?222.:98.)*S);
	A.Panel(Origin,{Width,56*S},10*S,Paper());
	A.Label(Message,Origin+V(20,28)*S,Pt,Ink());
	if(Badge>0)
	{
		const V Center=Origin+V(Label+40*S,28*S);
		A.Panel(Center-V(0,17*S),{Badge,34*S},6*S,Ink());
		A.Label(Key,Center+V(Badge*.5,0),Pt,Paper(),.5);
		A.Label(Action,Center+V(Badge+12*S,0),Pt,Ink());
	}
}
static FString File(){return FPaths::ProjectSavedDir()/TEXT("County/Garage05.txt");}
void FSettings::Load()
{
	FString Raw; TArray<FString> Values;
	if (!FFileHelper::LoadFileToString(Raw,*File()) || Raw.ParseIntoArrayWS(Values)!=4) return;
	Reduced=Values[0]==TEXT("1"); Contrast=Values[1]==TEXT("1");
	Text=FMath::Clamp(FCString::Atoi(*Values[2]),90,125); Pad=Values[3]==TEXT("1");
}
void FSettings::Save() const
{
	if (!Test()) FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d %d %d %d"),int(Reduced),int(Contrast),Text,Pad),*File());
}
double FFocus::Step(int32 I,double Duration)
{
	double Now=FPlatformTime::Seconds();
	if (Index!=I){From=Index<0 ? I : At; Index=I; Start=Now;}
	double T=Options().Reduced ? 1. : FMath::Clamp((Now-Start)/Duration,0.,1.);
	return At=FMath::Lerp(From,double(I),1.-FMath::Pow(1.-T,4.));
}
static void Mark(Art& A,V P,double Width)
{
	auto Q=[&](V a,V b,V c,V d){auto S=Width/74.; A.Quad(P+a*S,P+b*S,P+c*S,P+d*S,C::White,C::White);};
	Q({1,36},{17,2},{30,2},{14,36}); Q({17,2},{48,2},{44,11},{13,11});
	Q({17,16},{39,16},{35,25},{13,25}); Q({35,28},{45,7},{56,8},{48,26});
	Q({45,7},{49,2},{73,2},{69,11}); Q({45,7},{69,11},{55,11},{42,14});
	Q({35,26},{63,26},{58,36},{36,36}); Q({35,26},{39,35},{36,36},{33,33});
}
static const TCHAR* Captions[]={TEXT("Start"),TEXT("Motorcycle"),TEXT("Settings"),TEXT("Exit")};
}
void FPlayerExperience::GarageAction(FKey K)
{
	int32 Next=GarageRow;
	if (K==EKeys::Left || K==EKeys::Up) Next=(Next+3)%4;
	if (K==EKeys::Right || K==EKeys::Down) Next=(Next+1)%4;
	if (K==EKeys::MouseX || K==EKeys::LeftMouseButton)
	{
		int32 W,H; float X,Y; PC->GetViewportSize(W,H);
		if (W<1 || H<1 || !PC->GetMousePosition(X,Y)) return;
		const double Left=FMath::Min(W*.048,H*.104);
		if (X<Left || X>=W-Left || Y<.815*H || Y>.947*H) return;
		Next=int32((X-Left)*4/(W-2*Left));
	}
	bool Activate=K==EKeys::Enter || K==EKeys::Gamepad_Special_Right || K==EKeys::LeftMouseButton;
	if (Next!=GarageRow && !Activate) Play(FlintAtlasCues::ECue::Step);
	GarageRow=Next;
	if (!Activate) return;
	if (!GarageRow) {Open(EScreen::Ride);return;}
	bTitlePanel=true;
	Screen=EScreen::Pause;
	Menu.Reset(*PC);
	Menu.Focus(*PC,GarageRow==1?3:GarageRow==2?4:6);
	Menu.Select(*PC);
	Play(FlintAtlasCues::ECue::Choose);
}
void FPlayerExperience::CloseSurvey()
{
	Survey.Clear();
	Open(bFromPause ? EScreen::Pause : EScreen::Ride); bFromPause=false;
}
void FPlayerExperience::DrawGarage(UCanvas& Canvas)
{
	using namespace Garage05;
	double W=Canvas.SizeX,H=Canvas.SizeY,S=FMath::Min(H/1080.,W/1500.);
	if (S<=0) return;
	Art A(Canvas,S);
	const double X=FMath::Min(W*.048,H*.104),Y=.815*H,B=(W-X*2)/4,D=.132*H;
	if (!bReady)
	{
		A.Box({0,0},{W,H},GarageColor(0x0a171d));
		Mark(A,{X,H*.05},X);
		A.Label(TEXT("L O A D I N G"),{X,H*.92},14,Paper());
		A.Box({X+146*S,H*.92},{W-X*2-146*S,5*S},Orange());
		return;
	}
	C Shade=GarageColor(0x09161c),Clear=Shade; Clear.A=0;
	Shade.A=.90f;
	A.Gradient({0,H*.44},{W,H*.56},Clear,Shade);
	Shade.A=.63f;
	A.Tri({0,0},{W*.33,0},{0,H},Shade,Clear,Shade);
	A.Tri({0,H},{W*.33,0},{W*.33,H},Shade,Clear,Clear);
	Mark(A,{X,H*.05},X*.97);
	A.Label(TEXT("MT-07"),{X,H*.69},75,Paper(),0,TEXT("BoldItalic"));
	A.Label(Settings.bIceFluo ? TEXT("I C E   F L U O") : TEXT("G R A P H I T E"),{X,H*.761},14,GarageColor(0xffbd82));
	A.Box({X,Y},{4*B,D},Paper());
	A.Box({X+GarageFocus.Step(GarageRow,.24)*B,Y},{B,D},Orange());
	for (int i=1;i<4;++i) A.Box({X+i*B,Y},{1.,D},C(.08f,.06f,.04f,.14f));
	for (int i=0;i<4;++i)
	{
		double Font=FMath::Min(38.*Options().Text/100.,38.*(B-28*S)/A.Measure(Captions[i],38).X);
		A.Label(Captions[i],{X+B*(i+.5),Y+D*.5},Font,Ink(),.5);
	}
}

namespace Garage05
{
static const TCHAR* Groups[]={TEXT("All"),TEXT("Places"),TEXT("Landmarks"),TEXT("Highways"),TEXT("Roads"),TEXT("Water")};
static const FString Letters=TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
// Bake only static elevation ink. Position, labels, water, fold and roads stay live.
struct FContourCache
{
	static constexpr double Span=24100.;
	static constexpr int32 Small=1024;
	using FBytes=TArray64<uint8>;
	TFuture<TArray<FBytes>> Work;
	TStrongObjectPtr<UTexture2D> Tiles[2];

	void Start(const TArray<FSurvey::FLayer>& Layers)
	{
		TArray<FSurvey::FLayer> Paths;
		for(const auto& L:Layers) if(L.Kind<=2) Paths.Add(L);
		Work=Async(EAsyncExecution::ThreadPool,[Lines=MoveTemp(Paths)]()
		{
			TArray<FBytes> Result;
			for(int32 Size:{Small,Small*2})
			{
				auto& Pixels=Result.AddDefaulted_GetRef();
				Pixels.SetNumUninitialized(Size*Size*4);
				FColor* Colors=reinterpret_cast<FColor*>(Pixels.GetData());
				for(int32 i=0;i<Size*Size;++i)Colors[i]=FColor(255,255,255,0);
				// Match the screen-space line feather at the nominal zoom of each sheet.
				const double Ratio=Size/Span;
				const V Mid(Size*.5,Size*.5);
				for(const auto& L:Lines)
				{
					const double Opacity=(.2+Ratio*.44+(L.Kind==2?.15:0.))*255.;
					V A=Mid+L.Points[0]*Ratio;
					for(int32 i=1;i<L.Points.Num();++i)
					{
						const V B=Mid+L.Points[i]*Ratio,D=B-A;
						const double Inv=1./FMath::Max(1.e-12,D.SizeSquared());
						const int32 X0=FMath::Max(0,FMath::FloorToInt(FMath::Min(A.X,B.X)-1.2));
						const int32 Y0=FMath::Max(0,FMath::FloorToInt(FMath::Min(A.Y,B.Y)-1.2));
						const int32 X1=FMath::Min(Size-1,FMath::CeilToInt(FMath::Max(A.X,B.X)+1.2));
						const int32 Y1=FMath::Min(Size-1,FMath::CeilToInt(FMath::Max(A.Y,B.Y)+1.2));
						for(int32 y=Y0;y<=Y1;++y)for(int32 x=X0;x<=X1;++x)
						{
							const V Q=V(x+.5,y+.5)-A;
							const double Dist=(Q-D*FMath::Clamp(V::DotProduct(Q,D)*Inv,0.,1.)).Size();
							if(Dist>=1.15)continue;
							uint8& Alpha=Colors[y*Size+x].A;
							Alpha=FMath::Max(Alpha,uint8(Opacity*FMath::Min(1.,1.15-Dist)));
						}
						A=B;
					}
				}
			}
			return Result;
		});
	}

	void Upload()
	{
		if(!Work.IsValid() || !Work.IsReady())return;
		auto Sheets=Work.Get();
		Work=TFuture<TArray<FBytes>>();
		for(int32 i=0;i<2;i++)
		{
			const int32 Size=Small<<i;
			auto& T=Tiles[i];
			T.Reset(UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,Sheets[i]));
			if(!T.IsValid())continue;
			T->AddressX=TA_Clamp; T->AddressY=TA_Clamp;
			T->Filter=TF_Bilinear; T->NeverStream=true;
			T->UpdateResource();
		}
	}

	double Draw(Art& A,const FCountyProjection& P)
	{
		const double Fade=FMath::SmoothStep(.105,.137,P.Scale);
		if(Fade>=1. || !Tiles[0].IsValid() || !Tiles[1].IsValid() ||
			!Tiles[0]->GetResource() || !Tiles[1]->GetResource())return 1.;
		A.Flush();
		const V Start=P.Project(V(-Span*.5,-Span*.5)), X(Span*P.Scale,0), Y(0,Span*P.Scale);
		const double Blend=FMath::SmoothStep(.043,.079,P.Scale);
		for(int i=0;i<2;i++)
		{
			C Color=GarageColor(0xc8b69a);
			Color.A=(i?Blend:1.-Blend)*(1.-Fade);
			if(Color.A<=0.f)continue;
			auto& First=A.Tri(Start,Start+X,Start+Y,Color,Color,Color);
			First.V1_UV=V(1,0);First.V2_UV=V(0,1);
			auto& Second=A.Tri(Start+X,Start+X+Y,Start+Y,Color,Color,Color);
			Second.V0_UV=V(1,0);Second.V1_UV=V(1,1);Second.V2_UV=V(0,1);
			A.Flush(Tiles[i]->GetResource());
		}
		return Fade;
	}
};

bool FSurvey::Load()
{
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectDir()/TEXT("Saved/Garage05/Survey.bin")))) return false;
	FMemoryReader R(Data);
	int32 Magic=0,N=0,M=0; R<<Magic<<N<<M;
	if (Magic!=0x3505abcd || N<1 || N>100000 || M<1 || M>10000) return false;
	auto Text=[&](){
		int32 L=0;R<<L;
		if (R.IsError() || L<0 || L>2048 || R.Tell()+L>Data.Num()){ R.SetError(); return FString(); }
		FUTF8ToTCHAR T(reinterpret_cast<const ANSICHAR*>(Data.GetData()+R.Tell()),L);
		R.Seek(R.Tell()+L);return FString(T.Length(),T.Get());
	};
	TArray<FLayer> Lines; TArray<FEntry> Items;
	for (int i=0;i<N;i++)
	{
		auto& L=Lines.AddDefaulted_GetRef(); int32 Count=0;
		R<<L.Kind<<Count; L.Name=Text();
		if (R.IsError() || Count<2 || Count>500000 || R.Tell()+16LL*Count>Data.Num() ||
			((L.Kind==4 || L.Kind==6) && Count%3)) return false;
		L.Points.SetNum(Count);
		for(auto& P:L.Points){R<<P.X<<P.Y; if (P.ContainsNaN()) return false; L.Box+=P;}
	}
	for (int i=0;i<M;i++)
	{
		auto& E=Items.AddDefaulted_GetRef();
		E.Name=Text(); E.Label=Text(); E.Group=Text(); E.Info=Text();
		R<<E.Anchor.X<<E.Anchor.Y;
		if(R.IsError() || E.Anchor.ContainsNaN() || E.Name.IsEmpty())return false;
	}
	if(R.Tell()!=Data.Num()) return false;
	Layers=MoveTemp(Lines); Entries=MoveTemp(Items);
	Contours=MakeShared<FContourCache>();
	Contours->Start(Layers);
	UE_LOG(LogTemp,Display,TEXT("Survey ready %d features %d entries"),N,M);
	return true;
}
void FSurvey::Clear()
{
	Held.Reset(); Stick=V::ZeroVector; Gas=Brake=Repeat=0.; Grab=Deflected=false; StepY=0;
}
void FSurvey::Center(V P){Goal=P; Scale=View.Size.Y/2600.; Focus=-1;}
void FSurvey::Begin(ARiderController& PC)
{
	Clear(); Index=Type=false;
	if(!Layers.Num() && !Load()) UE_LOG(LogTemp,Error,TEXT("Survey missing or invalid"));
	Pad=PC.Experience->IsPad();
	int32 X,Y;PC.GetViewportSize(X,Y); View.Size=V(FMath::Max(X,1),FMath::Max(Y,1));
	Center(FCountyProjection::ToMetres(PC.GetPawn()->GetActorLocation()));
	View.Center=Goal; View.Scale=Scale; Filter();
}
void FSurvey::Filter()
{
	Filtered.Reset(); Row=First=0;
	for(int g=1;g<6;++g) if(!Group || Group==g)
		for(int i=0;i<Entries.Num();++i)
		{
			auto& E=Entries[i];
			if(E.Group==Groups[g] && (Query.IsEmpty() || E.Label.Contains(Query) || E.Name.Contains(Query))) Filtered.Add(i);
		}
}
void FSurvey::Select(int32 Id)
{
	if(!Entries.IsValidIndex(Id))return;
	Focus=Id;const auto& E=Entries[Id]; Goal=E.Anchor; Scale=View.Size.Y/560.;
	FBox2D Range(ForceInit);
	for(auto& L:Layers)if(L.Name==E.Name) Range+=L.Box;
	if(Range.bIsValid)
	{
		Goal=Range.GetCenter();
		V Ext=Range.GetSize()+V(280.,280.);
		Scale=FMath::Min(.86*View.Size.X/Ext.X,.75*View.Size.Y/Ext.Y);
	}
	Index=Type=false;Clear();
}
void FSurvey::Zoom(double K,V P)
{
	double Next=FMath::Clamp(Scale*K,View.Size.Y/29000.,View.Size.Y/100.);
	Goal+=(P-View.Size*.5)*(1./Scale-1./Next);Scale=Next;
}
bool FSurvey::Input(ARiderController& PC,const FInputKeyEventArgs& E)
{
	using Cue=FlintAtlasCues::ECue;
	FKey K=E.Key;
	auto Sound=[&](Cue S){PC.Experience->Play(S);};
	Pad=PC.Experience->IsPad();
	bool Up=E.Event==IE_Released,Axis=E.Event==IE_Axis;
	if(Up)
	{
		Held.Remove(K);
		if(K==EKeys::LeftMouseButton)Grab=false;
		return false;
	}
	if(Axis)
	{
		double Amount=E.AmountDepressed;
		if(K==EKeys::Gamepad_RightTriggerAxis) Gas=Amount>.12?Amount:0.;
		if(K==EKeys::Gamepad_LeftTriggerAxis) Brake=Amount>.12?Amount:0.;
		if(K!=EKeys::Gamepad_LeftX && K!=EKeys::Gamepad_LeftY)return false;
		if(!Index)
		{
			(K==EKeys::Gamepad_LeftX ? Stick.X : Stick.Y)=FMath::Abs(Amount)>.23 ? (K==EKeys::Gamepad_LeftX?Amount:-Amount) : 0.;
			return false;
		}
		if(K==EKeys::Gamepad_LeftX)return false;
		if(FMath::Abs(Amount)<.32){Deflected=false;StepY=0;}
		if(Deflected || FMath::Abs(Amount)<.61)return false;
		Deflected=true;StepY=Amount>0?-1:1; Repeat=.36; K=StepY<0?EKeys::Up:EKeys::Down;
	}
	else if(E.Event!=IE_Pressed)return false;
	if(K==EKeys::LeftMouseButton)
	{
		float X,Y;if(!PC.GetMousePosition(X,Y))return false; Mouse=V(X,Y);
		for(auto& H:Hits)if(H.Key.IsInside(Mouse))
		{
			const int I=H.Value;
			if(I>=100){Select(I-100);Sound(Cue::Choose);return false;}
			if(I>=10){Group=I-10;Filter();Sound(Cue::Step);return false;}
			K=I==0?EKeys::Escape:I==1?EKeys::F:I==2?EKeys::Home:I==3?EKeys::L:EKeys::Slash;break;
		}
	}
	if(K==EKeys::Escape || K==EKeys::RightMouseButton || K==EKeys::Gamepad_FaceButton_Right ||
		K==EKeys::Gamepad_Special_Left || (K==EKeys::M && !Index))
	{
		if(!Index)return true;
		if(Type)Type=false;else Index=false;
		Clear();Sound(Cue::Cancel);return false;
	}
	bool Accept=K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom;
	if(Index)
	{
		bool Left=K==EKeys::Left || K==EKeys::Gamepad_DPad_Left;
		bool Right=K==EKeys::Right || K==EKeys::Gamepad_DPad_Right;
		int Y=(K==EKeys::Up || K==EKeys::MouseScrollUp || K==EKeys::Gamepad_DPad_Up)?-1:
			(K==EKeys::Down || K==EKeys::MouseScrollDown || K==EKeys::Gamepad_DPad_Down)?1:0;
		if(Type && (Left || Right || Y))
		{
			Letter=(Letter+40+(Left?-1:Right?1:Y*10))%40;Sound(Cue::Step);return false;
		}
		if(Left || Right || (!Axis && (K==EKeys::Gamepad_DPad_Up || K==EKeys::Gamepad_DPad_Down)))
		{
			Group=(Group+6+(Left||Y<0?-1:1))%6;Filter();Sound(Cue::Step);return false;
		}
		if(Y && Filtered.Num())
		{
			if(Pad && Y<0 && Row==0) Row=-1;
			else if(Row<0) Row=Y>0?0:Filtered.Num()-1;
			else Row=(Row+Filtered.Num()+Y)%Filtered.Num();
			Sound(Cue::Step);return false;
		}
		if((K==EKeys::Gamepad_FaceButton_Left || K==EKeys::Slash || (Accept && Row<0)) && !Type)
		{
			Type=Pad;Row=0;Letter=0;StepY=0;Sound(Cue::Choose);return false;
		}
		if(Type && Accept && Pad)
		{
			if(Letter==39){Type=false;Sound(Cue::Choose);return false;}
			if(Letter==38)Query.Reset();
			else if(Letter==37){if(Query.Len())Query.LeftChopInline(1);}
			else if(Query.Len()<40)Query.AppendChar(Letter==36?' ':Letters[Letter]);
		}
		else if(Accept)
		{
			if(Filtered.IsValidIndex(Row)){Select(Filtered[Row]);Sound(Cue::Choose);}
			else Sound(Cue::Reject);
			return false;
		}
		else if(K==EKeys::BackSpace || K==EKeys::Gamepad_FaceButton_Left){if(Query.Len())Query.LeftChopInline(1);}
		else if(K==EKeys::Delete)Query.Reset();
		else if(!K.IsGamepadKey() && Query.Len()<40)
		{
			FString Char=K.ToString();
			if(K==EKeys::SpaceBar) Char=TEXT(" ");
			if(K==EKeys::Hyphen) Char=TEXT("-");
			const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
			for(int i=0;i<10;++i)if(K==Numbers[i])Char=FString::FromInt(i);
			if(Char.Len()!=1)return false;
			Query+=Char;
		}
		else return false;
		Filter();Sound(Cue::Step);return false;
	}
	if(K==EKeys::F || K==EKeys::Gamepad_FaceButton_Left)
	{
		Clear();Index=true;Sound(Cue::Choose);
	}
	else if(K==EKeys::Home || K==EKeys::Gamepad_FaceButton_Top)
	{
		Center(FCountyProjection::ToMetres(PC.GetPawn()->GetActorLocation()));Sound(Cue::Recenter);
	}
	else if(K==EKeys::L || K==EKeys::Gamepad_LeftShoulder){Legend=!Legend;Sound(Cue::Step);}
	else if(K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown)
	{
		float X,Y;const V Anchor=PC.GetMousePosition(X,Y)?V(X,Y):View.Size*.5;
		Zoom(K==EKeys::MouseScrollUp?1.3:1./1.3,Anchor);
	}
	else if(K==EKeys::LeftMouseButton)Grab=true;
	else Held.Add(K);
	return false;
}
void FSurvey::Tick(ARiderController& PC,float Dt)
{
	Pad=PC.Experience->IsPad();
	if(Index && StepY && Row>=0 && !Type && Filtered.Num() && (Repeat-=Dt)<=0.)
	{
		Row=(Row+Filtered.Num()+StepY)%Filtered.Num(); Repeat=.11;
	}
	int X,Y; PC.GetViewportSize(X,Y);if(X<=0 || Y<=0)return;
	if(Y!=View.Size.Y){Scale*=Y/View.Size.Y; View.Scale*=Y/View.Size.Y;}
	View.Size=V(X,Y);
	if(Index)return;
	float U,Vy;
	if(Grab && PC.GetMousePosition(U,Vy)){Goal+=(Mouse-V(U,Vy))/Scale;Mouse=V(U,Vy);}
	auto Has=[&](FKey A,FKey B){return int(Held.Contains(A)||Held.Contains(B));};
	V Delta=Stick+V(Has(EKeys::Right,EKeys::D)-Has(EKeys::Left,EKeys::A),Has(EKeys::Down,EKeys::S)-Has(EKeys::Up,EKeys::W));
	Goal+=Delta*(Dt*Y*.95/Scale);
	Goal.X=FMath::Clamp(Goal.X,-14000.,14000.);Goal.Y=FMath::Clamp(Goal.Y,-14000.,14000.);
	Zoom(FMath::Exp(2.*Dt*(Gas-Brake+Has(EKeys::Equals,EKeys::Add)-Has(EKeys::Hyphen,EKeys::Subtract))),View.Size*.5);
	double T=Options().Reduced || Grab?1.:1.-FMath::Exp(-15.*Dt);
	View.Center=FMath::Lerp(View.Center,Goal,T);
	View.Scale=1./FMath::Lerp(1./View.Scale,1./Scale,T);
}

void FSurvey::Draw(UCanvas& Canvas,const AMotorcyclePawn& Bike)
{
	double W=Canvas.SizeX,H=Canvas.SizeY,S=FMath::Min(W/1700.,H/1080.);
	if(S<=0)return;
#if WITH_DEV_AUTOMATION_TESTS
	const double Began=Profile?FPlatformTime::Seconds():0.;
#endif
	Art A(Canvas,S);
	double L=Index ? W*.48 : 0., B=H-74*S;
	FCountyProjection P=View;
	P.Size=V(W,H);
	if(Index){P.Scale=B/26900.;P.Center=V(-L*.5/P.Scale,0.);}
	double Z=P.Scale/S;
	const C Dark=Ink(),Page=GarageColor(0xfffef7),River=GarageColor(0x3189b9);
	A.Box({0,0},{W,H},Page);
	double VectorInk=1.;
	if(Contours)
	{
		Contours->Upload();
#if WITH_DEV_AUTOMATION_TESTS
		if(!ReferenceContours)
#endif
			VectorInk=Contours->Draw(A,P);
	}
	const FBox2D Frame(P.Unproject({L,0}),P.Unproject({W,B}));
	auto Visible=[&](const FLayer& R){return Frame.Intersect(R.Box);};
	auto Line=[&](const FLayer& R,C Paint,double Width,bool Dash=false)
	{
		double Phase=0.;
		V Last=P.Project(R.Points[0]);
		for(int k=1;k<R.Points.Num();++k)
		{
			V End=P.Project(R.Points[k]);
			if(k+1<R.Points.Num() && (End-Last).SizeSquared()<1.4)continue;
			V X=Last,Y=End;
			if(P.Clip(X,Y))
			{
				if(!Dash) A.Line(X,Y,Width,Paint);
				else
				{
					const double Len=(Y-X).Size(),Period=FMath::Max(16*S,Width*3.);
					const V D=(Y-X).GetSafeNormal();
					for(double t=-FMath::Fmod(Phase+(X-Last).Size(),Period);t<Len;t+=Period)
					{
						const double EndDash=FMath::Min(t+Period*.64,Len);
						if(EndDash>0) A.Line(X+D*FMath::Max(0.,t),X+D*EndDash,Width,Paint);
					}
				}
			}
			if(Dash) Phase+=(End-Last).Size();
			Last=End;
			if(A.Mesh.TriangleList.Num()>8500)A.Flush();
		}
	};
	for(auto& R:Layers)
	{
		int K=R.Kind;
		if(K>=9 || !Visible(R))continue;
		if(K<=2)
		{
			if(VectorInk<=0.)continue;
			C Tint=GarageColor(0xc8b69a); Tint.A=VectorInk*FMath::Clamp(.2+Z*.44+(K==2?.15:0.),.18,.84);
			Line(R,Tint,K==1?.79:1.18);
		}
		else if(K==3 && Z>.14)Line(R,GarageColor(0xe6dfca),.7);
		else if(K==5 && Z>.41)Line(R,GarageColor(0xcac7bd),FMath::Clamp(P.Scale*1.6,.65,3.5));
		else if((K==4 || K==6) && Z>.12)
		{
			const C Color=GarageColor(K==6?0x585a53:0xe6e4db);
			for(int i=0;i<R.Points.Num();i+=3)
				A.Tri(P.Project(R.Points[i]),P.Project(R.Points[i+1]),P.Project(R.Points[i+2]),Color,Color,Color);
		}
		else if(K==7 || K==8)
		{
			bool Chosen=Focus>=0 && Entries[Focus].Name==R.Name;
			double Width=K==8?FMath::Max(4.*S,26.*P.Scale):FMath::Max(.94*S,3.*P.Scale);
			Line(R,Chosen ? River:GarageColor(K==8?0x8bcce4:0x69acd0),Width+(Chosen?2*S:0.));
		}
	}
	for(int pass=0;pass<2;++pass)for(auto& R:Layers)
	{
		if(R.Kind<9 || R.Kind>12 || !Visible(R))continue;
		bool Main=R.Kind==12,Chosen=Focus>=0 && Entries[Focus].Name==R.Name;
		double Width=FMath::Clamp(FMath::Max((Main?5.:R.Kind==11?2.25:1.22)*S,P.Scale*(Main?8.:5.)),.8,30*S);
		if(Chosen)Width=FMath::Max(Width,4.*S);
		if(!pass)Line(R,Page,Width+2.8*S);
		else Line(R,Chosen?GarageColor(0x183f68):Main?GarageColor(0xd9594c):R.Kind==9?GarageColor(0x847766):GarageColor(0x676d67),Width,R.Kind==9);
	}
	TArray<FBox2D> Taken;
	Taken.Emplace(V(W-106*S,19*S),V(W-30*S,130*S));
	if(Legend)Taken.Emplace(V(W-270*S,B-188*S),V(W,B));
	if(!Index)
	{
		Taken.Emplace(V(28,26)*S,V(A.Measure(Focus>=0?Entries[Focus].Name.ToUpper():TEXT("FLINT COUNTY"),25).X+98*S,136*S));
		Taken.Emplace(V(30*S,B-88*S),V(315*S,B));
	}
	for(auto& R:Layers)if(R.Kind==13 && Visible(R) && Z>.22)
	{
		const V Pt=P.Project(R.Points[0]);
		const double Radius=FMath::Clamp((R.Points[1].X-R.Points[0].X)*.5*P.Scale,5.*S,18.*S);
		Taken.Emplace(Pt-V(25,25)*S,Pt+V(25,25)*S);
		A.Disc(Pt,Radius+2*S,Page); A.Disc(Pt,Radius,Dark,Radius-1.6*S);
		A.Line(Pt-V(.48,.3)*Radius,Pt+V(.48,-.3)*Radius,2*S,Dark);
		A.Line(Pt-V(.48,-.3)*Radius,Pt+V(.48,.3)*Radius,2*S,Dark);
	}
	for(int n=1;n<6;++n)
	{
		const V At(W*n/6.,0);
		C Edge(.19f,.13f,.08f,.085f),Clear=Edge;Clear.A=0;
		A.Quad(At-V(34*S,0),At+V(-34*S,B),At+V(0,B),At,Clear,Edge);
		A.Line(At,At+V(0,B),1.,C(1,1,1,.9f));
	}
	// Screen-space paper crease. Exclude the footer and leave labels above it.
	{
		const C Glint(1,1,1,119.f/255.f);
		C Shadow=GarageColor(0x513c19); Shadow.A=25.f/255.f;
		C LightEdge=Glint,DarkEdge=Shadow; LightEdge.A=DarkEdge.A=0.f;
		const double Ridge=B*.5, Low=B*.5015;
		A.Gradient({L,B*.478},{W-L,Ridge-B*.478},LightEdge,Glint);
		A.Gradient({L,Ridge},{W-L,Low-Ridge},Glint,Shadow);
		A.Gradient({L,Low},{W-L,B*.53-Low},Shadow,DarkEdge);
	}
	auto Caption=[&](FString Text,V At,double Pt,C Color,bool Bold=false)
	{
		auto Style=Bold?TEXT("Bold"):TEXT("Regular");
		Pt*=Options().Text*.01;
		const V Half=A.Measure(Text,Pt,Style)*.5+V(6,4)*S;
		FBox2D Box(At-Half,At+Half);
		if(Box.Min.X<L+28*S || Box.Max.X>W-32*S || Box.Min.Y<32*S || Box.Max.Y>B-55*S)return;
		for(auto& Other:Taken)if(Other.Intersect(Box))return;
		Taken.Add(Box);
		A.Box(Box.Min+V(3.,2.),Box.GetSize()-V(6.,4.),C(1.f,.99f,.94f,.86f));
		A.Label(Text,At,Pt,Color,.5,Style);
	};
	V Rider=P.Project(P.ToMetres(Bike.GetActorLocation()));
	if(Rider.X>L && Rider.X<W && Rider.Y<B && Rider.Y>=0)
	{
		const V Dir=V(Bike.GetActorForwardVector()).GetSafeNormal(), Side(-Dir.Y,Dir.X);
		A.Disc(Rider,14*S,C::White); A.Disc(Rider,12*S,Dark);
		A.Tri(Rider+Dir*16*S,Rider-Dir*7*S+Side*7*S,Rider-Dir*7*S-Side*7*S,Orange(),Orange(),Orange());
		Taken.Add(FBox2D(Rider-V(20,20)*S,Rider+V(20,20)*S));
	}
	for(auto& E:Entries)
	{
		V At=P.Project(E.Anchor);
		if(E.Group==TEXT("Places") && (Z>.3 || E.Name==TEXT("Hemingway") || E.Name==TEXT("Miltown")))
			Caption(E.Name,At,20,Dark,true);
		if(E.Group==TEXT("Landmarks") && (Z>.42 || (&E-Entries.GetData())==Focus))
		{
			A.Disc(At,6*S,Dark); A.Disc(At,3*S,Paper());
			Caption(E.Name,At-V(0,21)*S,13,Dark,true);
		}
	}
	TSet<FString> Named;
	// Shields have priority over road names. Pick an unoccupied point on
	// the source line so a bridge or another shield cannot obscure text.
	for(int pass=0;pass<2;++pass)for(auto& R:Layers)
	{
		if(R.Name.IsEmpty() || !Visible(R) || Named.Contains(R.Name))continue;
		if((R.Kind==12)!=(pass==0) || (R.Kind<12 && R.Kind>=9 && Z<.145))continue;
		const V Half=R.Kind==12?V(25,25)*S:A.Measure(R.Name,(R.Kind<9?13.:12.)*Options().Text*.01,TEXT("Regular"))*.5+V(7,5)*S;
		V At=V::ZeroVector;double Best=DBL_MAX;
		for(auto& Q:R.Points)
		{
			V Pixel=P.Project(Q);
			double Dist=(Pixel-V((L+W)*.5,B*.5)).SizeSquared();
			if(Dist>=Best)continue;
			V CenterPx=Pixel-V(0,R.Kind==12?0.:16.*S);
			FBox2D Box(CenterPx-Half,CenterPx+Half);
			if(Box.Min.X<L+28*S || Box.Max.X>W-32*S || Box.Min.Y<32*S || Box.Max.Y>B-55*S)continue;
			if(Taken.ContainsByPredicate([&](const FBox2D& Other){return Other.Intersect(Box);}))continue;
			Best=Dist; At=Pixel;
		}
		if(Best==DBL_MAX)continue;
		if(R.Kind==12)
		{
			Taken.Emplace(At-Half,At+Half);
			A.Disc(At,20*S,Dark);A.Disc(At,18*S,Page);
			A.Label(R.Name.Replace(TEXT("Highway "),TEXT("")),At,12,Dark,.5);
		}
		else Caption(R.Name,At-V(0,16)*S,R.Kind<9?13:12,R.Kind<9?River:Dark);
		Named.Add(R.Name);
	}
	auto Panel=[&](V Pos,V Size,C Fill){A.Box(Pos-V(1.,1.),Size+V(2.,2.),Dark);A.Box(Pos,Size,Fill);};
	A.Box({0,0},{W,14*S},Paper()); A.Box({0,B-14*S},{W,H-B+14*S},Paper());
	A.Box({L,0},{14*S,B},Paper()); A.Box({W-14*S,0},{14*S,B},Paper());
	for(double X:{L+14*S,W-14*S})A.Box({X,14*S},{1.,B-28*S},Dark);
	for(double Y:{14*S,B-14*S})A.Box({L+14*S,Y},{W-L-28*S,1.},Dark);
	A.Label(TEXT("N"),{W-70*S,57*S},14,Dark,.5);
	A.Tri({W-70*S,73*S},{W-79*S,115*S},{W-70*S,105*S},Dark,Dark,Dark);
	A.Tri({W-70*S,73*S},{W-61*S,115*S},{W-70*S,105*S},River,River,River);
	if(!Index)
	{
		FString Name=Focus>=0?Entries[Focus].Name.ToUpper():TEXT("FLINT COUNTY");
		FString Detail=Focus>=0?Entries[Focus].Info:TEXT("SURVEY");
		V Pos=V(40,37)*S;
		A.Box(Pos,V(A.Measure(Name,25).X+45*S,88*S),Page);
		A.Label(Name,Pos+V(14,25)*S,25,Dark);
		A.Label(Detail,Pos+V(16,64)*S,13,Dark);
		double Miles=1.;
		while(1609.344*Miles*P.Scale>240*S)Miles*=.5;
		while(1609.344*Miles*P.Scale<86*S)Miles*=2.;
		V Start(60*S,B-68*S);
		A.Box(Start,{1609.344*Miles*P.Scale,5*S},Dark);
		A.Label(FString::SanitizeFloat(Miles)+TEXT(" mi"),Start+V(0,21)*S,12,Dark);
	}
	if(Legend)
	{
		V O(W-265*S,B-182*S); A.Box(O,V(225,146)*S,Page);
		const TCHAR* Labels[]={TEXT("Highway"),TEXT("Connecting road"),TEXT("Local road"),TEXT("Unpaved"),TEXT("Contour (50 ft)")};
		for(int i=0;i<5;++i)
		{
			V Q=O+V(12,20+26*i)*S;
			if(i==3)for(int j=0;j<3;++j)A.Line(Q+V(18*j,0)*S,Q+V(18*j+12,0)*S,1.5*S,GarageColor(0x847766));
			else A.Line(Q,Q+V(49,0)*S,(i==0?5.:i==1?3.:1.5)*S,GarageColor(i==0?0xe14c40:i==4?0xc8b69a:0x464843));
			A.Label(Labels[i],Q+V(64,0)*S,12*Options().Text*.01,Dark);
		}
	}
	Hits.Reset();
	auto Hit=[&](V At,V Size,int32 Id){Hits.Emplace(FBox2D(At,At+Size),Id);};
	if(Index)
	{
		double X=55*S,Width=L-2*X;
		A.Box({0,0},{L,B},Paper());
		Panel({16*S,16*S},{L-32*S,B-32*S},Page);
		A.Label(TEXT("BACK"),{X,57*S},14,Dark);
		Hit({X,30*S},{125*S,50*S},0);
		A.Label(TEXT("Index"),{X,114*S},42,Dark);
		Panel({X,167*S},{Width,54*S},Row<0?Orange():Paper());
		A.Label(Query.IsEmpty()?TEXT("Find a road or place"):Query,{X+18*S,194*S},17,Dark,0,TEXT("Regular"));
		Hit({X,167*S},{Width,54*S},4);
		for(int i=0;i<6;++i)
		{
			V Q(X+Width*i/6.,237*S), Size(Width/6.,40*S);
			Panel(Q,Size,i==Group?Dark:Page);
			A.Label(Groups[i],Q+Size*.5,13,i==Group?Paper():Dark,.5);Hit(Q,Size,i+10);
		}
		double Height=51*S*Options().Text*.01;
		int Count=FMath::Max(1,int(((Type && Pad?B-290*S:B)-328*S)/Height));
		First=Row<0?0:FMath::Clamp(First,Row-Count+1,Row);
		if(!Filtered.Num()) A.Label(TEXT("No matches"),{X,349*S},18,Dark);
		for(int i=First;i<Filtered.Num() && i<First+Count;++i)
		{
			int Id=Filtered[i]; V Q(X,304*S+Height*(i-First));
			A.Box(Q,{Width,Height-1},i==Row?Orange():Paper());
			A.Label(Entries[Id].Label,Q+V(14*S,Height*.5),16*Options().Text*.01,Dark);
			A.Label(Entries[Id].Group,Q+V(Width-15*S,Height*.5),12,Dark,1.);
			Hit(Q,{Width,Height},Id+100);
		}
		if(Type && Pad)
		{
			const TCHAR* Extra[]={TEXT("Space"),TEXT("Erase"),TEXT("Clear"),TEXT("Done")};
			for(int i=0;i<40;++i)
			{
				V Q(X+Width*(i%10)/10.,B-258*S+56*S*(i/10)),Size(Width*.10,53*S);
				Panel(Q,Size,i==Letter?Orange():Paper());
				A.Label(i<36?Letters.Mid(i,1):FString(Extra[i-36]),Q+Size*.5,13,Dark,.5);
			}
		}
	}
	const bool PS=Options().Pad!=0;
	auto Key=[&](const TCHAR* K,const TCHAR* G,const TCHAR* Alt){return FString(Pad?(PS?Alt:G):K);};
	TArray<FString> Keys={Key(TEXT("Esc"),TEXT("B"),TEXT("Circle"))};
	TArray<FString> Names={Index?TEXT("Back"):TEXT("Close")};
	if(Index)
	{
		Keys.Append({Key(TEXT("Up / Down"),TEXT("LS"),TEXT("LS")),Key(TEXT("Left / Right"),TEXT("D-pad"),TEXT("D-pad")),Key(TEXT("Type"),TEXT("X"),TEXT("Square")),Key(TEXT("Enter"),TEXT("A"),TEXT("Cross"))});
		Names.Append({Type&&Pad?TEXT("Move"):TEXT("Browse"),Type&&Pad?TEXT("Move"):TEXT("Category"),Type&&Pad?TEXT("Erase"):TEXT("Search"),Type&&Pad?TEXT("Enter"):Row<0?TEXT("Search"):TEXT("Select")});
	}
	else
	{
		Keys.Append({Key(TEXT("F"),TEXT("X"),TEXT("Square")),Key(TEXT("Home"),TEXT("Y"),TEXT("Triangle")),Key(TEXT("L"),TEXT("LB"),TEXT("L1")),Key(TEXT("Arrows"),TEXT("LS"),TEXT("LS")),Key(TEXT("- / +"),TEXT("LT / RT"),TEXT("L2 / R2"))});
		Names.Append({TEXT("Index"),TEXT("Center"),TEXT("Legend"),TEXT("Pan"),TEXT("Zoom")});
	}
	double Unit=FMath::Min(221*S,W/Keys.Num());
	for(int i=0;i<Keys.Num();++i)
	{
		V Q((W-Unit*Keys.Num())*.5+i*Unit,B+36*S);
		double Wide=A.Measure(Keys[i],14).X+22*S;
		A.Panel(Q-V(0,17)*S,{Wide,34*S},8*S,Dark);
		A.Label(Keys[i],Q+V(Wide*.5,0),14,Page,.5);
		A.Label(Names[i],Q+V(Wide+12*S,0),14,Dark);
		if(!Index && i<4)Hit(Q-V(0,27)*S,{Unit,54*S},i);
		if(Index && !i)Hit(Q-V(0,27)*S,{Unit,54*S},0);
	}
#if WITH_DEV_AUTOMATION_TESTS
	if(Profile)
	{
		A.Flush();
		const double Now=FPlatformTime::Seconds();
		static double Last=0.;
		UE_LOG(LogTemp,Display,TEXT("Survey sample mode=%d scale=%.5f vector=%.3f drawMS=%.3f frameMS=%.3f"),Profile,P.Scale,VectorInk,1000.*(Now-Began),1000.*(Now-Last));
		Last=Now;
	}
#endif
}
}

#if WITH_DEV_AUTOMATION_TESTS
extern bool VerifyFlintCues();
#endif
void FPlayerExperience::GarageCheck(float Dt)
{
#if WITH_DEV_AUTOMATION_TESTS
	static int Step=0,Errors=0;
	static float TestWait=1.5f;
	static uint32 FirstCue=0;
	if (!bReady)
	{
		if(Age>32.f){UE_LOG(LogTemp,Error,TEXT("Garage loading timeout"));FPlatformMisc::RequestExit(false);}
		return;
	}
	if ((TestWait-=Dt)>0)return;
	TestWait=.45f;
	auto Event=[&](FKey K,EInputEvent Type,float V){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,V));};
	auto Tap=[&](FKey K){Event(K,IE_Pressed,1);Event(K,IE_Released,0);};
	auto Axis=[&](FKey K,float V){Event(K,IE_Axis,V);};
	auto Shot=[](const TCHAR* File)
	{
		if (!FParse::Param(FCommandLine::Get(), TEXT("GarageNoCaptures")))
			FScreenshotRequest::RequestScreenshot(File, true, false);
	};
	auto Expect=[&](bool b,const TCHAR* What)
	{
		if(!b){++Errors;UE_LOG(LogTemp,Warning,TEXT("Garage mismatch %s step=%d"),What,Step);}
	};
	FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left;
	const FKey SelectKey=EKeys::Gamepad_Special_Left;
	const auto& Sim=CastChecked<AMotorcyclePawn>(PC->GetPawn())->GetRide();
	const auto& EngineState=Sim.Shaft();
	static uint32 Starts=0;
	using V=FVector2D;
	static const bool Polish=FParse::Param(FCommandLine::Get(),TEXT("GaragePolish"));
	static int Sample=0;
	switch(Step++)
	{
	case 0:
		if(FParse::Param(FCommandLine::Get(),TEXT("GaragePromptProof")))
		{
			Tap(A); Step=61; TestWait=1.4f; break;
		}
		Shot(TEXT("G01_Title")); FirstCue=CueSerial;if(Polish)Step=85;break;
	case 85:Shot(TEXT("G28_Lamp"));break;
	case 86:Shot(TEXT("G29_Lamp"));Step=1;break;
	case 61:
		Expect(!IsOpen(),TEXT("prompt ride"));
		Garage05::PreviewRecovery=true;UsingPad(true);Shot(TEXT("G13_Recovery"));break;
	case 62:
		Garage05::PreviewRecovery=false;Tap(EKeys::Gamepad_Special_Right);Menu.Focus(*PC,4);Tap(A);
		Menu.Focus(*PC,1);Tap(A);Menu.Focus(*PC,8);Tap(A);break;
	case 63:Expect(Menu.Active.Page==FRideMenu::EPage::Layout,TEXT("prompt controls"));Shot(TEXT("G14_Controls"));break;
	case 1: Axis(EKeys::Gamepad_LeftX,.12f);Expect(GarageRow==0,TEXT("drift"));Tap(EKeys::Gamepad_DPad_Right);Expect(CueSerial==FirstCue+1,TEXT("one cue"));Tap(A);break;
	case 2: Expect(bTitlePanel && Menu.Active.Page==FRideMenu::EPage::Bike,TEXT("motorcycle")); Shot(TEXT("G02_Motorcycle"));break;
	case 3: Tap(B);Expect(IsTitle(),TEXT("motorcycle back"));Tap(EKeys::Right);Tap(EKeys::Enter);break;
	case 4: Expect(Menu.Active.Page==FRideMenu::EPage::Settings,TEXT("settings"));
		Expect(Menu.Hit(FVector2D(Menu.Left+800*Menu.Scale,Menu.Top+430*Menu.Scale))==1 &&
			Menu.Hit(FVector2D(Menu.Left+300*Menu.Scale,Menu.Top+430*Menu.Scale))==INDEX_NONE,TEXT("centered settings pointer"));
		Shot(TEXT("G03_Settings"));break;
	case 5: Tap(EKeys::Escape);Tap(EKeys::Left);Tap(EKeys::Left);Tap(EKeys::Enter);Expect(!IsOpen(),TEXT("start"));TestWait=1.2f;break;
	case 6:
		if (FParse::Param(FCommandLine::Get(),TEXT("CheckMotorWorks")))
		{
			const auto& Pose=Sim.CountyPose;
			const auto* Drive=Saddle::ByRoad(19);
			UE_LOG(LogTemp,Display,TEXT("GarageCheck Motor Works road=%d direction=%d station=%.3f yaw=%.2f"),
				int(Pose.RoadId),Pose.Direction,Pose.D,PC->GetPawn()->GetActorRotation().Yaw);
			Expect(Drive && Pose.bValid && Pose.RoadId==19 && Pose.Direction==-1 && Pose.Recovery &&
				FMath::Abs(Pose.D-(Drive->End-22.))<1.,TEXT("Motor Works departure"));
		}
		Tap(EKeys::Gamepad_Special_Right);Disconnected();Expect(Screen==EScreen::Pause && !bPad,TEXT("disconnect"));break;
	case 7:Expect(Screen==EScreen::Pause,TEXT("pause"));Shot(TEXT("G04_Pause"));if(Polish)Step=70;break;
	case 70:Menu.Focus(*PC,3);Tap(A);break;
	case 71:Shot(TEXT("G20_Bike"));break;
	case 72:Menu.Focus(*PC,6);Expect(Menu.SelectedId()=="Finish",TEXT("paint row"));break;
	case 73:Shot(TEXT("G21_Finish"));break;
	case 74:Menu.Focus(*PC,0);Tap(A);break;
	case 75:Expect(Menu.Active.Page==FRideMenu::EPage::Fields,TEXT("fields"));Shot(TEXT("G22_Fields"));break;
	case 76:Tap(B);Tap(B);Menu.Focus(*PC,0);Step=8;break;
	case 8:Tap(EKeys::Gamepad_DPad_Down);Tap(A);Expect(Screen==EScreen::Map && Survey.Entries.Num()>=97,TEXT("map"));
		if(Errors && Screen!=EScreen::Map){Step=60;break;}
		Expect(Survey.View.Project(FCountyProjection::ToMetres(PC->GetPawn()->GetActorLocation())).Equals(Survey.View.Size*.5,.1),TEXT("rider"));break;
	case 9:Shot(TEXT("G05_Rider"));if(Polish)Step=80;break;
	case 80:
	{
		// Repeat the same pan with raw contours and with both overview sheets.
		const int Mode=Sample/48+1, Frame=Sample%48;
		Survey.Profile=Frame>=6 && Frame<40 ? Mode : 0;
		Survey.ReferenceContours=Mode==1 || Mode==3;
		Survey.Scale=Survey.View.Scale=Mode<=2 ? 1080./29000. : Mode<=4 ? .078 : .64;
		Survey.Goal=Survey.View.Center=V((Mode==5?3100.:0.)+FMath::Min(Frame,40)*2./Survey.Scale,0.);
		if(Frame==42)
		{
			const TCHAR* Files[]={TEXT("G23_CountyBefore"),TEXT("G24_County"),TEXT("G25_HillsBefore"),TEXT("G26_Hills"),TEXT("G27_Close")};
			Shot(Files[Mode-1]);
		}
		if(++Sample<48*5){Step=80;TestWait=0.f;}
		else {Survey.Profile=0;Survey.ReferenceContours=false;Tap(EKeys::Home);Step=10;}
		break;
	}
	case 10: Tap(X);Expect(Survey.Index,TEXT("index"));Tap(EKeys::Gamepad_DPad_Right);Expect(Survey.Group==1,TEXT("category"));Tap(EKeys::Gamepad_DPad_Left);
		Axis(EKeys::Gamepad_LeftY,-.95f);Axis(EKeys::Gamepad_LeftY,0);Expect(Survey.Row==1,TEXT("browse"));break;
	case 11:Shot(TEXT("G06_Index"));break;
	case 12:Tap(X);Tap(A);Expect(Survey.Query==TEXT("A"),TEXT("pad text"));Tap(B);Tap(EKeys::BackSpace);
		for(FKey K:{EKeys::M,EKeys::I,EKeys::L,EKeys::L,EKeys::SpaceBar,EKeys::C,EKeys::R,EKeys::E,EKeys::E,EKeys::K,EKeys::SpaceBar,EKeys::R})Tap(K);
		Expect(Survey.Filtered.Num()==1,TEXT("search"));Tap(EKeys::Enter);TestWait=.9f;break;
	case 13:Expect(!Survey.Index && Survey.Focus>=0,TEXT("road fit"));Shot(TEXT("G07_Mill"));break;
	case 14:Survey.Goal=V(-5530,9620);Survey.Scale=Survey.View.Size.X/2080.;TestWait=.85f;break;
	case 15:Shot(TEXT("G08_Bridges"));break;
	case 16:Survey.Focus=-1;Survey.Goal=V(-10047,3838);Survey.Scale=Survey.View.Size.X/345.;TestWait=.85f;break;
	case 17:Shot(TEXT("G10_School"));break;
	case 18:Survey.Goal=V(-10295,3628);Survey.Scale=Survey.View.Size.X/206.;TestWait=.85f;break;
	case 19:Shot(TEXT("G11_Shops"));break;
	case 20:Survey.Goal=V(-10160,3688);Survey.Scale=Survey.View.Size.X/225.;TestWait=.85f;break;
	case 21:Shot(TEXT("G12_Fuel"));break;
	case 22:Expect(Survey.Layers.Num()==3511,TEXT("Town 03 stream"));Survey.Goal=V(-5530,9620);Survey.Scale=Survey.View.Size.X/2080.;TestWait=.85f;break;
	case 23:{const double Before=Survey.Scale;Tap(EKeys::MouseScrollUp);Expect(Survey.Scale>Before,TEXT("wheel zoom"));Tap(EKeys::MouseScrollDown);} Axis(EKeys::Gamepad_RightTriggerAxis,.85f);Axis(EKeys::Gamepad_LeftX,.83f);break;
	case 24:Expect(Survey.Scale>Survey.View.Size.X/2080. && Survey.Goal.X>-5530,TEXT("pan and triggers"));Axis(EKeys::Gamepad_RightTriggerAxis,0);Axis(EKeys::Gamepad_LeftX,0);Tap(EKeys::Home);Tap(EKeys::L);Tap(EKeys::L);Tap(EKeys::Escape);break;
	case 25:Expect(Screen==EScreen::Pause && Menu.SelectedId()=="Survey",TEXT("map focus"));Tap(EKeys::Escape);Tap(EKeys::M);break;
	case 26:Expect(Screen==EScreen::Map,TEXT("keyboard map"));Tap(EKeys::M);Expect(!IsOpen(),TEXT("ride restored"));Tap(EKeys::Escape);Tap(EKeys::Up);Tap(EKeys::Enter);Expect(Menu.IsConfirming(),TEXT("confirm"));Tap(EKeys::Escape);Tap(EKeys::Escape);break;
	case 27:
		Expect(!IsOpen(),TEXT("ride for input check"));
		Starts=PC->Events.Delivered[2];
		PC->bReplayPadAxes=true; // isolate simulated axes from desktop gamepad polling
		Event(SelectKey,IE_Pressed,1);Tap(B);Event(SelectKey,IE_Released,0);
		break;
	case 28:
		Expect(!EngineState.bRunning && PC->Events.Delivered[2]==Starts && !PC->Events.Awaiting(),TEXT("stop chord"));
		PC->bGarageTestAway=true;break;
	case 29:PC->bGarageTestAway=false;break;
	case 30:
		Expect(!EngineState.bRunning && !PC->Events.Awaiting(),TEXT("focus off"));
		Tap(SelectKey);TestWait=.8f;break;
	case 31:
		Expect(!IsOpen() && EngineState.bRunning && PC->Events.Delivered[2]==Starts+1,TEXT("single Back start"));
		Tap(EKeys::K);break;
	case 32:
		Expect(!EngineState.bRunning,TEXT("keyboard stop"));Tap(EKeys::I);TestWait=.8f;break;
	case 33:
		Expect(EngineState.bRunning && PC->Events.Delivered[2]==Starts+2,TEXT("single I start"));
		Event(Settings.Buttons[3],IE_Pressed,1);break;
	case 34:Tap(Settings.Buttons[1]);break;
	case 35:
		Expect(EngineState.Gear==1 && !EngineState.bNeedClutch,TEXT("first gear"));
		Axis(EKeys::Gamepad_RightTriggerAxis,.65f);PC->bGarageTestAway=true;break;
	case 36:
		Expect(!PC->Events.Awaiting() && EngineState.bRunning && EngineState.Gear==1 && !EngineState.bNeedClutch,TEXT("background hold"));
		PC->bGarageTestAway=false;Axis(EKeys::Gamepad_LeftX,.6f);TestWait=.06f;break;
	case 37:
		UE_LOG(LogTemp,Display,TEXT("Garage focus gear=%d running=%d latch=%d valid=%d steer=%.3f throttle=%.3f starts=%d"),
			int(EngineState.Gear),int(EngineState.bRunning),int(EngineState.bNeedClutch),int(Sim.GetCommands().bValid),
			Sim.GetCommands().Steer,Sim.GetCommands().Throttle,int(PC->Events.Delivered[2]-Starts));
		Expect(EngineState.bRunning && !EngineState.bNeedClutch && Sim.GetCommands().bValid &&
			Sim.GetCommands().Throttle==0.f && Sim.GetCommands().Steer>0.f && !PC->Events.Awaiting(),TEXT("focus live"));
		Axis(EKeys::Gamepad_LeftX,0);PC->bReplayPadAxes=false;Tap(Settings.Buttons[0]);break;
	case 38:
		Expect(EngineState.Gear==0 && !EngineState.bNeedClutch,TEXT("shift on return"));
		Garage05::PreviewRecovery=true;UsingPad(true);Shot(TEXT("G13_Recovery"));TestWait=1.4f;break;
	case 39:
		Garage05::PreviewRecovery=false;
		Expect(Sim.GetCommands().Clutch==0.f,TEXT("no held clutch"));
		Tap(EKeys::Escape);Menu.Focus(*PC,4);Tap(A);Menu.Focus(*PC,1);Tap(A);Menu.Focus(*PC,8);Tap(A);break;
	case 40:Expect(Menu.Active.Page==FRideMenu::EPage::Layout,TEXT("control layout"));Shot(TEXT("G14_Controls"));break;
	case 41:Tap(B);Tap(B);Tap(B);Tap(B);break;
	case 42:Expect(!IsOpen() && Cues.IsValid() && MenuMusic.IsValid(),TEXT("audio sessions"));Expect(VerifyFlintCues(),TEXT("cues"));Tap(EKeys::Escape);Tap(EKeys::Up);Tap(EKeys::Up);Tap(EKeys::Enter);Tap(EKeys::Right);Tap(EKeys::Enter);break;
	case 43:Expect(IsTitle(),TEXT("return title"));if(auto* V0=Replica()) V0->SetIceFluo(!Settings.bIceFluo);
		Settings.bIceFluo=!Settings.bIceFluo; PC->ConsoleCommand(TEXT("r.SetRes 2560x1080w"));TestWait=1.2f;break;
	case 44:Shot(TEXT("G09_Wide"));break;
	case 45:Tap(EKeys::Enter);TestWait=.8f;break;
	case 46:Tap(EKeys::M);break;
	case 47:
		Expect(Screen==EScreen::Map && Survey.View.Size.X==2560,TEXT("wide map"));
		Survey.Select(Survey.Entries.IndexOfByPredicate([](const Garage05::FSurvey::FEntry& E){return E.Name==TEXT("Mill Creek Road");}));
		TestWait=.9f;break;
	case 48:Expect(Survey.Focus>=0,TEXT("wide creek"));Shot(TEXT("G15_MillWide"));break;
	case 49:
		Tap(EKeys::M); Garage05::Options().Text=125; Tap(EKeys::Gamepad_Special_Right); Tap(EKeys::Gamepad_DPad_Down); break;
	case 50:Expect(Screen==EScreen::Pause && Menu.SelectedId()=="Survey",TEXT("wide focus"));Shot(TEXT("G16_PauseWide"));break;
	case 51:Menu.Focus(*PC,4);Tap(A);Tap(EKeys::Gamepad_DPad_Down);break;
	case 52:Expect(Menu.Active.Page==FRideMenu::EPage::Settings,TEXT("wide settings"));
		Expect(Menu.Hit(FVector2D(Menu.Left+800*Menu.Scale,Menu.Top+430*Menu.Scale))==1 &&
			Menu.Hit(FVector2D(Menu.Left+300*Menu.Scale,Menu.Top+430*Menu.Scale))==INDEX_NONE,TEXT("centered settings pointer"));
		Shot(TEXT("G17_SettingsWide"));break;
	case 53:Tap(A);Menu.Focus(*PC,8);Tap(A);Tap(EKeys::Gamepad_DPad_Up);break;
	case 54:Expect(Menu.Active.Page==FRideMenu::EPage::Layout && Menu.FirstVisible()>0,TEXT("wide scroll"));Shot(TEXT("G18_LayoutWide"));break;
	case 55:Tap(B);Tap(B);Tap(B);Menu.Focus(*PC,3);Tap(A);break;
	case 56:Expect(Menu.Active.Page==FRideMenu::EPage::Bike,TEXT("wide motorcycle"));Shot(TEXT("G19_BikeWide"));break;
	default:
		UE_LOG(LogTemp,Display,TEXT("GarageCheck done errors=%d cues=%d screen=%d"),Errors,int(CueSerial),int(Screen));
		FPlatformMisc::RequestExit(false);
	}
#endif
}
