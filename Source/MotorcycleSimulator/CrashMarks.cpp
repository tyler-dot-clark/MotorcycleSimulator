#include "MotorcyclePawn.h"

#include "AssistedRide.h"
#include "CountySurface.h"
#include "CrashCues.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

// Short-lived visual evidence only. One world-fixed mesh, no collision or
// shadow passes. Positions in the pool are metres in County coordinates.
struct FCrashMarks
{
	using FEvent=FCrashBody::FEvent;
	using ESurface=FlintContact::ESurface;
	enum class EKind : uint8 { Paved, Earth, Loose, Bark, Steel, Stone, Leaves };
	struct FMark
	{
		FVector Point,Normal,Along;
		double Power,Slip;
		double Age=2.;
		EKind Kind;
		bool bTire;
		int32 Seed;
	};
	static constexpr int32 Capacity=12, Quads=44;
	FMark Pool[Capacity];
	uint32 Seen=0,Brush=0,Next=0;
	double Last[3]={-1.,-1.,-1.};
	double Peak[2]={};
	int32 Slot[2]={};
	FVector Anchor=FVector::ZeroVector;
	TArray<FVector> Vertices;
	TArray<FColor> Colors;

	void Reset()
	{
		if (!Seen && !Brush && !Next) return;
		for (auto& Item : Pool) Item.Age=2.;
		for (auto& Time : Last) Time=-1.;
		Seen=Brush=Next=0;
	}

	void Spawn(EKind Kind,FVector P,FVector N,FVector V,double Power,double Slip,double Age,bool Tire,int32 Replace=INDEX_NONE)
	{
		if (!Next) Anchor=P;
		auto& M=Pool[Replace==INDEX_NONE ? int32(Next++%Capacity) : Replace];
		FVector Along=FVector::VectorPlaneProject(V,N);
		if (!Along.Normalize())
		{
			FVector Cross;
			N.FindBestAxisVectors(Along,Cross);
		}
		M={P,N,Along,Power,FMath::Clamp(Slip/18.,0.,1.),Age,Kind,Tire,int32(623u+Next*3571u)};
	}

	void Observe(const FCrashBody& B,double Dt)
	{
		for (auto& M : Pool) M.Age+=Dt;
		// Group by contact time, independently of render cadence. A heavy
		// catch can supersede a light tap even on the following physics tick.
		// Never let ground support bury the strike against a solid obstacle.
		for (uint32 I=FMath::Min<uint32>(B.EventCount-Seen,FCrashBody::EventCapacity); I; --I)
		{
			const auto& E=B.Events[(B.EventCount-I)%FCrashBody::EventCapacity];
			if (E.bBed || E.bWater || E.NormalNs<2. || B.Elapsed-E.Time>.09) continue;
			const int32 Lane=E.bObstacle ? 1 : 0;
			const double Load=(E.bStrike ? E.NormalNs*E.NormalMps : 0.)+.5*E.TangentNs*E.SlipMps;
			const bool Replace=E.Time-Last[Lane]<(E.bStrike ? .045 : .10);
			if (Load<16. || (Replace && Load<Peak[Lane]*1.35)) continue;
			const bool Tire=E.Part==FCrashBody::EPart::RearWheel || E.Part==FCrashBody::EPart::FrontWheel;
			EKind Kind;
			FVector Point=E.PointM;
			if (E.bObstacle)
			{
				if (E.bTrunk && E.Material==ESurface::Wood && E.bStrike) Kind=EKind::Bark;
				else if (E.Material==ESurface::Steel && !Tire && E.SlipMps>2.) Kind=EKind::Steel;
				else if (E.Material==ESurface::Stone) Kind=EKind::Stone;
				else continue;
			}
			else
			{
				Kind=E.bGrass ? EKind::Earth : E.bGravel ? EKind::Loose : EKind::Paved;
				// Restore the mark to the visible surface when the tread or
				// bar probe has penetrated a few millimetres into the bank.
				const auto Ground=CountySurface::Query(Point,FVector::ForwardVector,{});
				if (Ground.bValid && FMath::Abs(Point.Z-Ground.Z)<.08) Point.Z=Ground.Z;
			}
			if (!Replace)
			{
				Last[Lane]=E.Time;
				Slot[Lane]=int32(Next%Capacity);
			}
			Peak[Lane]=Load;
			const double Power=FMath::Sqrt(Load/(Load+920.));
			Spawn(Kind,Point,E.Normal,E.BeforeVelocity,Power,E.SlipMps,B.Elapsed-E.Time,Tire,Replace ? Slot[Lane] : INDEX_NONE);
		}
		Seen=B.EventCount;
		if (B.BrushSerial!=Brush)
		{
			Brush=B.BrushSerial;
			if (Brush && B.BrushSpeedMps>1. && B.Elapsed-Last[2]>.09)
			{
				const double Power=FMath::Clamp(B.BrushSpeedMps/17.,.18,1.);
				Spawn(EKind::Leaves,B.BrushPointM,FVector::UpVector,B.Velocity,Power,B.BrushSpeedMps,0.,false);
				Last[2]=B.Elapsed;
			}
		}
	}

	void Patch(FVector Center,FVector Axis,FVector Side,FLinearColor Tint)
	{
		const FVector C=(Center-Anchor)*100.;
		Vertices.Add(C-Axis*100.);
		Vertices.Add(C+Side*100.);
		Vertices.Add(C+Axis*100.);
		Vertices.Add(C-Side*72.);
		const FColor Color=Tint.ToFColor(true);
		for (int32 I=0;I<4;++I) Colors.Add(Color);
	}

	void Draw(const FMark& M)
	{
		const bool Soil=M.Kind==EKind::Earth, Loose=M.Kind==EKind::Loose;
		const bool Leaf=M.Kind==EKind::Leaves, Bark=M.Kind==EKind::Bark, Steel=M.Kind==EKind::Steel;
		const bool Paved=M.Kind==EKind::Paved;
		const FVector N=M.Normal, Side=N.Cross(M.Along), Up=FVector::UpVector;
		const double Power=M.Power, Age=M.Age;
		FRandomStream Stream(M.Seed);
		auto Rand=[&]() { return double(Stream.FRand()); };
		// Broken, tapering lines in the actual contact plane. Do not put a
		// ground mark below airborne brush or obstacle contacts.
		if (Paved || Soil || Loose)
		{
			const double Fade=1.-FMath::SmoothStep(.78,1.55,Age);
			const double Length=(.04+.32*M.Slip)*(.35+.65*Power);
			const FVector Base=M.Point+N*.009+M.Along*(Length*.55);
			for (int32 J=0;J<4;++J)
			{
				const FVector Center=Base+Side*((J-1.5)*.024*Power)+M.Along*(Length*(Rand()-.5));
				const FVector Width=Side*((Soil ? .052 : .019)*(.42+.58*Power)*Fade);
				const FVector Long=M.Along*(Length*(.6+.55*Rand())*Fade);
				const FLinearColor Tint=Soil || Loose ? FLinearColor(.084f,.044f,.018f) :
					J==1 && !M.bTire ? FLinearColor(.29f,.26f,.23f) : FLinearColor(.016f,.014f,.014f);
				Patch(Center,Long,Width,Tint);
			}
		}
		// Damped tangent spray. Leaves flutter, chips splinter outward from
		// wood, and a steel scrape briefly throws thin, fast bright flecks.
		const int32 Count=FMath::RoundToInt((Paved ? 17. : 40.)*(.25+.75*Power));
		for (int32 I=0;I<Count;++I)
		{
			const double T=Age-.045*Rand();
			const double Phase=6.283185*Rand();
			const FVector Out=M.Along*FMath::Cos(Phase)+Side*FMath::Sin(Phase);
			const double Lift=(Paved ? 1.6 : Steel ? 2.1 : 4.7)*(.3+.7*Power)*(.34+.72*Rand());
			const double Carry=M.Slip*(Steel ? 7. : 3.)*(.5+Rand());
			const double Spread=(.35+Power)*(.6+2.2*Rand());
			const FVector V=M.Along*Carry+Out*Spread+N*Lift;
			const double Size=(Leaf ? .073 : Soil ? .039 : Bark ? .046 : .023)*(.45+.55*Power)*(.5+Rand());
			const double Spin=Phase+T*(5.+Rand()*14.);
			const double Life=(Steel ? .14 : Leaf ? 1.12 : .69)*(.54+.5*Rand());
			const double Shade=.43+.67*Rand();
			if (T<0. || T>Life) continue;
			const double Time=(1.-FMath::Exp(-2.2*T))/2.2;
			FVector P=M.Point+V*Time-Up*((Leaf ? 1.6 : 4.905)*T*T);
			if (Leaf) P+=Side*(T*.19*FMath::Sin(Spin));
			if ((P-M.Point).Dot(N)<-.02 && !Leaf) continue;
			const double R=Size*(1.-FMath::SmoothStep(.66*Life,Life,T));
			const FVector Wide=Out.Cross(N);
			FVector Axis=(Out*FMath::Cos(Spin)+N*FMath::Sin(Spin))*R;
			if (Steel) Axis=V*(R*.32);
			const double Ratio=Steel ? .19 : Bark ? .24 : Leaf ? .53 : .76;
			const FLinearColor Tint=Leaf ? (I%4 ? FLinearColor(.21f,.44f,.052f) : FLinearColor(.53f,.34f,.052f)) :
				Bark ? FLinearColor(.54f,.25f,.082f) : Steel ? FLinearColor(1.f,.73f,.29f) :
				Soil ? (I%3 ? FLinearColor(.21f,.088f,.031f) : FLinearColor(.53f,.30f,.11f)) :
				Loose ? FLinearColor(.39f,.31f,.23f) : FLinearColor(.40f,.37f,.33f);
			Patch(P,Axis,Wide*(R*Ratio),Tint*float(Shade));
		}
	}

	bool Render()
	{
		Vertices.Reset();
		Colors.Reset();
		constexpr int32 Limit=Capacity*Quads*4;
		Vertices.Reserve(Limit);
		Colors.Reserve(Limit);
		for (const auto& M : Pool) if (M.Age<1.55) Draw(M);
		if (!Vertices.Num()) return false;
		// A fixed layout updates a single existing scene proxy. Collapse
		// unused triangles at a live vertex to avoid inflating its bounds.
		const FVector Pad=Vertices[0];
		while (Vertices.Num()<Limit) { Vertices.Add(Pad); Colors.Add(FColor::Black); }
		return true;
	}
};

void AMotorcyclePawn::ClearCrashMarks()
{
	if (Marks->Next && Debris) Debris->SetVisibility(false);
	Marks->Reset();
}

void AMotorcyclePawn::UpdateCrashMarks(float DeltaSeconds)
{
	const auto& Body=Ride->BodyState();
	if (Body.Stop==FCrashBody::EStop::Invalid) return;
	if (!Marks) Marks=MakeShared<FCrashMarks>();
	Marks->Observe(Body,DeltaSeconds);
	if (!Marks->Next || !Marks->Render())
	{
		if (Debris && Debris->IsVisible()) Debris->SetVisibility(false);
		return;
	}
	if (!Debris)
	{
		Debris=NewObject<UProceduralMeshComponent>(this);
		Debris->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Debris->SetCastShadow(false);
		Debris->SetCanEverAffectNavigation(false);
		Debris->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_Flint.M_Flint")));
		Debris->SetWorldLocation(Marks->Anchor*100.);
		TArray<int32> Indices;
		TArray<FVector> Normals;
		Normals.Init(FVector::UpVector,Marks->Vertices.Num());
		for (int32 I=0;I<Marks->Vertices.Num();I+=4)
			Indices.Append({I,I+1,I+2,I,I+2,I+3});
		Debris->CreateMeshSection(0,Marks->Vertices,Indices,Normals,{},Marks->Colors,{},false);
		Debris->RegisterComponent();
	}
	else
	{
		Debris->SetWorldLocation(Marks->Anchor*100.);
		Debris->UpdateMeshSection(0,Marks->Vertices,{}, {},Marks->Colors,{});
		if (!Debris->IsVisible()) Debris->SetVisibility(true);
	}
}
