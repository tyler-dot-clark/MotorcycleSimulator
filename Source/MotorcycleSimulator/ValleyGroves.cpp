#include "Valley.h"
#include "County.h"
#include "CountySky.h"
#include "MotorWorks.h"
#include "FireTower.h"
#include "Saddle.h"
#include "FireTowerM6Flora.inl"

namespace ValleyGroves
{
	// Meshes are built once per species. Each instance gets a separate yaw, spread and height.
	const FVector Up(0.,0.,1.);
	const FLinearColor Bark(.088f,.062f,.045f);
	const FLinearColor Leaves[] = {
		{.085f,.170f,.035f}, {.047f,.117f,.044f}, {.143f,.220f,.039f}
	};

	FVector Horizontal(double Angle)
	{
		return {FMath::Cos(Angle), FMath::Sin(Angle), 0.};
	}

	struct FPlant
	{
		FName Name;
		TArray<FVector> Points;
		TArray<FLinearColor> Colors;
		FRandomStream Random;
		FLinearColor WoodColor=Bark;
		bool bFolded=false;

		explicit FPlant(const TCHAR* Label, int32 Seed) : Name(Label), Random(Seed) {}
		double Range(double A, double B) { return A + (B-A)*Random.FRand(); }

		void Triangle(FVector A, FVector B, FVector C, FLinearColor Color, float Tip = 1.f)
		{
			Points.Append({A,B,C});
			Colors.Append({Color,Color,Color*Tip});
		}

		void Wood(FVector A, FVector B, double Width, double EndWidth, int32 Facets)
		{
			FVector X,Y;
			const FVector Axis=(B-A).GetSafeNormal();
			Axis.FindBestAxisVectors(X,Y);
			Y=FVector::CrossProduct(Axis,X);
			FVector Previous=X;
			for (int32 I=1; I<=Facets; ++I)
			{
				const FVector D=Horizontal(I*2.*UE_DOUBLE_PI/Facets);
				const FVector Next=X*D.X+Y*D.Y;
				const FLinearColor Color=WoodColor*float(Range(.66,1.35));
				Triangle(A+Previous*Width,A+Next*Width,B+Next*EndWidth,Color);
				Triangle(A+Previous*Width,B+Next*EndWidth,B+Previous*EndWidth,Color);
				Previous=Next;
			}
		}

		// A shaded irregular core carries the mass of each bough. Open sprays around
		// its perimeter break up both the skyline and the shadow falling across the road.
		void Crown(FVector P, double Radius, double Height, FLinearColor Color, int32 Sprays)
		{
			const double Phase=Range(0.,2.*UE_DOUBLE_PI);
			const FVector Peak=P+Up*Height*.84;
			const FVector Bottom=P-Up*Height*.88;
			constexpr int32 Sides=6;
			FVector Upper[Sides], Lower[Sides];
			for (int32 I=0; I<Sides; ++I)
			{
				const double Angle=Phase+I*2.*UE_DOUBLE_PI/Sides;
				Upper[I]=P+Horizontal(Angle)*Radius*Range(.42,1.)+Up*Height*Range(.08,.66);
				Lower[I]=P+Horizontal(Angle+.45)*Radius*Range(.54,1.)-Up*Height*Range(.1,.7);
			}
			for (int32 I=0; I<Sides; ++I)
			{
				const int32 J=(I+1)%Sides;
				Triangle(Upper[I],Upper[J],Peak,Color*.97f,1.2f);
				Triangle(Upper[I],Lower[I],Upper[J],Color*.72f,1.2f);
				Triangle(Lower[I],Lower[J],Upper[J],Color*.56f,1.4f);
				Triangle(Lower[J],Lower[I],Bottom,Color*.5f,.68f);
			}
			for (int32 I=0; I<Sprays; ++I)
			{
				const FVector D=Horizontal(Phase+I*2.39996);
				const FVector Across(-D.Y,D.X,0.);
				const double Z=Range(-.84,.95);
				const FVector Root=P+D*Radius*(.66-.45*Z*Z)+Up*Height*Z*.72;
				const FLinearColor Tint=Color*float((1.+.39*Z)*Range(.74,1.32));
				for (int32 Leaf=0; Leaf<4; ++Leaf)
				{
					const double Spread=Range(.66,1.2)*(.54*Leaf-.81);
					const FVector Tip=Root+(D*(1.-.55*Spread*Spread)+Across*Spread)*Radius*Range(.41,.75)
						+ Up*Height*(Z*.48+Range(-.28,.43));
					const FVector Side=(Across-D*Spread+Up*Range(-1.2,1.2))*Radius*Range(.062,.16);
					Triangle(Root-Side,Root+Side,Tip,Tint,1.33f);
				}
			}
		}

		void Hardwood(int32 Kind, bool bClose)
		{
			const double Width[]={5.6,4.2,4.7};
			const FVector Fork(.14,-.12,Kind==0 ? 3.15 : 4.55);
			const FVector Top(Range(-1.,1.),Range(-1.,1.),12.3);
			const int32 Sides=bClose ? 9 : 4;
			Wood(-Up*.78,Fork,.39,.236,Sides);
			Wood(Fork,Top,.25,.078,Sides);
			const int32 Boughs=bClose ? 12 : 8;
			for (int32 I=0; I<Boughs; ++I)
			{
				const double U=double(I)/Boughs;
				const FVector D=Horizontal(I*2.39996);
				const FVector A=FMath::Lerp(Fork,Top,U*.91);
				const double Length=Width[Kind]*Range(.77,1.04)*(1.-.57*U*U);
				const FVector B=A+D*Length*.42+Up*Range(1.45,2.3);
				const FVector End=B+D*Length*.58+Up*Range(.34,1.98);
				const FLinearColor Tint=Leaves[Kind]*float(.74+U*.48);
				if (bClose)
				{
					Wood(A,B,.155-.08*U,.085-.043*U,5);
					Wood(B,End,.098-.04*U,.023,4);
					for (double Side : {-1.,1.})
					{
						const FVector Twig=B+D*Length*Range(.09,.5)+FVector(-D.Y,D.X,0.)*Side*Range(1.1,2.1)
							+Up*Range(.25,2.8);
						Wood(B,Twig,.062,.019,3);
						Crown(Twig,Range(1.55,2.2),Range(1.38,2.09),Tint,24);
					}
				}
				else Wood(A,End,.135-.06*U,.027,3);
				const double Radius=bClose ? Range(1.94,2.47) : Range(3.2,3.94);
				Crown(End,Radius,Range(1.98,2.86),Tint,bClose ? 36 : 11);
			}
			Crown(Top,Width[Kind]*.69,3.4,Leaves[Kind]*1.15f,bClose ? 50 : 13);
		}

		void Pine()
		{
			Wood(-Up,Up*17.9,.26,.044,6);
			for (int32 I=0; I<13; ++I)
			{
				const FVector Root=Up*(6.+.94*I);
				for (int32 J=0; J<9; ++J)
				{
					const FVector D=Horizontal(I*1.7+J*2.*UE_DOUBLE_PI/9.);
					const FVector Across(-D.Y,D.X,0.);
					const double Length=(3.7-.225*I)*Range(.76,1.16);
					const FVector End=Root+D*Length+Up*Range(-.33,.71);
					const FLinearColor Needles=FLinearColor(.031f,.099f,.054f)*float(Range(.72,1.38));
					for (int32 K=0; K<6; ++K)
					{
						const FVector Stem=FMath::Lerp(Root,End,K*.145);
						Triangle(Stem-Across*Length*.185,Stem+Across*Length*.185,
							Stem+D*Length*.52+Across*Length*Range(-.29,.29)+Up*Range(.53,1.28),Needles,1.37f);
					}
				}
			}
		}

		void Shrub(int32 Kind, bool bStems)
		{
			for (int32 I=0; I<5; ++I)
			{
				const FVector P=Horizontal(I*2.4)*Range(.24,1.)+Up*Range(.33,1.);
				if (bStems) Wood(-Up*.32,P,.036,.012,3);
				Crown(P,Range(.53,1.02),Range(.58,.95),Leaves[Kind],15);
			}
		}

		void Meadow(bool bBloom, bool bDry)
		{
			const FLinearColor Grass=bDry ? FLinearColor(.34f,.265f,.062f) : FLinearColor(.119f,.189f,.024f);
			for (int32 I=0; I<57; ++I)
			{
				const FVector D=Horizontal(2.4*I);
				const FVector Root=D*Range(.03,.59)-Up*.117;
				const FVector Side=FVector(-D.Y,D.X,0.)*Range(.019,.046);
				const FVector Tip=Root+D*Range(.06,.27)+Up*Range(.25,.64);
				Triangle(Root+Side,Root-Side,Tip,Grass*float(Range(.46,.9)),2.14f);
				if (bBloom && I%4==0)
				{
					const FLinearColor Petal=bDry ? FLinearColor(.96f,.641f,.057f) : FLinearColor(.901f,.89f,.718f);
					for (int32 J=0; J<5; ++J)
					{
						Triangle(Tip,Tip+Horizontal(J*1.257)*.049+Up*.034,
							Tip+Horizontal(J*1.257+.96)*.045+Up*.029,Petal);
					}
				}
			}
		}
	};

	// Leave a run of open fields to the west, close the canopy in the hills,
	// then break the tree line on the downhill side for views across the valley.
	double Cover(const FFlintPoint& Road, double Side)
	{
		const double X=Road.P.X;
		if (Side<0. && X>1120. && Road.P.Y>1110.) return -1.;
		const double Patch=.64*FMath::Sin(.012*Road.D+Side)+.36*FMath::Sin(.051*Road.D-2.*Side);
		if (X<-150. && Road.P.Y<200. && Road.D>200. && Road.D<735.) return -1.;
		if (FMath::Abs(X)<168.) return .96;
		if (X < -150.) return Patch>.74 ? .68 : .022;
		if (X < 700.) return FMath::Clamp(.37+Patch,.04,.95);
		if (Side<0. && X>950. && Patch<-.38) return .018;
		return FMath::Clamp(.88+.36*Patch,.53,1.);
	}

	struct FNursery
	{
		FPlant NearTrees[3]={FPlant(TEXT("ValleyTreeOak"),141), FPlant(TEXT("ValleyTreeGum"),142),
			FPlant(TEXT("ValleyTreeHickory"),143)};
		FPlant FarTrees[3]={FPlant(TEXT("ValleyTreeFarOak"),181), FPlant(TEXT("ValleyTreeFarGum"),182),
			FPlant(TEXT("ValleyTreeFarHickory"),183)};
		FPlant Pine{TEXT("ValleyTreePine"),214};
		FPlant Shrubs[2]={FPlant(TEXT("ValleyShrubBrier"),239),FPlant(TEXT("ValleyShrubLaurel"),240)};
		FPlant Grass[3]={FPlant(TEXT("ValleyGrassTuft"),301), FPlant(TEXT("ValleyGrassDaisy"),302),
			FPlant(TEXT("ValleyGrassButtercup"),303)};

		explicit FNursery(bool bStems=false,bool bDefer=false)
		{
			if (bDefer) return; // County high-quality plants use the same slots and culling groups.
			for (int32 I=0; I<3; ++I)
			{
				NearTrees[I].Hardwood(I,true);
				FarTrees[I].Hardwood(I,false);
				Grass[I].Meadow(I!=0,I==2);
			}
			Pine.Pine();
			Shrubs[0].Shrub(2,bStems);
			Shrubs[1].Shrub(1,bStems);
		}
	};
}

void Valley::BuildGroves(FFlintScene& S)
{
	using namespace ValleyGroves;
	const FNursery Plants;
	const auto& NearTrees=Plants.NearTrees;
	const auto& FarTrees=Plants.FarTrees;
	const auto& Pine=Plants.Pine;
	const auto& Shrubs=Plants.Shrubs;
	const auto& Grass=Plants.Grass;

	FRandomStream Stream(821694);
	auto Range=[&](double A, double B) { return A+(B-A)*Stream.FRand(); };
	auto Free=[&](FVector P) { return FMath::Abs(P.X)>55. && !S.Settlement(P); };
	int32 Close=0, Distant=0, Brush=0, Tufts=0;
	auto Place=[&](const FPlant& Model, FVector P, double Size)
	{
		const FRotator Rotation(0.,Range(0.,360.),0.);
		const FVector Scale(Size*Range(.86,1.12),Size,Size*Range(.83,1.19));
		S.Plant(Model.Name,FTransform(Rotation,P,Scale),Model.Points,Model.Colors);
	};

	for (double Side : {-1.,1.})
	{
		// Detail falls off in bands across the hillside rather than changing meshes
		// as the rider approaches. All plants are visual and cleared from the deck.
		for (int32 Band=0; Band<5; ++Band)
		{
			constexpr double Edges[]={7.8,14.,23.,35.,48.,65.};
			for (double D=0.; D<S.Length; D+=Range(4.6,10.3))
			{
				const FFlintPoint A=S.At(D);
				const double Density=Cover(A,Side);
				if (Stream.FRand()>Density+(Band>2 ? .16 : 0.)) continue;
				const double Offset=Range(Edges[Band],Edges[Band+1]);
				const FVector P=Ground(A,Side*Offset);
				if (!Free(P) || (Band>=3 && S.RoadDistance(P)<16.)) continue;
				const int32 Kind=Stream.RandRange(0,2);
				const bool bPine=P.X>400. && Stream.FRand()<.18+.16*FMath::Sin(.018*D);
				const FPlant& Tree=bPine ? Pine : (Band==0 ? NearTrees[Kind] : FarTrees[Kind]);
				// Keep crowns above the riding envelope even on the low side of
				// the cut. Restrict the spread of trees whose roots sit below it.
				double Size=Range(.79,1.38);
				if (P.Z<A.P.Z-.8) Size=FMath::Min(Size,(Offset-4.5)/10.5);
				if (Size<.65) continue;
				Place(Tree,P,Size);
				if (Band==0) ++Close;
				else ++Distant;
			}
		}
		for (double D=0.; D<S.Length; D+=Range(1.1,3.2))
		{
			const FFlintPoint A=S.At(D);
			if (Stream.FRand()>.78*Cover(A,Side)) continue;
			const FVector P=Ground(A,Side*Range(7.45,12.));
			if (!Free(P)) continue;
			Place(Shrubs[Stream.RandRange(0,1)],P,Range(.58,1.68));
			++Brush;
		}
		for (double D=0.; D<S.Length; D+=Range(.48,1.38))
		{
			const FFlintPoint A=S.At(D);
			const FVector P=Ground(A,Side*Range(5.93,7.47));
			if (!Free(P)) continue;
			const bool bFlowers=FMath::Sin(.244*D+Side)>.67 && Stream.FRand()<.44;
			Place(Grass[bFlowers ? (FMath::Sin(.051*D)>0. ? 1 : 2) : 0],P,Range(.49,1.15));
			++Tufts;
		}
	}
	// Back the river, transmission corridor and farm fields with shelter belts.
	// Keep the horizon visible through a break in the trees near High Bluff.
	auto WoodLine=[&](FVector A, FVector B)
	{
		const double Length=(B-A).Size();
		for (double D=0.;D<Length;D+=Range(3.,6.5))
		{
			const FVector P=FMath::Lerp(A,B,D/Length)+FVector(Range(-6.,6.),Range(-6.,6.),-.4);
			if (!Free(P) || S.RoadDistance(P)<64.) continue;
			Place(FarTrees[Stream.RandRange(0,2)],P,Range(.68,1.5));
			++Distant;
		}
	};
	for (double Side : {-1.,1.})
	{
		WoodLine({Side*69.,-650.,0.},{Side*69.,2070.,0.});
		WoodLine({-1470.,Side*165.,0.},{-160.,Side*165.,0.});
		WoodLine({-1470.,1450.+Side*215.,0.},{-160.,1450.+Side*215.,0.});
		WoodLine({-1740.+Side*200.,50.,0.},{-1740.+Side*200.,1400.,0.});
		WoodLine({970.,1730.+Side*60.,0.},{1760.,1730.+Side*60.,0.});
	}
	UE_LOG(LogTemp,Display,TEXT("Valley groves close=%d distant=%d brush=%d tufts=%d"),Close,Distant,Brush,Tufts);
}

namespace CountyGroves
{
	using namespace ValleyGroves;

	// Add basal flares, forks and low lateral growth to the open-grown hardwoods.
	// Keep the bottom of each branch connected even on the downhill side of a cut.
	void Woodland(FNursery& Plants)
	{
		for (int32 Kind=0; Kind<3; ++Kind)
		{
			auto& Tree=Plants.NearTrees[Kind];
			const FLinearColor Shade=Leaves[Kind]*.68f;
			for (int32 I=0; I<5; ++I)
			{
				const FVector D=Horizontal(I*2.39996);
				Tree.Wood(D*.58-Up*.67,Up*Tree.Range(.66,1.54),.23,.12,5);
				const FVector Fork=Up*(1.65+.57*I)+D*.06;
				const FVector Elbow=Fork+D*Tree.Range(.61,1.09)+Up*Tree.Range(.73,1.26);
				const FVector Tip=Elbow+D*Tree.Range(.86,1.89)+Up*Tree.Range(.45,1.79);
				Tree.Wood(Fork,Elbow,.135,.081,5);
				Tree.Wood(Elbow,Tip,.085,.025,4);
				Tree.Crown(Tip,Tree.Range(1.21,1.86),Tree.Range(1.19,1.52),Shade,18);
			}
			Plants.FarTrees[Kind].Crown(Up*(Kind==0 ? 5.6 : 6.9),4.1,3.6,Shade,7);
		}
	}

	// Dogwoods fill the space between the brambles and the overhead canopy.
	void Understory(FPlant& Tree)
	{
		Tree.Wood(-Up*.53,Up*2.32,.103,.041,5);
		for (int32 I=0; I<8; ++I)
		{
			const FVector D=Horizontal(I*2.39996);
			const FVector Fork=Up*(.46+.24*I);
			const FVector Tip=Fork+D*(1.59-.17*I)+Up*Tree.Range(.76,1.61);
			Tree.Wood(Fork,Tip,.056,.012,3);
			Tree.Crown(Tip,Tree.Range(1.,1.81),Tree.Range(.62,1.05),
				FLinearColor(.083f,.165f,.046f)*float(.61+.09*I),14);
		}
	}

	// The hillside layer is visible across ravines. Offset rounded, uneven crowns
	// so they interleave from the side as well as when looking down from a ridge.
	void Silhouette(FPlant& Tree,int32 Kind)
	{
		const bool bPine=Kind==2;
		const FLinearColor Hue=bPine ? FLinearColor(.041f,.109f,.053f) : Leaves[Kind];
		Tree.Wood(-Up,Up*12.,.38,.124,3);
		for (int32 I=0;I<5;++I)
		{
			const double R=bPine ? 5.3-I*.82 : Tree.Range(4.6,6.1);
			const double Offset=bPine ? .43 : I==4 ? .8 : Tree.Range(2.9,4.45);
			const FVector Center=Up*(6.5+I*(bPine ? 2.75 : 1.74))+Horizontal(I*2.4)*Offset;
			const double Height=bPine ? 3.9 : Tree.Range(3.6,5.3);
			Tree.Crown(Center,R,Height,Hue*float(.54+I*.14),6);
		}
	}

	// All distances are in local metres. Branches, pendulous leaf sprays and
	// folded blades share the two-sided foliage material. No camera billboards.
	// A central fold catches skylight independently on either side of a spray.
	void Spray(FPlant& Tree,FVector Root,FVector Tip,FVector Wing,FLinearColor Color)
	{
		const FVector Mid=FMath::Lerp(Root,Tip,.51)+Up*(Wing.Size()*.29);
		const FVector Ridge=Mid+Up*(Wing.Size()*.27);
		Tree.Triangle(Root,Mid+Wing,Ridge,Color*.79f,1.11f);
		Tree.Triangle(Ridge,Mid+Wing,Tip,Color,1.14f);
		Tree.Triangle(Root,Ridge,Mid-Wing,Color*.69f,1.08f);
		Tree.Triangle(Mid-Wing,Ridge,Tip,Color*.94f,1.26f);
	}

	// Atlas tiles run left to right, top to bottom. Negative alpha tags are
	// unpacked into UVs before the transient mesh is submitted to Unreal.
	void Bough(FPlant& Tree,FVector Root,FVector Tip,FVector Wing,int32 Kind,FLinearColor Color)
	{
		const FVector A=Root-Wing,B=Root+Wing,C=Tip+Wing,D=Tip-Wing;
		const float Tag=-1.f-4.f*Kind;
		auto Point=[&](FVector P,int32 Corner,float Light)
		{
			Tree.Points.Add(P);
			FLinearColor Shade=Color*Light;
			Shade.A=Tag-Corner;
			Tree.Colors.Add(Shade);
		};
		if (Tree.bFolded)
		{
			// Bend both wings along the photographed stem. Markers +16 and +18
			// address the middle of the root and tip edges of this atlas tile.
			// Root remains on the supporting limb and the texture stays continuous.
			const FVector Along=Tip-Root;
			const FVector Arch=Wing.Cross(Along).GetSafeNormal()*Wing.Size();
			const bool bGrass=Kind==3;
			const FVector Heel=Root+Arch*(bGrass ? .33 : .19);
			const FVector Curl=Tip+Arch*(bGrass ? .58 : .48)-Along*(bGrass ? .15 : .09);
			const FVector Bottom=Wing*(bGrass ? .63 : .82);
			const FVector End=Wing*(bGrass ? .94 : .91);
			Point(Heel-Bottom,0,.53f); Point(Root,16,.64f); Point(Tip,18,1.18f);
			Point(Heel-Bottom,0,.53f); Point(Tip,18,1.18f); Point(Curl-End,3,.95f);
			Point(Root,16,.64f); Point(Heel+Bottom,1,.49f); Point(Curl+End,2,1.04f);
			Point(Root,16,.64f); Point(Curl+End,2,1.04f); Point(Tip,18,1.18f);
			return;
		}
		Point(A,0,.59f); Point(B,1,.59f); Point(C,2,1.13f);
		Point(A,0,.59f); Point(C,2,1.13f); Point(D,3,1.13f);
	}

	void Cluster(FPlant& Tree,FVector Center,double Radius,double Height,FLinearColor Hue,int32 Shoots)
	{
		const FLinearColor Tint(FMath::Min(.98f,Hue.R*6.9f),FMath::Min(.95f,Hue.G*4.36f),FMath::Min(.88f,Hue.B*11.9f));
		const double Azimuth=Tree.Range(0.,6.28);
		const int32 Count=Shoots>=18 ? (2*Shoots)/3 : Shoots>=12 ? 10 : Shoots>=8 ? 7 : 6;
		for (int32 I=0;I<Count;++I)
		{
			const FVector D=Horizontal(Azimuth+I*2.39996);
			const FVector L(-D.Y,D.X,0.);
			const double Z=(I+Tree.Range(.15,.85))/Count;
			const FVector Ray=D*(Radius*Tree.Range(.76,1.26)*(1.-.43*Z))+Up*(Height*(1.82*Z-.61));
			const FVector Axis=Ray.GetSafeNormal();
			const double Tilt=Tree.Range(-1.21,1.21);
			const FVector Wing=(L*FMath::Cos(Tilt)+Axis.Cross(L)*FMath::Sin(Tilt))*Radius*Tree.Range(.45,.72);
			const FVector End=Center+Ray;
			Bough(Tree,Center-Ray*.52,End,Wing,I%2,Tint*float(Tree.Range(.76,1.28)*(.75+.36*Z)));
			if (Shoots>=12 && I%2==0)
				Bough(Tree,Center,End+Wing*.62,Axis.Cross(Wing)*.74,1,Tint);
		}
	}

	// A shared crown under the atlas-cut sprays holds its shape when mip
	// filtering removes small leaves. Both rings share their exact vertices
	// across adjacent faces for smooth canopy normals in FFlintScene::Plant.
	// The central peak is offset so the slope and silhouette vary with yaw.
	void CrownShell(FPlant& Tree,int32 Kind,bool bRidge)
	{
		const bool bPine=Kind==2;
		const FLinearColor Palette[]={{.039f,.079f,.021f},{.050f,.091f,.028f},{.027f,.059f,.027f}};
		const FLinearColor Hue=Palette[Kind];
		const double Radius=bRidge ? 15.6 : bPine ? 4.54 : Kind==0 ? 6.12 : 5.16;
		const double Height=bRidge ? 14.1 : bPine ? 18.7 : Kind==0 ? 14.4 : 16.4;
		const double Base=bRidge ? -7. : 3.6;
		const FVector Peak=Up*Height+Horizontal(Tree.Range(0.,6.28))*Radius*(bPine ? .06 : .20);
		const FVector Foot=Up*Base;
		constexpr int32 Sides=7;
		FVector Belt[Sides], Shoulder[Sides];
		const double Step=2.*UE_DOUBLE_PI/Sides;
		const double Taper=bPine ? .43 : Kind==0 ? .80 : .66;
		const double Lift=bRidge ? 6.2 : bPine ? 7.4 : 8.3;
		for (int32 I=0;I<Sides;++I)
		{
			const double Theta=Step*(I+Tree.Range(-.13,.13));
			Belt[I]=Horizontal(Theta)*Radius*Tree.Range(.83,1.13)+Up*(Lift+Tree.Range(-1.45,1.31));
			const FVector D=Horizontal(Theta+.34*Step);
			Shoulder[I]=D*Radius*Taper*Tree.Range(.79,1.12)+Up*Height*Tree.Range(.71,.93);
			// Short irregular sprays decorate the outline. Keep their roots
			// inside the crown so no free-standing sheets project above it.
			const FVector Anchor=FMath::Lerp(Belt[I],Shoulder[I],Tree.Range(.0,.55));
			const FVector Tip=Shoulder[I]+D*Radius*Tree.Range(.20,.53)+Up*Tree.Range(.64,bRidge ? 3.4 : 2.1);
			const FVector Wing=FVector(-D.Y,D.X,Tree.Range(-.54,.54))*Radius*Tree.Range(.28,.50);
			const FLinearColor LeavesTint=bPine ? FLinearColor(.32f,.49f,.32f) : FLinearColor(.46f,.54f,.30f);
			Bough(Tree,Anchor*.82,Tip,Wing,bPine ? 2 : I%2,LeavesTint*float(Tree.Range(.68,.94)));
		}
		auto Vertex=[&](const FVector& P)
		{
			// Height-dependent occlusion, with a continuous tint across triangle edges.
			const float Light=float(.34+.81*FMath::SmoothStep(Base,Height,P.Z));
			FLinearColor Tint=Hue*Light;
			Tint.A=.32f; // solid foliage, no atlas masking
			Tree.Points.Add(P);
			Tree.Colors.Add(Tint);
		};
		for (int32 I=0;I<Sides;++I)
		{
			const int32 J=(I+1)%Sides;
			Vertex(Belt[J]); Vertex(Belt[I]); Vertex(Foot);
			Vertex(Belt[I]); Vertex(Belt[J]); Vertex(Shoulder[I]);
			Vertex(Shoulder[I]); Vertex(Belt[J]); Vertex(Shoulder[J]);
			Vertex(Shoulder[I]); Vertex(Shoulder[J]); Vertex(Peak);
		}
	}

	void Horizon(FPlant& Tree,int32 Kind)
	{
		Tree.Wood(-Up,Up*9.,.38,.124,3);
		for (auto& Color : Tree.Colors) Color.A=0.f; // bark
		CrownShell(Tree,Kind,false);
	}

	void OuterForest(FFlintScene& S,const FCounty& Map)
	{
		FPlant Ridge[]={FPlant(TEXT("CountyCanopyRidgeOak"),1601),FPlant(TEXT("CountyCanopyRidgePine"),1602),
			FPlant(TEXT("CountyCanopyRidgeGum"),1603)};
		CrownShell(Ridge[0],0,true);
		CrownShell(Ridge[1],2,true);
		CrownShell(Ridge[2],1,true);
		FRandomStream Stream(161909);
		int32 Stands=0;
		// Distance beyond the detailed forest in metres. Overlap the two
		// layers, then thin the outermost stands before the camera cull.
		constexpr double Spacing=34.;
		for (double Y=-7700.;Y<8300.;Y+=Spacing)
		for (double X=-8600.;X<10300.;X+=Spacing)
		{
			FVector P(X+Spacing*Stream.FRand(),Y+Spacing*Stream.FRand(),0.);
			const double DX=FMath::Abs(P.X-850.)-4550.;
			const double DY=FMath::Abs(P.Y-300.)-3100.;
			const double Edge=FMath::Max(DX,DY);
			if (Edge< -195. || Edge>4600. || FMath::Abs(P.X)<71.) continue;
			P.Z=Map.Ground(P);
			if (P.Z<4.) continue;
			const double Cover=County::ForestCover(P);
			const double Height=FMath::SmoothStep(9.,73.,P.Z);
			const double Weight=FMath::SmoothStep(-195.,-10.,Edge)*(1.-FMath::SmoothStep(3620.,4600.,Edge));
			if (Stream.FRand()>Weight*(.13+.51*Cover+.36*Height)) continue;
			const double Phase=FMath::PerlinNoise2D(FVector2D(P.X/176.,P.Y/196.));
			const FPlant& Model=Ridge[Phase+Stream.FRand()*.6>.51 ? 1 : (Stream.FRand()<.67 ? 0 : 2)];
			// Match the surrounding slope over a crown radius. Slanting the
			// broad base prevents a bright floating edge on the downhill side.
			const FVector E(12.,0.,0.), N(0.,12.,0.);
			const FVector Normal(Map.Ground(P-E)-Map.Ground(P+E),Map.Ground(P-N)-Map.Ground(P+N),24.);
			const FRotator Facing=FRotationMatrix::MakeFromZX(Normal.GetSafeNormal(),Horizontal(Stream.FRand()*6.28)).Rotator();
			const double Spread=Stream.FRandRange(.86f,1.39f);
			const FVector Scale(Spread,Spread*Stream.FRandRange(.77f,1.31f),Stream.FRandRange(.72f,1.26f));
			S.Plant(Model.Name,FTransform(Facing,P,Scale),Model.Points,Model.Colors);
			++Stands;
		}
		UE_LOG(LogTemp,Display,TEXT("County outer forest stands=%d"),Stands);
	}

	// Oak, sweetgum and pale river sycamore. Break the central trunk at
	// several heights and grow successive limbs from those exact segments.
	void Hardwood(FPlant& Tree,int32 Kind,bool bNear,bool bShow,bool bOpen=false)
	{
		// The open-grown trees fork lower and spread laterally. Woodland
		// variants have a longer central leader and a tighter upper crown.
		constexpr double Spread[]={5.5,3.4,4.78}, Tall[]={13.,16.6,15.};
		const FLinearColor Tints[]={{.073f,.137f,.035f},{.047f,.111f,.038f},{.098f,.162f,.048f}};
		const FLinearColor Hue=Tints[Kind]*(bOpen ? 1.04f : .94f);
		const double Leader=Tall[Kind]*(bOpen ? .84 : 1.03);
		const double ForkM=bOpen ? 2.68 : 3.65;
		const FVector Lean=Horizontal(Tree.Range(0.,6.28))*Tree.Range(.28,bOpen ? 1.37 : .87);
		const int32 Limbs=bNear ? 14 : 9;
		const double Flare=Kind==1 ? .29 : .42;
		FVector Stem(0.,0.,-.7);
		double Radius=Flare;
		for (int32 I=0;I<=Limbs;++I)
		{
			const double T=double(I)/Limbs;
			const double Width=Flare*(.81-T*.73);
			const FVector Offset=Horizontal(2.4*I)*Tree.Range(.04,.23);
			const FVector Pivot=Up*FMath::Lerp(ForkM,Leader,T)+Offset+Lean*(T*T);
			if (Kind==2) Tree.WoodColor=FMath::Lerp(Bark,FLinearColor(.38f,.344f,.27f),float(.17+.79*T));
			Tree.Wood(Stem,Pivot,Radius,Width,bNear ? 9 : 4);
			if (!I && bNear)
			{
				for (int32 Root=0;Root<7;++Root)
				{
					const FVector D=Horizontal(2.4*Root);
					Tree.Wood(D*Tree.Range(.47,.97)-Up*.61,FMath::Lerp(Stem,Pivot,Tree.Range(.28,.51)),.19,.075,4);
				}
			}
			Stem=Pivot;
			Radius=Width;
			const FVector D=Horizontal(I*2.39996+Tree.Range(-.43,.43));
			const FVector Across(-D.Y,D.X,0.);
			const double Profile=bOpen ? 1.06-.61*T*T : .83+.17*FMath::Sin(T*5.)-.42*T*T;
			const double Reach=Spread[Kind]*Profile*Tree.Range(.68,1.03);
			const FVector Elbow=Pivot+D*(.46*Reach)+Up*Tree.Range(.74,bOpen ? 1.39 : 1.96);
			const FVector End=Elbow+D*(.54*Reach)+Across*Tree.Range(-.56,.56)+Up*Tree.Range(.36,1.51);
			const FLinearColor Color=Hue*float(.70+.47*T);
			if (bNear)
			{
				Tree.Wood(Pivot,Elbow,.47*Width,.29*Width,5);
				Tree.Wood(Elbow,End,.29*Width,.018,4);
				for (double Side : {-1.,1.})
				{
					const FVector Fork=Elbow+D*Tree.Range(.31,1.1)+Across*Side*Tree.Range(.91,1.91)+Up*Tree.Range(.57,2.3);
					Tree.Wood(Elbow,Fork,.17*Width,.014,3);
					Cluster(Tree,Fork,Tree.Range(1.44,2.11),Tree.Range(1.24,1.81),Color,bShow ? 18 : 12);
				}
				Cluster(Tree,End,Tree.Range(1.93,2.45),Tree.Range(1.45,2.52),Color,bShow ? 21 : 14);
			}
			else
			{
				Tree.Wood(Pivot,End,.36*Width,.021,3);
				// Keep atlas sprays smaller along the top edge. A handful
				// of short shoots hide the straight edges in field silhouettes.
				Cluster(Tree,End,Tree.Range(2.41,3.38),Tree.Range(1.98,2.84),Color,9);
				if (I%2==0)
				{
					const FVector Fork=FMath::Lerp(Pivot,End,.68)+Across*Tree.Range(-1.7,1.7)+Up*1.32;
					Cluster(Tree,Fork,1.46,1.51,Color*.91f,6);
				}
			}
		}
		Cluster(Tree,Stem+Up*1.92,Spread[Kind]*.61,2.64,Hue*1.19f,bNear ? 17 : 9);
	}

	void Loblolly(FPlant& Tree,bool bNear)
	{
		const FVector Crown(.39,.09,18.3);
		Tree.Wood(-Up*.75,Crown,.29,.07,bNear ? 8 : 4);
		const int32 Whorls=bNear ? 16 : 10;
		for (int32 I=0;I<Whorls;++I)
		{
			const double T=double(I)/Whorls;
			for (int32 J=0;J<(bNear ? 6 : 4);++J)
			{
				const FVector Root=Crown*(.30+.69*T+Tree.Range(-.018,.018));
				const FVector D=Horizontal(I*1.31+J*2.4+Tree.Range(-.38,.38)), Across(-D.Y,D.X,0.);
				const double Length=(4.05-3.37*T)*Tree.Range(.61,1.16);
				const FVector End=Root+D*Length+Up*Tree.Range(-.27,1.09);
				const FLinearColor Needles=FLinearColor(.032f,.084f,.04f)*float(Tree.Range(.7,1.32)+.28*T);
				if (bNear) Tree.Wood(Root,End,.06,.016,3);
				for (int32 K=0;K<(bNear ? 6 : 4);++K)
				{
					const FVector Base=FMath::Lerp(Root,End,K*(bNear ? .15 : .21));
					const FVector Tip=Base+(D*.45+Across*Tree.Range(-.35,.35))*Length+Up*Tree.Range(.61,1.32);
					Bough(Tree,Base,Tip,Across*(.23*Length)+Up*Tree.Range(-.35,.36),2,Needles*6.8f);
				}
			}
		}
		for (int32 I=0;I<5;++I)
			Bough(Tree,Crown-Up*.72,Crown+Up*1.58+Horizontal(I)*.84,Horizontal(I+1.57)*.75,2,{.38f,.74f,.35f});
	}

	void Thicket(FPlant& Tree,int32 Kind)
	{
		const bool bSapling=Kind==2;
		const FLinearColor Hue=Kind==0 ? FLinearColor(.098f,.17f,.035f) : FLinearColor(.039f,.109f,.027f);
		if (bSapling) Tree.Wood(-Up*.61,Up*2.54,.091,.04,5);
		for (int32 I=0;I<8;++I)
		{
			const FVector D=Horizontal(2.4*I);
			const FVector Start=Up*(bSapling ? .5+.28*I : -.41);
			const FVector End=Start+D*Tree.Range(.47,bSapling ? 1.94 : 1.)+Up*Tree.Range(.84,1.62);
			Tree.Wood(Start,End,.032,.012,3);
			Cluster(Tree,End,Tree.Range(.61,1.03)*(bSapling ? 1.6 : 1.),Tree.Range(.42,.82),
				Hue*float(Tree.Range(.69,1.23)),bSapling ? 12 : 7);
		}
	}

	void Verge(FPlant& Tree,int32 Kind,bool bShow)
	{
		Tree.bFolded=bShow;
		for (int32 I=0;I<(bShow ? 10 : 4);++I)
		{
			const FVector Side=Horizontal(2.4*I);
			if (bShow)
			{
				// Tufts fan from individual crowns. Shorter, narrower outer blades
				// break up both the silhouette and the edge against the gravel.
				const FVector D(-Side.Y,Side.X,0.);
				const double Radius=Tree.Range(.025,.52);
				const FVector Foot=D*Radius-Up*.113;
				const double Height=Tree.Range(.28,.55)-Radius*.15;
				const FVector Tip=Foot+D*Tree.Range(.056,.21)+Up*Height;
				const FLinearColor Hue=Kind==2 ? FLinearColor(.79f,.66f,.25f) : FLinearColor(.61f,.71f,.38f);
				Bough(Tree,Foot,Tip,Side*Tree.Range(.265,.445),3,Hue*float(Tree.Range(.66,1.1)));
				continue;
			}
			const FVector Root=Side*Tree.Range(.04,.48)-Up*.059;
			Bough(Tree,Root,Root+FVector(-Side.Y,Side.X,0.)*.133+Up*Tree.Range(.31,.53),
				Side*Tree.Range(.58,.91),3,{.69f,.72f,.31f});
		}
		const FLinearColor Leaf=Kind==2 ? FLinearColor(.192f,.215f,.044f) : FLinearColor(.096f,.159f,.028f);
		// Bent ribbons have a wide dark base and a finer, sunlit tip. Cluster
		// the blades around individual crowns and let the seed heads stand above.
		for (int32 I=0;I<(bShow ? 8 : 6);++I)
		{
			const FVector Root=Horizontal(I*2.4)*Tree.Range(.04,.68)-Up*.061;
			const double Height=Tree.Range(.21,.49);
			for (int32 J=0;J<5;++J)
			{
				const FVector D=Horizontal(J*2.4+I);
				const FVector Wing=FVector(-D.Y,D.X,0.)*(bShow ? Tree.Range(.003,.009) : Tree.Range(.009,.026));
				const FVector Mid=Root+D*.074+Up*(Height*.61);
				const FVector Tip=Mid+D*Tree.Range(.041,.24)+Up*Height*Tree.Range(-.09,.61);
				const FLinearColor Color=Leaf*float(bShow ? Tree.Range(1.11,1.83) : Tree.Range(.65,1.29));
				Tree.Triangle(Root-Wing,Root+Wing,Mid+Wing,Color*.46f,1.83f);
				Tree.Triangle(Root-Wing,Mid+Wing,Mid-Wing,Color*.63f,1.31f);
				Tree.Triangle(Mid-Wing,Mid+Wing,Tip,Color*.85f,1.66f);
			}
			if (I%3) continue;
			const FVector Stem=Root+Up*Tree.Range(.5,.74)+Horizontal(I)*.094;
			const FVector Width=bShow ? FVector(.002,.003,0.) : FVector(.005,.006,0.);
			Tree.Triangle(Root-Width,Root+Width,Stem,Leaf,1.3f);
			if (!Kind)
			{
				Spray(Tree,Stem-Up*.04,Stem+Up*.117+Horizontal(I)*.048,Width*1.9,{.38f,.32f,.105f});
				continue;
			}
			const FLinearColor Petal=Kind==1 ? FLinearColor(.91f,.865f,.69f) : FLinearColor(.82f,.47f,.042f);
			for (int32 J=0;J<8;++J)
			{
				const FVector D=Horizontal(J*UE_DOUBLE_PI*.25);
				const FVector Side(-D.Y*.012,D.X*.012,0.);
				Tree.Triangle(Stem,Stem+D*.046+Side,Stem+D*.046-Side+Up*.01,Petal);
				Tree.Triangle(Stem+D*.011,Stem+Horizontal((J+1)*UE_DOUBLE_PI*.25)*.011,
					Stem+Up*.014,Kind==1 ? FLinearColor(.62f,.36f,.025f) : FLinearColor(.117f,.049f,.012f));
			}
		}
	}

	// Arching fronds with individual tapered pairs of leaflets. Vary the
	// lateral droop and cant so they catch sky light at different angles.
	void BrakeFern(FPlant& Plant)
	{
		for (int32 I=0;I<8;++I)
		{
			const FVector D=Horizontal(I*2.4+Plant.Range(-.21,.21));
			const FVector Side(-D.Y,D.X,0.);
			const double Length=Plant.Range(.46,.84);
			const double Spread=Plant.Range(.62,1.02);
			const double Cant=Plant.Range(-.31,.31);
			const FLinearColor Tint=FLinearColor(.092f,.166f,.046f)*float(Plant.Range(.65,1.13));
			auto At=[&](double T)
			{
				return (D*Spread*T*T+Up*(1.9*T-(.8+.56*Spread)*T*T))*Length-Up*.052;
			};
			FVector P=At(0.);
			for (int32 J=1;J<=10;++J)
			{
				const double T=J*.10;
				const FVector Q=At(T);
				const FVector Width=Side*(.0055-.003*T);
				const FLinearColor Color=Tint*float(.69+T*.62);
				Plant.Triangle(P-Width,P+Width,Q+Width,Color);
				Plant.Triangle(P-Width,Q+Width,Q-Width,Color);
				if (J>1)
				{
					const double Reach=Length*(.045+.171*FMath::Sin(UE_DOUBLE_PI*(T-.04)));
					for (double Sign : {-1.,1.})
					{
						const FVector A=FMath::Lerp(P,Q,Sign>0. ? .22 : .05);
						const FVector Tip=A+(Side*Sign+D*(.37+.28*T)+Up*(Sign*Cant-.21))*Reach;
						const FVector Left=A+(Q-P)*.54;
						const FVector Curl=FMath::Lerp(Left,Tip,.48)+D*.019+Up*.018;
						Plant.Triangle(A,Left,Curl,Color,1.13f);
						Plant.Triangle(A,Curl,Tip,Color,1.06f);
					}
				}
				P=Q;
			}
		}
	}

	void Fern(FPlant& Plant)
	{
		for (int32 I=0;I<10;++I)
		{
			const FVector D=Horizontal(I*2.4), Side(-D.Y,D.X,0.);
			const double Reach=Plant.Range(.48,.89);
			FVector P=-Up*.097;
			for (int32 J=1;J<=8;++J)
			{
				const double T=J/8.;
				const FVector Q=D*(T*T*Reach)+Up*(Reach*(1.7*T-1.13*T*T));
				const FLinearColor Color=FLinearColor(.064f,.163f,.028f)*float(.66+T*.56);
				Plant.Triangle(P-Side*.013,P+Side*.013,Q,Color);
				if (J>=2)
					for (double Sign : {-1.,1.})
						Plant.Triangle(P,Q,Q+Side*Sign*(.21-T*.145)+D*.034,Color,1.19f);
				P=Q;
			}
		}
	}

	// Vertex alpha is a material class, constant across each triangle. Core
	// masses retain coverage at distance, thinner sprays get a softer mask.
	void Classify(FPlant& Plant,bool bGrass=false)
	{
		for (int32 I=0;I<Plant.Points.Num();I+=3)
		{
			const FVector A=Plant.Points[I+1]-Plant.Points[I], B=Plant.Points[I+2]-Plant.Points[I];
			if (Plant.Colors[I].A<0.f) continue;
			const double Sq=FMath::Max3(A.SizeSquared(),B.SizeSquared(),(B-A).SizeSquared());
			const auto& Tint=Plant.Colors[I];
			const float Layer=bGrass ? .32f : Tint.G<Tint.R ? 0.f :
				A.Cross(B).SizeSquared()<.13*Sq*Sq ? .68f : 1.f;
			for (int32 J=0;J<3;++J) Plant.Colors[I+J].A=Layer;
		}
	}

	struct FCountyNursery
	{
		FPlant OpenNear[3]={FPlant(TEXT("ValleyTreeOakOpen"),1701),FPlant(TEXT("ValleyTreeGumOpen"),1702),
			FPlant(TEXT("ValleyTreeSycamoreOpen"),1703)};
		FPlant OpenFar[3]={FPlant(TEXT("ValleyTreeFarOakOpen"),1704),FPlant(TEXT("ValleyTreeFarGumOpen"),1705),
			FPlant(TEXT("ValleyTreeFarSycamoreOpen"),1706)};
		FPlant Pine{TEXT("ValleyTreeLoblolly"),501};
		FPlant Bracken{TEXT("ValleyGrassFern"),502};
		FPlant Branch{TEXT("ValleyShrubDeadwood"),503};
		void Grow(FNursery& Plants,FPlant& Sapling,bool bShow)
		{
			Plants.NearTrees[2].Name=FName(TEXT("ValleyTreeSycamore"));
			Plants.FarTrees[2].Name=FName(TEXT("ValleyTreeFarSycamore"));
			for (int32 I=0;I<3;++I)
			{
				Plants.NearTrees[I].bFolded=bShow;
				Hardwood(Plants.NearTrees[I],I,true,bShow);
				Hardwood(Plants.FarTrees[I],I,false,bShow);
				OpenNear[I].bFolded=bShow;
				Hardwood(OpenNear[I],I,true,bShow,true);
				Hardwood(OpenFar[I],I,false,bShow,true);
				Classify(OpenNear[I]);
				Classify(OpenFar[I]);
				Verge(Plants.Grass[I],I,bShow);
				Classify(Plants.NearTrees[I]);
				Classify(Plants.FarTrees[I]);
				Classify(Plants.Grass[I],true);
			}
			for (int32 I=0;I<2;++I)
			{
				Plants.Shrubs[I].bFolded=bShow;
				Thicket(Plants.Shrubs[I],I);
				Classify(Plants.Shrubs[I]);
			}
			Sapling.bFolded=bShow;
			Pine.bFolded=bShow;
			Thicket(Sapling,2);
			Loblolly(Pine,true);
			Plants.Pine.Name=FName(TEXT("ValleyTreeFarLoblolly"));
			Loblolly(Plants.Pine,false);
			if (bShow) BrakeFern(Bracken);
			else Fern(Bracken);
			Branch.Wood({-1.5,0.,.013},{1.29,.18,.071},.149,.091,6);
			Branch.Wood({-.37,.08,.032},{.5,-.69,.22},.066,.023,4);
			Branch.Wood({.26,.11,.054},{1.1,.68,.094},.045,.017,4);
			Classify(Sapling);
			Classify(Pine);
			Classify(Plants.Pine);
			Classify(Bracken,true);
			Classify(Branch);
		}
	};

}

void County::QueueHedgerow(FFlintScene& S,FVector P,double HeightM,double YawDeg)
{
	S.Hedgerow.Emplace(FRotator(0.,YawDeg,0.),P,FVector(HeightM));
}

void County::BuildForest(FFlintScene& S)
{
	using namespace ValleyGroves;
	const auto& Map=FCounty::Get();
	const bool bEnhanced=Enhanced(), bShow=bEnhanced && Showcase();
	FNursery Plants(true,bEnhanced);
	CountyGroves::FCountyNursery Forest;
	FPlant Sapling(TEXT("ValleyShrubDogwood"),823);
	if (bEnhanced) Forest.Grow(Plants,Sapling,bShow);
	else
	{
		CountyGroves::Woodland(Plants);
		CountyGroves::Understory(Sapling);
	}
	FPlant Canopy[]={FPlant(TEXT("CountyCanopyOak"),826),FPlant(TEXT("CountyCanopyGum"),827),
		FPlant(TEXT("CountyCanopyPine"),828)};
	for (int32 I=0; I<3; ++I)
	{
		if (bEnhanced) CountyGroves::Horizon(Canopy[I],I);
		else CountyGroves::Silhouette(Canopy[I],I);
	}
	const bool bMountain=FireTower::Enabled();
	TSet<FIntPoint> Roadside;
	auto MountainCell=[](const FVector& P)
	{
		return FIntPoint(FMath::FloorToInt(P.X/45.),FMath::FloorToInt(P.Y/45.));
	};
	if (bMountain)
	{
		for (const auto& P : FireTower::Data().Samples)
		{
			const FIntPoint Center=MountainCell(FVector(P.X,P.Y,P.Z));
			for (int32 A=-4; A<=4; ++A)
			for (int32 B=-4; B<=4; ++B)
				Roadside.Add(Center+FIntPoint(A,B));
		}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		// Continue detailed roadside species past the QT junction.
		if (FireTower::M6())
		{
			// Retain the reference tree detail mask. Moving a spur across
			// a bin edge must not replace whole stands of untouched trees.
			for (const FIntPoint Center : FireTowerFlora::Nursery().Detail)
			for (int32 A=-3;A<=3;++A)
			for (int32 B=-3;B<=3;++B)
				Roadside.Add(Center+FIntPoint(A,B));
		}
		else if (FireTower::M5())
		for (const auto& P : FireTower::Spur().Samples)
		{
			const FIntPoint Center=MountainCell(FVector(P.X,P.Y,P.Z));
			for (int32 A=-3;A<=3;++A)
			for (int32 B=-3;B<=3;++B)
				Roadside.Add(Center+FIntPoint(A,B));
		}
#endif
	}
	for (int32 Slot=0;Slot<S.Hedgerow.Num();++Slot)
	{
		const FTransform& Site=S.Hedgerow[Slot];
		int32 I=Slot;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (FireTower::M6() && FireTowerFlora::Nursery().Species.IsValidIndex(Slot))
			I=FireTowerFlora::Nursery().Species[Slot];
#endif
		const double H=Site.GetScale3D().Z;
		// Mountain planting queues sub-metre tufts with their surface normal,
		// 1–4 m understory and full-size trees. Reuse the county nursery.
		const bool bTuft=bMountain && H<1.;
		const FPlant& Model=bTuft ? (bEnhanced && I%4==0 ? Forest.Bracken : Plants.Grass[I%17==0 ? 1 : 0]) :
			H<4. ? Sapling : !bMountain ? Plants.FarTrees[I%3] :
			!Roadside.Contains(MountainCell(Site.GetLocation())) ? Canopy[I%3] :
			I%7==0 ? Plants.Pine : I%2 ? Plants.NearTrees[I%3] : Plants.FarTrees[I%3];
		const double Size=bTuft ? H : H/(H<4. ? 4.3 : 18.);
		if (!bMountain && Works::Clear(Site.GetLocation(),5.)) continue;
		if (H>=6.) S.Obstacle(Site.GetLocation()+Up*(1.8*Size),FVector(.49,.49,4.2)*Size,0.,ECountyLayer::Wood);
		S.Plant(Model.Name,FTransform(Site.GetRotation(),Site.GetLocation(),FVector(Size)),Model.Points,Model.Colors);
	}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	if (FireTower::M6()) FireTowerFlora::Nursery().Clear();
#endif
	if (bMountain) return;
	FRandomStream Stream(705377);
	// A separate stream leaves the other planting, sign clearances and
	// placement caps untouched when the number of tree variants changes.
	FRandomStream Habit(170701);
	// Clearance() searches only the nearby simulation cells. Rasterize a wider
	// corridor for the line of sight across fields and down into the valley.
	auto Cell=[](const FVector& P){return FIntPoint(FMath::FloorToInt(P.X/40.),FMath::FloorToInt(P.Y/40.));};
	TSet<FIntPoint> Detailed;
	if (bEnhanced)
	{
		for (const auto& Road : Map.Edges)
		for (double D=0.;D<Road.Length;D+=32.)
		{
			const auto C=Cell(Road.At(D).P);
			for (int32 X=-9;X<=9;++X)
			for (int32 Y=-9;Y<=9;++Y)
				if (X*X+Y*Y<=81) Detailed.Add(C+FIntPoint(X,Y));
		}
	}
	auto Stand=[&](const FVector& Root,int32 Kind)->const FPlant&
	{
		if (!Detailed.Contains(Cell(Root))) return Canopy[Kind];
		return Kind==2 ? Plants.Pine : Forest.OpenFar[Kind];
	};
	auto Range=[&](double A, double B) { return A+(B-A)*Stream.FRand(); };

	// Keep each density cap independent of road order. If a category fills
	// up, later sites can replace earlier ones with equal probability.
	struct FSite
	{
		const FPlant* Model;
		FVector Root;
		double Size;
	};
	struct FBand
	{
		int32 Limit;
		int32 Seen=0;
		TArray<FSite> Sites;
		explicit FBand(int32 Max) : Limit(Max) { Sites.Reserve(Max); }
	};
	// Reserve independent streams for the cosmetic planting. Grass budget
	// and brush variation must never move a solid trunk between profiles.
	FRandomStream GroundCover(169212);
	FBand Close(2900),Far(17200),Brush(16700),Grass(bEnhanced ? 169000 : 52000),Hills(85000);
	// Showcase fills the outer verge without changing other groups' placement or orientation.
	FRandomStream ExtraStream(163490);
	FBand Extra(bShow ? 25500 : 0);
	auto Queue=[&](FBand& Band, const FPlant& Model, FVector P, double Size)
	{
		++Band.Seen;
		if (Band.Sites.Num()<Band.Limit) Band.Sites.Add(FSite{&Model,P,Size});
		else
		{
			const int32 I=(&Band==&Extra ? ExtraStream : Stream).RandRange(0,Band.Seen-1);
			if (I<Band.Limit) Band.Sites[I]={&Model,P,Size};
		}
	};
	auto Dry=[&](const FVector& P)
	{
		// Water stands at -6 m. Leave a bare margin above the high-water line
		// and preserve the transmission easement across the store fields.
		return P.Z>-4. && FMath::Abs(P.X)>48. &&
			!(FMath::Abs(P.X+830.)<24. && FMath::Abs(P.Y-38.)<380.) && !S.Settlement(P);
	};

	for (const auto& Edge : Map.Edges)
	{
		const bool bRidge=Edge.Id==TEXT("NJ") || Edge.Id==TEXT("JD") || Edge.Id==TEXT("SJ");
		const bool bDam=Edge.Id==TEXT("SF");
		const bool bLake=Edge.Id==TEXT("ES");
		const bool bTown=Edge.Id==TEXT("AW") || Edge.Id==TEXT("WH");
		for (double Side : {-1.,1.})
		{
			const double Seed=Range(-10.,10.);
			for (int32 Band=0; Band<8; ++Band)
			{
				if (Band==4) Swap(Stream,GroundCover);
				constexpr double Spacing[]={11.,8.5,8.5,9.,3.9,1.75,8.9,6.1};
				constexpr double From[]={10.,16.,25.,34.,8.,6.22,11.,14.};
				constexpr double To[]={15.,24.,33.,43.,11.5,7.45,22.,38.};
				const double Margin=Band==0 ? 90. : Band==5 ? 24. : 60.;
				for (double D=Margin;D<Edge.Length-Margin;D+=Range(.6,1.4)*(bEnhanced && Band==5 ? .91 : Spacing[Band]))
				{
					const auto A=Edge.At(D);
					const FVector Across=A.R*Side;
					const double Distance=bEnhanced && Band==5 ? Range(6.61,7.77) : Range(From[Band],To[Band]);
					FVector Root=A.P+Across*Distance;
					Root.Z=Map.Ground(Root);
					if (Band!=5)
					{
						// Preserve wide outlooks toward the river from the ridge and
						// keep the tower visible on its final approaches.
						const bool bVista=bRidge && (D<155. || D>Edge.Length-185. ||
							((Across.X<-.32 || (Across.Y>0. && A.P.Y<0.)) && FMath::Sin(.009*D)>.03));
						const bool bShore=Root.Y>1870. && FMath::Abs(Root.X)<1050. &&
							((bDam && Across.Y<-.25) || (bLake && Across.X<-.25));
						if (bVista || bShore) continue;
						const double Patch=.68*FMath::Sin(D*.016+Seed)+.32*FMath::Cos(.052*D-Seed);
						double Density=FMath::Clamp(.21+.77*ForestCover(Root)+.32*Patch,.05,1.);
						if (FMath::Abs(A.P.X)<175.) Density=.94;
						else if (A.P.X<0.) Density*=Patch>.64 ? .92 : .18;
						if (bTown) Density*=.35;
						if (Stream.FRand()>Density) continue;
					}
					if (!Dry(Root)) continue;
					const double Gap=Map.Clearance(Root);
					if (Gap<From[Band]-.1 || Gap>44.) continue;
					const double Grade=Slope(Root);
					if (Grade>.72) continue;
					if (Band==5)
					{
						if (Grade>.32) continue;
						const bool bFlowers=FMath::Sin(.22*D+Seed)>.55 && Stream.FRand()<.45;
						const int32 Variety=bFlowers ? (Root.X<20. ? 2 : 1) : 0;
						if (bEnhanced)
						{
							const double Sun=1.-ForestCover(Root);
							const double Mow=bTown ? .63 : .95+.21*Sun;
							Queue(Grass,Plants.Grass[Variety],Root,Range(.70,1.29)*Mow);
							auto Outer=[&](FRandomStream& SeedStream,FBand& Group,double Offset)
							{
								const double Drift=.51*FMath::Sin(.28*D+Seed)+SeedStream.FRandRange(.45f,1.78f);
								FVector P=Root+Across*(Drift+Offset)+A.T*SeedStream.FRandRange(-1.32f,1.32f);
								P.Z=Map.Ground(P);
								if (Map.Clearance(P)<6.65 || !Dry(P) || Slope(P)>.44) return;
								const bool bFerns=Sun<.47 && SeedStream.FRand()<.51;
								Queue(Group,bFerns ? Forest.Bracken : Plants.Grass[Variety],P,SeedStream.FRandRange(.71f,1.21f)*Mow);
							};
							Outer(Stream,Grass,0.);
							if (bShow && ExtraStream.FRand()<.45) Outer(ExtraStream,Extra,1.41);
						}
						else Queue(Grass,Plants.Grass[Variety],Root-Up*(.45*Grade),Range(.55,1.25));
					}
					else if (Band==4 || Band==7)
					{
						if (bEnhanced && Band==7 && Grade<.12 && Stream.FRand()<.19)
							Queue(Brush,Forest.Branch,Root,Range(.74,1.19));
						else Queue(Brush,Plants.Shrubs[Stream.RandRange(0,1)],Root,Range(.63,bEnhanced && Band==4 ? 1.17 : 1.53));
					}
					else if (Band==6)
						Queue(Brush,Sapling,Root,Range(.67,1.44));
					else
					{
						const bool bBank=FMath::Abs(Root.X)<174.;
						const int32 Kind=bBank && Stream.FRand()<.76 ? 2 : Stream.RandRange(0,2);
						const bool bPine=!bBank && A.P.Z>30. && Stream.FRand()<.18+.13*FMath::Sin(.025*D);
						const bool bOpen=bEnhanced && Habit.FRand()<.76-.54*ForestCover(Root);
						const auto& Tree=bPine ? (bEnhanced && Band==0 ? Forest.Pine : Plants.Pine) :
							bOpen ? (Band==0 ? Forest.OpenNear[Kind] : Forest.OpenFar[Kind]) :
							Band==0 ? Plants.NearTrees[Kind] : Plants.FarTrees[Kind];
						// Lower boughs can reach the rider from the downhill bank.
						const double Spread=Root.Z<A.P.Z-.6 ? 11. : 5.75;
						const double Size=FMath::Min(Range(.75,1.37),(Gap-4.)/Spread);
						if (Size>.61) Queue(Band==0 ? Close : Far,Tree,Root,Size);
					}
				}
			}
			Swap(Stream,GroundCover);
		}
	}
	// Distant hedgerows divide the farms into irregular fields in the west.
	auto Hedgerow=[&](FVector A,FVector B)
	{
		const double Length=FVector::Dist2D(A,B);
		for (double D=0.; D<Length; D+=Range(4.,8.))
		{
			FVector P=FMath::Lerp(A,B,D/Length)+FVector(Range(-5.,5.),Range(-5.,5.),0.);
			P.Z=Map.Ground(P);
			if (!Dry(P) || Map.Clearance(P)<45. || Slope(P)>.56) continue;
			const auto& Species=bEnhanced && Habit.FRand()<.67f ? Forest.OpenFar : Plants.FarTrees;
			Queue(Far,Species[Stream.RandRange(0,2)],P,Range(.72,1.34));
		}
	};
	Hedgerow({-73.,-1950.,0.},{-75.,1880.,0.});
	Hedgerow({74.,-1850.,0.},{82.,1820.,0.});
	Hedgerow({-572.,1940.,0.},{-539.,2530.,0.});
	Hedgerow({571.,2020.,0.},{514.,2550.,0.});
	Hedgerow({-604.,2780.,0.},{-80.,2800.,0.});
	Hedgerow({80.,2800.,0.},{972.,2710.,0.});
	// Frame the high junctions without obscuring a guide board, the
	// inside of a turn or the tower forecourt. Sample every root separately.
	for (const auto& N : Map.Nodes)
	{
		if (N.P.Z<45.) continue;
		for (int32 I=0;I<39;++I)
		{
			const double Angle=I*(2.*UE_DOUBLE_PI/39.)+Range(-.05,.05);
			FVector Root=N.P+Horizontal(Angle)*Range(34.,43.);
			Root.Z=Map.Ground(Root);
			if (!Dry(Root) || Map.Clearance(Root)<17. || Slope(Root)>.61 || FMath::Sin(Angle*3.)<-.7) continue;
			Queue(Far,Plants.FarTrees[Stream.RandRange(0,2)],Root,Range(.8,1.28));
			Queue(Brush,Plants.Shrubs[0],Root,Range(.94,1.64));
		}
	}
	for (double X : {-3170.,-2450.,-1690.,-920.})
		Hedgerow({X,-1220.,0.},{X+235.,2180.,0.});
	for (double Y : {-825.,-198.,520.,1240.,1910.})
		Hedgerow({-3200.,Y,0.},{-115.,Y+76.,0.});

	// Beyond the detailed verges, use the same cover field as the terrain.
	// Jitter both coordinates so lines of trees don't follow the terrain grid.
	// A second scale of variation keeps pines in stands along the high ridges.
	constexpr double Step=16.;
	for (double Y=-2800.;Y<3400.;Y+=Step)
	for (double X=-3700.;X<5400.;X+=Step)
	{
		FVector P(X+Range(0.,Step),Y+Range(0.,Step),0.);
		P.Z=Map.Ground(P);
		const double Density=ForestCover(P);
		const bool bRiver=FMath::Abs(P.X)<185.;
		const double Chance=bRiver ? .8 : P.X<0. ? Density*Density*.55 : Density;
		if (Stream.FRand()>=Chance) continue;
		const double Gap=Map.Clearance(P);
		if (Gap<45. || !Dry(P)) continue;
		const double Grade=Slope(P);
		if (Grade>.77) continue;
		const double PinePatch=FMath::Sin(.012*P.X+.023*P.Y)+FMath::Sin(.025*P.X-.003*P.Y);
		const bool bPine=P.X>100. && P.Z>15. && Stream.FRand()<.24+.23*PinePatch;
		const int32 Kind=bPine ? 2 : Stream.RandRange(0,1);
		const double Size=Range(.86,1.54)*(Grade>.45 ? .83 : 1.);
		// Retain full twig silhouettes in gaps visible through the first tree line.
		if (Gap<72.) Queue(Far,bPine ? Plants.Pine : Plants.FarTrees[Kind],P,Size);
		else Queue(Hills,Stand(P,Kind),P,Size);
	}

	if (bEnhanced)
	{
		CountyGroves::OuterForest(S,Map);

		// Maintain woodland continuity between the original individual trees
		// and larger outer stands. A separate stream keeps roadside trees fixed.
		FRandomStream Infill(16952);
		int32 UplandTrees=0;
		for (double Y=-2800.;Y<3400.;Y+=23.)
		for (double X=-3700.;X<5400.;X+=23.)
		{
			FVector Root(X+23.*Infill.FRand(),Y+23.*Infill.FRand(),0.);
			Root.Z=Map.Ground(Root);
			if (Root.Z<23.) continue;
			const double Density=ForestCover(Root);
			// Denser growth on high slopes. Leave breaks on the lower meadows.
			const double Weight=.71*Density+.21*FMath::SmoothStep(40.,145.,Root.Z);
			if (Infill.FRand()>Weight || Map.Clearance(Root)<72. || !Dry(Root)) continue;
			const int32 Kind=Infill.FRand()<.17 ? 2 : Infill.RandRange(0,1);
			const FPlant& Model=Stand(Root,Kind);
			const double Size=Infill.FRandRange(.73f,1.38f);
			const FVector Scale(Size*1.49,Size*1.37,Size);
			S.Plant(Model.Name,FTransform(FRotator(0.,Infill.FRand()*360.,0.),Root,Scale),Model.Points,Model.Colors);
			++UplandTrees;
		}

		// Broken shelterbelts along field boundaries south of the old farms.
		// Soft margins keep the middle of each pasture and spillway views open.
		int32 FieldPlants=0;
		auto FieldMargin=[&](FVector A,FVector B)
		{
			const double Length=FVector::Dist2D(A,B);
			for (double D=0.;D<Length;D+=Infill.FRandRange(4.f,9.f))
			{
				FVector Center=FMath::Lerp(A,B,D/Length);
				const double Cover=FMath::PerlinNoise2D(FVector2D(Center.X/87.,Center.Y/71.));
				if (Cover<-.24) continue;
				Center+=Horizontal(D*.037)*5.;
				for (int32 I=0;I<8;++I)
				{
					const bool bTree=I==0 && Infill.FRand()<.47+.62*Cover;
					const bool bBush=I<4 || Infill.FRand()<.22;
					FVector P=Center+Horizontal(I*2.4+D)*Infill.FRandRange(.4f,bBush ? 4.6f : 9.f);
					P.Z=Map.Ground(P);
					if (!Dry(P) || Map.Clearance(P)<(bTree ? 28. : 13.) || Slope(P)>.21) continue;
					const FPlant& Model=bTree ? Plants.FarTrees[Infill.RandRange(0,2)] :
						bBush ? (Infill.FRand()<.33 ? Sapling : Plants.Shrubs[0]) : Plants.Grass[2];
					const double Size=Infill.FRandRange(.69f,bTree ? 1.24f : 1.58f);
					S.Plant(Model.Name,FTransform(FRotator(0.,Infill.FRand()*360.,0.),P,FVector(Size)),Model.Points,Model.Colors);
					++FieldPlants;
				}
			}
		};
		FieldMargin({-1690.,1950.,0.},{-1620.,2660.,0.});
		FieldMargin({-1635.,2535.,0.},{-615.,2485.,0.});
		FieldMargin({-1110.,2550.,0.},{-1040.,1760.,0.});
		FieldMargin({-1550.,2100.,0.},{-610.,2160.,0.});
		FieldMargin({-1725.,2820.,0.},{-92.,2800.,0.});
		UE_LOG(LogTemp,Display,TEXT("County upland trees=%d field margin plants=%d"),UplandTrees,FieldPlants);

		// Low rambling ground cover. Place in irregular groups on the bank,
		// leaving open field margins, lookouts, driveways and junctions bare.
		FRandomStream Drift(14023);
		FPlant Scrub(TEXT("ValleyShrubBriar"),701);
		Scrub.bFolded=bShow;
		for (int32 I=0;I<9;++I)
		{
			const FVector Across=Horizontal(2.4*I);
			const FVector Base=Across*Scrub.Range(.09,.71)-Up*.18;
			const FVector End=Base+Across*Scrub.Range(.27,.76)+Up*Scrub.Range(.52,1.31);
			const FVector Width(-Across.Y,Across.X,Scrub.Range(-.33,.33));
			CountyGroves::Bough(Scrub,Base,End,Width*.67,I%2,{.48f,.57f,.29f});
		}
		if (bShow)
		{
			// Patches of young sumac and low bramble break up the bare ground
			// between tree trunks. Follow established stands, not the road axis.
			// Keep the tree distribution and other random streams unchanged.
			FRandomStream Growth(15152);
			FPlant Sumac(TEXT("ValleyShrubSumac"),1523);
			Sumac.bFolded=true;
			for (int32 I=0;I<6;++I)
			{
				const FVector D=Horizontal(2.4*I), Side(-D.Y,D.X,0.);
				const FVector Foot=D*Sumac.Range(.031,.27)-Up*.21;
				const FVector Twig=Foot+D*Sumac.Range(.27,.88)+Up*Sumac.Range(.6,1.68);
				Sumac.Wood(Foot,Twig,.026,.009,3);
				for (double Sign : {-1.,1.})
				{
					const FVector Start=FMath::Lerp(Foot,Twig,Sumac.Range(.61,.83));
					const FVector Tip=Twig+D*.54+Side*Sign*.46+Up*Sumac.Range(.08,.41);
					const FLinearColor Hue=FLinearColor(.64f,.53f,.205f)*float(Sumac.Range(.75,1.27));
					CountyGroves::Bough(Sumac,Start,Tip,Side*.46+Up*(Sign*.18),1,Hue);
				}
			}
			CountyGroves::Classify(Sumac);
			int32 Patches=0;
			for (const auto& Site : Far.Sites)
			{
				const FVector P=Site.Root;
				if (P.Z<13. || P.X<0. || ForestCover(P)<.32 || Growth.FRand()>.62f) continue;
				const int32 Count=Growth.RandRange(3,9);
				const double Radius=Growth.FRandRange(3.f,8.f);
				const bool bGold=Growth.FRand()<.27;
				for (int32 J=0;J<Count;++J)
				{
					const FVector Dir=Horizontal(J*2.4+Growth.FRandRange(-.37f,.37f));
					FVector Point=P+Dir*Radius*Growth.FRandRange(.16f,1.07f);
					Point.Z=Map.Ground(Point);
					if (Point.Z<12. || Map.Clearance(Point)<12. || !Dry(Point)) continue;
					const FVector E(.5,0.,0.), N(0.,.5,0.);
					const FVector Normal(Map.Ground(Point-E)-Map.Ground(Point+E),Map.Ground(Point-N)-Map.Ground(Point+N),1.);
					if (Normal.SizeSquared2D()>.52) continue;
					const FPlant& Model=(bGold && J%3!=0) ? Sumac : Scrub;
					const double Size=Growth.FRandRange(.64f,1.35f);
					const FVector Scale(Size*Growth.FRandRange(1.01f,1.5f),Size,Size*Growth.FRandRange(.64f,1.08f));
					const FRotator Facing=FRotationMatrix::MakeFromZX(Normal.GetSafeNormal(),Dir).Rotator();
					S.Plant(Model.Name,FTransform(Facing,Point,Scale),Model.Points,Model.Colors);
					++Patches;
				}
			}
			UE_LOG(LogTemp,Display,TEXT("County Showcase understory=%d"),Patches);
		}
		int32 Thickets=0;
		for (const auto& Edge : Map.Edges)
		{
			for (double Side : {-1.,1.})
			for (double D=48.;D<Edge.Length-48.;D+=Drift.FRandRange(1.8f,5.5f))
			{
				const auto A=Edge.At(D);
				const FVector Center=A.P+A.R*Side*Drift.FRandRange(10.f,28.f);
				const double Cover=ForestCover(Center);
				if (Drift.FRand()>.07+.91*Cover || !Dry(Center)) continue;
				const int32 Count=Drift.RandRange(3,11);
				const double Growth=Drift.FRandRange(.62f,1.41f);
				for (int32 I=0;I<Count;++I)
				{
					FVector Root=Center+Horizontal(I*2.4)*Drift.FRandRange(.13f,6.4f);
					Root.Z=Map.Ground(Root);
					if (!Dry(Root) || Map.Clearance(Root)<8.8 || Slope(Root)>.72) continue;
					const FVector E(.5,0.,0.), N(0.,.5,0.);
					const FVector Normal(Map.Ground(Root-E)-Map.Ground(Root+E),Map.Ground(Root-N)-Map.Ground(Root+N),1.);
					const FRotator Facing=FRotationMatrix::MakeFromZX(Normal.GetSafeNormal(),Horizontal(Drift.FRand()*6.28)).Rotator();
					const double Size=Growth*Drift.FRandRange(.56f,1.67f);
					S.Plant(Scrub.Name,FTransform(Facing,Root,FVector(Size)),Scrub.Points,Scrub.Colors);
					++Thickets;
				}
			}
		}
		// Frame the far end of each parking area with a broken line of
		// hardy shrubs, beyond the access strip and all six parking pads.
		for (const auto& Edge : Map.Edges)
		{
			if (!Edge.bLot) continue;
			for (double D=94.;D<101.;D+=1.4)
			for (double Y=9.;Y<31.;Y+=Drift.FRandRange(.93f,1.8f))
			{
				const auto A=Edge.At(D);
				FVector Site=A.P+A.R*Y;
				Site.Z=Map.Ground(Site);
				if (Site.Z<=-4. || Map.Clearance(Site)<8.5 || Drift.FRand()<.22f) continue;
				const double Size=Drift.FRandRange(.43f,1.21f);
				const auto& Model=D>98. && Drift.FRand()<.17f ? Sapling : Scrub;
				S.Plant(Model.Name,FTransform(FRotator(0.,Drift.FRand()*360.,0.),Site,FVector(Size)),Model.Points,Model.Colors);
			}
		}
		// Follow the actual water plane across the bends, bays and reservoir.
		// Keep open patches of exposed gravel between clumps of willow and cane.
		int32 Wetland=0;
		for (double Y=-2300.;Y<3020.;Y+=2.7)
		for (double X=Y>1750. ? -510. : -99.;X<(Y>1750. ? 510. : 99.);X+=2.7)
		{
			FVector Root(X+Drift.FRandRange(-1.35f,1.35f),Y+Drift.FRandRange(-1.35f,1.35f),0.);
			Root.Z=Map.Ground(Root);
			if (Root.Z < -6.12 || Root.Z > -.18 || Map.Clearance(Root)<10. || S.Settlement(Root)) continue;
			const double Patch=FMath::Sin(.073*X+.125*Y)+FMath::Sin(.135*X-.049*Y);
			if (Drift.FRand()>.66+.35*Patch) continue;
			const bool bWillow=Root.Z>-4.95 && Drift.FRand()<.28;
			const FPlant& Model=bWillow ? Sapling : Scrub;
			const double Size=Drift.FRandRange(.91f,2.08f)*(Root.Z<-5.45 ? .68 : 1.);
			S.Plant(Model.Name,FTransform(FRotator(0.,Drift.FRand()*360.,0.),Root,FVector(Size)),Model.Points,Model.Colors);
			++Wetland;
		}
		UE_LOG(LogTemp,Display,TEXT("County thickets=%d riverbank=%d"),Thickets,Wetland);
	}
	// The ordinary road seeds do not reach the old trailer yard. Short tufts
	// and volunteer flowers follow the outside of the new gravel shoulders,
	// keeping the strips clear for unrestricted riding and measurement.
	if (bEnhanced)
	{
		FRandomStream Meadow(125677);
		int32 Tufts=0;
		for (int32 I=0;I<12000 && Tufts<4600;++I)
		{
			const double X=Meadow.FRandRange(95.f,292.f),Y=Meadow.FRandRange(94.f,683.f);
			const FVector Base=Works::P(X,Y);
			if (!Works::Clear(Base,7.5) || Works::Clear(Base,2.3) || S.Settlement(Base)) continue;
			const int32 Size=Meadow.RandRange(3,7);
			for (int32 J=0;J<Size;++J)
			{
				FVector Root=Base+Horizontal(2.4*J)*Meadow.FRandRange(.14f,1.57f);
				if (Works::Clear(Root,2.12)) continue;
				FVector N;
				double Land;
				if (!TerrainPoint(Root,Land,N) || N.Z<.91) continue;
				Root.Z=Land-.018;
				const auto& Model=Plants.Grass[Meadow.FRand()<.86f ? 0 : Meadow.RandRange(1,2)];
				const double H=Meadow.FRandRange(.32f,.79f);
				const auto Face=FRotationMatrix::MakeFromZX(N,Horizontal(Meadow.FRand()*6.28)).Rotator();
				S.Plant(Model.Name,FTransform(Face,Root,FVector(H*1.3,H*1.2,H)),Model.Points,Model.Colors);
				++Tufts;
			}
		}
	}
	for (const auto* Band : {&Close,&Far,&Brush,&Grass,&Hills,&Extra})
	{
		for (const auto& Site : Band->Sites)
		{
			// Clip the trunk and its blocking core as one. Continue drawing the
			// same random sequence for stands elsewhere in the county.
			const bool bClear=Works::Clear(Site.Root,Band==&Grass || Band==&Extra ? 2. : 5.);
			if (!bClear && (Band==&Close || Band==&Far))
			{
				// Only the lower trunk blocks. Keep leaf clusters, twigs and
				// the background canopy layer out of motorcycle sweeps.
				S.Obstacle(Site.Root+Up*(1.8*Site.Size),FVector(.49,.49,4.2)*Site.Size,0.,ECountyLayer::Wood);
			}
			FRotator Rotation(0.,Range(0.,360.),0.);
			if (bEnhanced && (Band==&Grass || Band==&Extra || Site.Model==&Forest.Branch))
			{
				// Orient wide patches along the bank to avoid levitating blades.
				const FVector P=Site.Root, East(.46,0.,0.), South(0.,.46,0.);
				const FVector N(Map.Ground(P-East)-Map.Ground(P+East),Map.Ground(P-South)-Map.Ground(P+South),.92);
				Rotation=FRotationMatrix::MakeFromZX(N.GetSafeNormal(),Rotation.Vector()).Rotator();
			}
			FVector Scale=FVector(Range(.86,1.12),1.,Range(.83,1.19))*Site.Size;
			if (bEnhanced && Band==&Hills)
			{
				// Let neighboring crowns overlap in broad stands. Vary spread
				// independently of height so views across the valley stay broken up.
				const double Span=1.55+.28*FMath::Sin(.018*Site.Root.X+.037*Site.Root.Y);
				Scale*=FVector(Span,1.54,.93);
			}
			if (!bClear) S.Plant(Site.Model->Name,FTransform(Rotation,Site.Root,Scale),Site.Model->Points,Site.Model->Colors);
		}
	}
	UE_LOG(LogTemp,Display,TEXT("County groves close=%d distant=%d brush=%d tufts=%d canopy=%d"),
		Close.Sites.Num(),Far.Sites.Num(),Brush.Sites.Num(),Grass.Sites.Num()+Extra.Sites.Num(),Hills.Sites.Num());
}
namespace RoadsSigns { bool Obstructs(double X,double Y,double Radius); }
namespace ValleyLand { uint8 Use(double X,double Y); }
#include "SaddleWoods.inl"
