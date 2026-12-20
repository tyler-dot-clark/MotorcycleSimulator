#include "MotorWorks.h"

namespace Works
{
	namespace Site
	{
		constexpr double ApronX=230., ApronY=621., ApronRadius=5.;
		constexpr double BendX=DriveX-BendRadius;
		constexpr double RoadY=720.-1.95;
		constexpr double Shoulder=2.;
		constexpr double CutDepth=.08;
		constexpr double LooseGrip=.66;
		constexpr double FlatEdge=144.5; // halfway between return verge and incline

		struct FDatum
		{
			int32 Edge=FCounty::Get().FindEdge(TEXT("KL"));
			FFlintPoint Frame=FCounty::Get().Edges[Edge].At(64.);
			FVector World(double X,double Y,double Z) const
			{
				return Frame.P-Frame.T*(X-256.)-Frame.R*(Y-720.)+FVector(0.,0.,Z);
			}
			FVector Local(FVector WorldPoint) const
			{
				const FVector V=WorldPoint-Frame.P;
				return {256.-V.Dot(Frame.T),720.-V.Dot(Frame.R),V.Z};
			}
		};
		const FDatum& Datum()
		{
			static const FDatum Data;
			return Data;
		}
		bool Nearby(FVector V)
		{
			return V.X>70. && V.X<315. && V.Y>70. && V.Y<710.;
		}

		// One plan for the mesh, axle probes, body slides, clearing and recovery.
		// Negative values denote the hardstand. The straight's broad entry
		// tapers to return width throughout each half circle.
		double Edge(double X,double Y)
		{
			const double Mid=(StraightX+ReturnX)*.5;
			const double U=X-Mid;
			const double V=Y-FMath::Clamp(Y,NorthY,SouthY);
			const double Radius=FMath::Sqrt(U*U+V*V);
			const double Mix=.5+.5*U/FMath::Max(.001,Radius);
			double D=FMath::Abs(Radius-LoopRadius)-.5*FMath::Lerp(StraightWidth,ReturnWidth,Mix);
			auto Rect=[&](double W,double E,double N,double S)
			{
				D=FMath::Min(D,FMath::Max(FMath::Max(W-X,X-E),FMath::Max(N-Y,Y-S)));
			};
			if (Y<PadN+20. && X>135.)
			{
				const double R=.5*(DownhillX-UphillX);
				const double A=X-(UphillX+R), B=FMath::Min(0.,Y-CrestY);
				D=FMath::Min(D,FMath::Max(Y-PadN,FMath::Abs(FMath::Sqrt(A*A+B*B)-R)-GradeWidth*.5));
			}
			if (Y<PadN-20.) return D;
			Rect(PadW,PadE,PadN,PadS);
			Rect(ReturnX,PadW,530.,542.);
			Rect(ReturnX,PadW,588.,600.);
			Rect(ShopW,ShopE,ApronN,ShopS);
			// A paved bypass lies between the gravel strip and service building.
			Rect(ReturnX-ReturnWidth*.5,ReturnX+ReturnWidth*.5,SouthY,GravelS);
			Rect(ReturnX,208.,GravelN,GravelS);
			Rect(GravelE,208.,PadS,GravelS);
			// The service lane rounds the trees behind the rental shop. End the
			// field one row past the public apron, then crop the mesh to its lip.
			// This preserves the full width at the meeting line.
			const double DX=FMath::Max(0.,X-BendX), DY=FMath::Min(0.,Y-BendY);
			const double Turn=FMath::Abs(FMath::Sqrt(DX*DX+DY*DY)-BendRadius)-.5*DriveWidth;
			return FMath::Min(D,FMath::Max3(Turn,ShopE-X,Y-MouthY-1.));
		}

		// Arc edges are chords on the rendered grid. Sample exactly the same
		// triangle interpolation for plan containment near every boundary.
		double DeckEdge(double X,double Y)
		{
			const double D=Edge(X,Y);
			if (D< -1.5 || D>Shoulder+1.5) return D;
			const double I=FMath::FloorToDouble(X), J=FMath::FloorToDouble(Y);
			const double U=X-I, V=Y-J;
			const double Corner=U>V ? Edge(I+1.,J) : Edge(I,J+1.);
			return Edge(I,J)*(1.-FMath::Max(U,V))+Edge(I+1.,J+1.)*FMath::Min(U,V)+Corner*FMath::Abs(U-V);
		}

		// Cartesian deck sections, two 20 m parabolic vertical curves with
		// a 60 m constant grade. Both legs meet at the same level table.
		double Profile(double X,double Y,double* South=nullptr)
		{
			const double Run=ToeY-TopY;
			const double D=X<FlatEdge ? 0. : FMath::Clamp(ToeY-Y,0.,Run);
			if (South) *South=-Grade*FMath::Min3(D/Ease,1.,(Run-D)/Ease);
			if (D<Ease) return .5*Grade*D*D/Ease;
			if (D>Run-Ease) return Grade*(Run-Ease-.5*FMath::Square(Run-D)/Ease);
			return Grade*(D-.5*Ease);
		}

		double Crown(double X,double Y,double D)
		{
			const FVector At=P(X,Y);
			if (D<=0.) return At.Z;
			const double Ground=FCounty::Get().Ground(At);
			return FMath::Lerp(At.Z,Ground,FMath::SmoothStep(0.,Shoulder,D));
		}
	}

	FVector P(double X,double Y,double H)
	{
		return Site::Datum().World(X,Y,Site::Profile(X,Y)+H);
	}

	FTransform Start(int32 Index)
	{
		using namespace Site;
		const FVector At[]={P(ApronX,ApronY),P(247.,598.),P(StraightX,590.),P(UphillX,518.),P(196.,625.)};
		static_assert(UE_ARRAY_COUNT(At)==StartCount);
		check(Index>=0 && Index<StartCount);
		return FTransform((Index==4 ? Datum().Frame.T : Datum().Frame.R).Rotation(),At[Index]);
	}

	double ExitLength()
	{
		using namespace Site;
		return ApronY-DriveY-ApronRadius+(ApronRadius+BendRadius)*UE_DOUBLE_HALF_PI+
			BendX-ApronX-ApronRadius+RoadY-BendY;
	}

	FFlintPoint Exit(double Distance)
	{
		using namespace Site;
		double D=FMath::Clamp(Distance,0.,ExitLength());
		const double Lead=ApronY-DriveY-ApronRadius;
		const double Link=BendX-ApronX-ApronRadius;
		const auto Frame=[&](double X,double Y,double A)
		{
			const FVector T=Datum().Frame.R*FMath::Cos(A)-Datum().Frame.T*FMath::Sin(A);
			return FFlintPoint{P(X,Y),T,{-T.Y,T.X,0.},Distance};
		};
		if (D<Lead) return Frame(ApronX,ApronY-D,0.);
		D-=Lead;
		if (D<ApronRadius*UE_DOUBLE_HALF_PI)
		{
			const double A=D/ApronRadius;
			return Frame(ApronX+ApronRadius*(1.-FMath::Cos(A)),DriveY+ApronRadius*(1.-FMath::Sin(A)),A);
		}
		D-=ApronRadius*UE_DOUBLE_HALF_PI;
		if (D<Link) return Frame(ApronX+ApronRadius+D,DriveY,UE_DOUBLE_HALF_PI);
		D-=Link;
		if (D<BendRadius*UE_DOUBLE_HALF_PI)
		{
			const double A=D/BendRadius;
			return Frame(BendX+BendRadius*FMath::Sin(A),BendY-BendRadius*FMath::Cos(A),A+UE_DOUBLE_HALF_PI);
		}
		return Frame(DriveX,BendY+D-BendRadius*UE_DOUBLE_HALF_PI,UE_DOUBLE_PI);
	}

	bool Clear(FVector Point,double Margin)
	{
		if (!Site::Nearby(Point)) return false;
		const FVector V=Site::Datum().Local(Point);
		return V.Y<=MouthY+Margin && Site::DeckEdge(V.X,V.Y)<=Margin;
	}

	bool Inside(FVector Point)
	{
		if (!Site::Nearby(Point)) return false;
		const FVector V=Site::Datum().Local(Point);
		if (V.Y>MouthY) return false;
		return Site::Edge(V.X,V.Y)<=8. || (V.X>=StraightX && V.X<=DownhillX && V.Y>=CrestY && V.Y<=GravelS);
	}

	bool Paved(FVector Point)
	{
		return Clear(Point,1.e-6);
	}

	bool Locate(FVector Point,FVector Heading,const FCountyPosition& Last,bool bFootprint,FCountyPosition& Out)
	{
		if (!Paved(Point)) return false;
		const auto& Ref=Site::Datum();
		const FVector V=Ref.Local(Point);
		double Slope;
		const double Z=Site::Profile(V.X,V.Y,&Slope);
		if (!bFootprint && FMath::Abs(V.Z-Z)>1.5) return false;
		Out={};
		Out.Edge=Ref.Edge;
		Out.bValid=Out.bLot=Out.bWorks=true;
		// KL linkage identifies the public entrance, never a synthetic edge.
		Out.D=64.+256.-DriveX;
		Out.Offset=720.-MouthY;
		Out.Z=Ref.Frame.P.Z+Z;
		Out.Grade=-Slope*Ref.Frame.R.Dot(Heading.GetSafeNormal2D());
		const double Along=Ref.Frame.T.Dot(Heading);
		Out.Direction=FMath::Abs(Along)<.1 && Last.bValid ? Last.Direction : (Along<0. ? -1 : 1);
		return true;
	}

	bool Sample(FVector Point,double& Z,FVector& Normal,double& Grip,bool& bLoose)
	{
		using namespace Site;
		if (!Nearby(Point)) return false;
		const FVector V=Datum().Local(Point);
		const double X=V.X,Y=V.Y;
		if (Y>MouthY) return false;
		const double D=DeckEdge(X,Y);
		if (D>=Shoulder) return false;
		bLoose=D>1.e-6 || (X>=GravelW && X<=GravelE && Y>=GravelN && Y<=GravelS);
		Grip=bLoose ? LooseGrip : 1.;
		if (D<=1.e-6)
		{
			double South;
			Z=Datum().Frame.P.Z+Profile(X,Y,&South);
			Normal=(FVector::UpVector+Datum().Frame.R*South).GetSafeNormal();
		}
		else
		{
			const auto Height=[](double U,double W){return Crown(U,W,DeckEdge(U,W));};
			Z=Crown(X,Y,D);
			Normal=(Datum().Frame.T*(Height(X+.02,Y)-Height(X-.02,Y))+
				Datum().Frame.R*(Height(X,Y+.02)-Height(X,Y-.02)) + FVector(0.,0.,.04)).GetSafeNormal();
			Grip=FMath::Lerp(LooseGrip,.40,FMath::SmoothStep(1.5,Shoulder,D));
		}
		return true;
	}

	bool GradeLand(FVector Point,double& Z)
	{
		using namespace Site;
		const FVector V=Datum().Local(Point);
		// Leave a level grass escape before the valley rises. Between the
		// grade loop and the return lane the earth must still carry the
		// 4 m change of level, so retain the narrower shoulder locks there.
		const bool bOutside=V.Y>=ToeY || V.X>DownhillX;
		if (Edge(V.X,V.Y)>(bOutside ? 16.5 : 8.5)) return false;
		Z=P(V.X,V.Y).Z-CutDepth;
		return true;
	}

	double GradeLimit(FVector Point,double Natural)
	{
		using namespace Site;
		const FVector V=Datum().Local(Point);
		// Ease the permitted earthwork gradient back into the eastern hill.
		// Otherwise even a longer flat cut just moves the steep first cell.
		const double D=FMath::Max3(FMath::Max(PadW-V.X,V.X-PadE),PadN-V.Y,V.Y-PadS);
		const double Dist=FMath::Min(D,Edge(V.X,V.Y));
		const double Blend=FMath::SmoothStep(DownhillX,DownhillX+15.,V.X)*
			(1.-FMath::SmoothStep(18.,55.,Dist));
		return FMath::Lerp(Natural,.025,Blend);
	}

	namespace Site
	{
		enum class EFinish : uint8 { Pad, Old, Gravel, Floor, Verge, Outside, Cut };
		EFinish Finish(double X,double Y)
		{
			if (X>GravelW && X<GravelE && Y>GravelN && Y<GravelS) return EFinish::Gravel;
			if (X>ShopW && X<ShopE && Y>ShopN && Y<ShopS) return EFinish::Floor;
			return Y>PadS ? EFinish::Old : EFinish::Pad;
		}

		// Clip only the outside cells to the signed outline. Interior spans
		// coalesce across a row without crossing a change of finish or pitch.
		// Emit both render and Visibility triangles from this one tessellation.
		struct FDeck
		{
			FFlintScene* Scene;
			TArray<FVector>* Verts;
			TArray<int32>* Indices;

			FVector Vertex(FVector V,bool bVerge) const
			{
				FVector Result=P(V.X,V.Y);
				if (bVerge && V.Z>0.)
				{
					Result.Z=Crown(V.X,V.Y,V.Z);
					if (V.Z>=Shoulder-.001) Result.Z-=.012;
				}
				return Result;
			}

			void Face(FVector A,FVector B,FVector C,const FVector* Fourth,EFinish Surface)
			{
				if ((B-A).Cross(C-A).Z<.000001) return;
				const bool bVerge=Surface==EFinish::Verge;
				const FVector Distances(A.Z,B.Z,C.Z);
				A=Vertex(A,bVerge); B=Vertex(B,bVerge); C=Vertex(C,bVerge);
				const FVector D=Fourth ? Vertex(*Fourth,bVerge) : C;
				if (!Scene)
				{
					if (bVerge) return;
					const int32 I=Verts->Num();
					Verts->Append({A*100.,B*100.,C*100.});
					Indices->Append({I,I+2,I+1});
					if (Fourth)
					{
						Verts->Add(D*100.);
						Indices->Append({I,I+3,I+2});
					}
					return;
				}
				Scene->Layer=ECountyLayer::Asphalt;
				FLinearColor Tint(.086f,.089f,.092f);
				switch (Surface)
				{
				case EFinish::Floor:
					Scene->Layer=ECountyLayer::Concrete;
					Tint=FLinearColor(.33f,.308f,.271f);
					break;
				case EFinish::Old: Tint=FLinearColor(.145f,.139f,.129f); break;
				case EFinish::Verge:
				case EFinish::Gravel:
					Scene->Layer=ECountyLayer::Gravel;
					Tint=bVerge ? FLinearColor(.185f,.153f,.112f) : FLinearColor(.308f,.265f,.204f);
					break;
				default: break;
				}
				if (bVerge) Verge(*Scene,A,B,C,Tint,Distances);
				else if (!Fourth) Scene->Tri(A,B,C,Tint);
				else Scene->Quad(A,B,C,D,Tint);
			}

			// Vertices here carry the planar edge distance in Z until emission.
			static int32 Clip(const FVector* In,int32 Count,FVector* Out,double Cut,bool bLess)
			{
				int32 N=0;
				for (int32 I=0;I<Count;++I)
				{
					const FVector A=In[I],B=In[(I+1)%Count];
					if (bLess ? A.Z<=Cut : A.Z>=Cut) Out[N++]=A;
					if ((A.Z-Cut)*(B.Z-Cut)<0.) Out[N++]=FMath::Lerp(A,B,(Cut-A.Z)/(B.Z-A.Z));
				}
				return N;
			}

			void Border(FVector A,FVector B,FVector C,EFinish FinishType)
			{
				const FVector V[]={A,B,C};
				FVector Temp[4],Out[5];
				const int32 Count=Clip(V,3,Temp,0.,true);
				for (int32 I=2;I<Count;++I) Face(Temp[0],Temp[I-1],Temp[I],nullptr,FinishType);
				if (Scene && FMath::Max3(A.Z,B.Z,C.Z)>0.)
				{
					const int32 N=Clip(V,3,Temp,0.,false);
					const int32 M=Clip(Temp,N,Out,Shoulder,true);
					for (int32 I=2;I<M;++I) Face(Out[0],Out[I-1],Out[I],nullptr,EFinish::Verge);
				}
			}

			void Emit()
			{
				constexpr int32 Left=101, Right=287;
				FVector Rows[2][Right-Left+1];
				for (int32 Y=102;Y<=int32(MouthY);++Y)
				{
					auto* Lower=Rows[Y%2];
					auto* Upper=Rows[1-Y%2];
					for (int32 X=Left;X<=Right;++X) Lower[X-Left]=FVector(double(X),double(Y),Edge(X,Y));
					if (Y==102) continue;
					int32 StartX=0;
					EFinish Last=EFinish::Outside;
					for (int32 X=0;X<Right-Left;++X)
					{
						const FVector A=Upper[X], B=Upper[X+1], C=Lower[X+1], D=Lower[X];
						const double Max=FMath::Max(FMath::Max(A.Z,B.Z),FMath::Max(C.Z,D.Z));
						const double Min=FMath::Min(FMath::Min(A.Z,B.Z),FMath::Min(C.Z,D.Z));
						const EFinish Type=Min>=Shoulder ? EFinish::Outside :
							Max>0. ? EFinish::Cut : Finish(A.X+.5,A.Y+.5);
						if (Type!=Last || X-StartX>=16)
						{
							if (Last!=EFinish::Outside && Last!=EFinish::Cut)
								Face(Upper[StartX],A,D,&Lower[StartX],Last);
							Last=Type;
							StartX=X;
						}
						if (Type==EFinish::Cut)
						{
							const EFinish Material=Finish(A.X+.5,A.Y+.5);
							Border(A,B,C,Material);
							Border(A,C,D,Material);
						}
					}
					check(Last==EFinish::Outside);
				}
			}
		};
	}

	void Build(FFlintScene& S)
	{
		TGuardValue<ECountyLayer> Layer(S.Layer,ECountyLayer::Asphalt);
		TGuardValue<bool> Cast(S.bCastLandscapeShadows,false);
		Site::FDeck{&S,nullptr,nullptr}.Emit();
	}

	void Support(TArray<FVector>& Verts,TArray<int32>& Indices)
	{
		Site::FDeck{nullptr,&Verts,&Indices}.Emit();
	}
}
