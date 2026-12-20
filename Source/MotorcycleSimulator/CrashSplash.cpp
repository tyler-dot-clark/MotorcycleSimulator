#include "MotorcyclePawn.h"
#include "AssistedRide.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

// Presentation only. One reusable, world-fixed mesh for the spray and foam.
// The rigid body supplies the entry position, strength and one-shot serial.
void AMotorcyclePawn::UpdateSplash(float DeltaSeconds)
{
	const auto& B=Ride->BodyState();
	if (B.SplashCount!=SplashSerial)
	{
		SplashSerial=B.SplashCount;
		SplashAge=0.;
		if (!SplashSerial)
		{
			if (Spray) Spray->SetVisibility(false);
			return;
		}
		if (!Spray)
		{
			Spray=NewObject<UProceduralMeshComponent>(this);
			Spray->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Spray->SetCastShadow(false);
			Spray->SetCanEverAffectNavigation(false);
			Spray->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_Flint.M_Flint")));
			Spray->RegisterComponent();
		}
		Spray->SetWorldLocation(B.SplashPointM*100.);
		Spray->SetVisibility(true);
		SplashDrift=FVector(B.Velocity.X,B.Velocity.Y,0.).GetClampedToMaxSize(18.);
	}
	if (!SplashSerial || !Spray || !Spray->IsVisible()) return;
	SplashAge+=DeltaSeconds;
	if (SplashAge>2.6) { Spray->SetVisibility(false); return; }
	const double T=SplashAge, Power=FMath::Clamp(B.SplashMps/14.,.18,1.25);
	const FVector Up=FVector::UpVector;
	const FVector Drift=SplashDrift*(.11*(1.-FMath::Exp(-3.*T)));
	SprayPoints.Reset();
	SprayColors.Reset();
	FRandomStream Random(4731);
	auto Rand=[&]() { return double(Random.FRand()); };
	auto Patch=[&](FVector A,FVector C,FVector D,FVector E,double Shade)
	{
		const FColor Color=FLinearColor(.68*Shade,.83*Shade,.86*Shade).ToFColor(true);
		for (const FVector& Point : {A,C,D,E})
		{
			SprayPoints.Add(Point*100.);
			SprayColors.Add(Color);
		}
	};
	// Radial sheets fragment into individual ballistic streaks, returning
	// below the actual surface. No scenery collision or new particle actors.
	for (int32 I=0;I<420;++I)
	{
		const bool Jet=I<85;
		const FVector Out=FRotator(0.,I*137.508,0.).Vector();
		const FVector Side=Out.Cross(Up);
		const double Age=FMath::Max(0.,T-.13*Rand());
		const double Speed=(1.4+Rand()*3.65)*FMath::Sqrt(Power);
		const double Z=Age*(Speed-4.905*Age);
		const double Size=(Jet ? .055 : .014)*Power*(.4+Rand())*FMath::SmoothStep(0.,.08,Z);
		const FVector Top=Drift+Out*(.13+Age*(.45+2.4*Rand()))+Up*FMath::Max(-.04,Z);
		const FVector Base=Jet ? Top-Out*(.35*Age)-Up*(Z*(1.-FMath::SmoothStep(.14,.42,Age))) :
			Top-(Out+Up*(Speed-9.81*Age))*Size;
		Patch(Base-Side*Size,Base+Side*Size,Top+Side*Size*.32,Top-Side*Size*.32,.48+Rand()*.5);
	}
	// Broken wave fronts, stretched along the incoming horizontal velocity.
	for (int32 I=0;I<640;++I)
	{
		const double A=FMath::Max(0.,T-.12*(I%5));
		const FVector Out=FRotator(0.,I*137.508,0.).Vector();
		const FVector Side=Out.Cross(Up);
		const double R=(.2+1.44*FMath::Sqrt(A))*(.4+Rand()*.6)*FMath::Sqrt(Power);
		const double Fade=FMath::SmoothStep(0.,.08,A)*(1.-FMath::SmoothStep(.25+Rand(),2.5,T));
		const FVector Pos=Drift+Out*R+Up*(.008+.02*Rand())+SplashDrift*(.064*Rand());
		const FVector Width=Out*(.024*(.5+Rand())*Fade);
		const FVector Length=Side*(.17*Rand()*Fade);
		Patch(Pos-Length,Pos+Width,Pos+Length,Pos-Width,.24+.58*Rand());
	}
	if (!Spray->GetNumSections())
	{
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		Normals.Init(Up,SprayPoints.Num());
		for (int32 I=0;I<SprayPoints.Num();I+=4)
			Triangles.Append({I,I+1,I+2,I,I+2,I+3});
		Spray->CreateMeshSection(0,SprayPoints,Triangles,Normals,{},SprayColors,{},false);
	}
	else Spray->UpdateMeshSection(0,SprayPoints,{}, {},SprayColors,{});
}
