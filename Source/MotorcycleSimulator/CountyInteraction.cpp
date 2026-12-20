#include "CountyMap.h"
#include "CountyDestinations.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"

namespace CountyInteraction
{
	FVector2D Window(ARiderController& PC)
	{
		int32 W=0,H=0;
		PC.GetViewportSize(W,H);
		return W>0 && H>0 ? FVector2D(W,H) : FVector2D(1600.,900.);
	}

	FVector2D Constrain(FVector2D P,FVector2D Size,double Scale)
	{
		// Keep all four corners on the baked county for every supported aspect.
		const FVector2D Limit=FVector2D(6144.,6144.)-Size*(.5/Scale);
		return {FMath::Clamp(P.X,-FMath::Max(0.,Limit.X),FMath::Max(0.,Limit.X)),
		        FMath::Clamp(P.Y,-FMath::Max(0.,Limit.Y),FMath::Max(0.,Limit.Y))};
	}

	FVector2D Place(int32 Index)
	{
		return FVector2D(CountyDestinations()[Index].Point);
	}
}

bool FCountyProjection::Clip(FVector2D& A,FVector2D& B) const
{
	const FVector2D Line=B-A;
	double T0=0.,T1=1.;
	const auto Inside=[&](double Start,double Delta,double Limit)
	{
		if (FMath::Abs(Delta)<1.e-9) return Start>=0. && Start<=Limit;
		double U=-Start/Delta,V=(Limit-Start)/Delta;
		if (U>V) Swap(U,V);
		T0=FMath::Max(T0,U);
		T1=FMath::Min(T1,V);
		return T0<=T1;
	};
	if (!Inside(A.X,Line.X,Size.X) || !Inside(A.Y,Line.Y,Size.Y)) return false;
	B=A+T1*Line;
	A+=T0*Line;
	return true;
}

double FCountyMap::FitScale() const
{
	const auto Span=Bounds.GetSize();
	const double VerticalFit=View.Size.Y/FMath::Max(1.,Span.Y);
	const double Framed=FMath::Min(.88*View.Size.X/FMath::Max(1.,Span.X),.76*VerticalFit);
	// At 21:9 use some of the vertical breathing room to fill the frame.
	// On even wider screens preserve the whole road network.
	return FMath::Max(Framed,FMath::Min(View.Size.X/12288.,.87*VerticalFit));
}

double FCountyMap::MaxScale() const
{
	return View.Size.Y/180.;
}

void FCountyMap::SetTarget(FVector2D M,double Scale)
{
	TargetScale=FMath::Clamp(Scale,FitScale(),MaxScale());
	Target=CountyInteraction::Constrain(M,View.Size,TargetScale);
	if (bReduced)
	{
		View.Center=Target;
		View.Scale=TargetScale;
	}
}

void FCountyMap::Begin(ARiderController& PC,bool bUsingPad)
{
	ClearInput();
	Clock=0.f;
	Selected=INDEX_NONE;
	bPad=bUsingPad;
	bOverlay=true;
	Error.Reset();
	Cursor=FVector2D(-1.,-1.);
	Card=Action=Cancel=Accept=FBox2D(ForceInit);
	Pins.Reset();
	View.Size=CountyInteraction::Window(PC);
	const APawn* Rider=PC.GetPawn();
	SetTarget(Rider ? View.ToMetres(Rider->GetActorLocation()) : Bounds.GetCenter(),FitScale()*2.2);
	View.Center=Target;
	View.Scale=TargetScale;
	Pointer(PC);
}

void FCountyMap::ClearInput()
{
	Stick=FVector2D::ZeroVector;
	Keys.Reset();
	Gas=Brake=Fade=0.f;
	bConfirm=bAccept=bDeparting=bDrag=bMoved=false;
	Target=View.Center;
	TargetScale=View.Scale;
}

void FCountyMap::Zoom(double Factor,FVector2D Anchor)
{
	const double Next=FMath::Clamp(TargetScale*Factor,FitScale(),MaxScale());
	// Translate by the change in metres per pixel around the anchor. The
	// same interpolation factor for center and m/px keeps it fixed in flight.
	SetTarget(Target+(Anchor-.5*View.Size)*(1./TargetScale-1./Next),Next);
}

void FCountyMap::Pan(FVector2D Delta)
{
	SetTarget(Target+Delta/TargetScale,TargetScale);
}

void FCountyMap::Focus(int32 Index)
{
	if (!CountyDestinations().IsValidIndex(Index)) return;
	bOverlay=true;
	Selected=Index;
	Error.Reset();
	bDrag=false;
	SetTarget(CountyInteraction::Place(Index),FMath::Max(TargetScale,FitScale()*3.4));
}

void FCountyMap::SelectTowards(FVector2D Direction)
{
	const FVector2D Origin=Selected!=INDEX_NONE ? CountyInteraction::Place(Selected) : View.Center;
	int32 Best=INDEX_NONE;
	double BestDistance=UE_DOUBLE_BIG_NUMBER;
	for (int32 I=0;I<CountyDestinations().Num();++I)
	{
		if (Selected==I) continue;
		const FVector2D Delta=CountyInteraction::Place(I)-Origin;
		const double D=Delta.Size();
		if (!Direction.IsZero() && Delta.Dot(Direction)<FMath::Max(1.,D*.35)) continue;
		if (D<BestDistance) { Best=I; BestDistance=D; }
	}
	Focus(Best);
}

int32 FCountyMap::Pick(FVector2D Px) const
{
	if (bConfirm || (Selected!=INDEX_NONE && Card.IsInside(Px))) return INDEX_NONE;
	int32 Best=INDEX_NONE;
	double BestDistance=FMath::Max(19.,View.Size.Y/32.);
	for (int32 I=0;I<Pins.Num();++I)
	{
		const double D=(Px-Pins[I]).Size();
		if (D<BestDistance) { Best=I; BestDistance=D; }
	}
	return Best;
}

void FCountyMap::Choose()
{
	bOverlay=true;
	if (Selected==INDEX_NONE) { SelectTowards(FVector2D::ZeroVector); return; }
	bDrag=false;
	Error.Reset();
	if (!bConfirm)
	{
		bConfirm=true;
		bAccept=false;
		Cancel=Accept=FBox2D(ForceInit);
		return;
	}
	bConfirm=false;
	if (!bAccept) return;
	bDeparting=true;
	SetTarget(CountyInteraction::Place(Selected),FMath::Max(TargetScale,MaxScale()*.65));
}

void FCountyMap::Pointer(ARiderController& PC)
{
	float X,Y;
	if (!PC.GetMousePosition(X,Y)) return;
	const FVector2D Px(X,Y);
	if (bDrag && !bConfirm && !bDeparting)
	{
		const FVector2D D=Px-(bMoved ? Cursor : PressAt);
		if (bMoved || D.SizeSquared()>25.)
		{
			bMoved=true;
			Pan(-D);
			View.Center=Target;
		}
	}
	Cursor=Px;
}

bool FCountyMap::Back(bool bClose)
{
	if (bDeparting) return false;
	bDrag=false;
	Error.Reset();
	if (bConfirm) { bConfirm=bAccept=false; return false; }
	if (Selected==INDEX_NONE || bClose) return true;
	Selected=INDEX_NONE;
	return false;
}

bool FCountyMap::Input(ARiderController& PC,const FInputKeyEventArgs& Event)
{
	// A true return requests a close. The actual screen transition owns
	// that sound. For everything else compare the accepted picker result.
	if (Event.Event!=IE_Pressed && !(Event.Event==IE_Released && Event.Key==EKeys::LeftMouseButton))
		return DispatchInput(PC,Event);
	const int32 Pin=Selected;
	const bool Confirm=bConfirm,AcceptChoice=bAccept,Departing=bDeparting;
	const bool Overlay=bOverlay,Reduced=bReduced;
	const FVector2D Center=Target;
	const double Scale=TargetScale;
	if (DispatchInput(PC,Event)) return true;
	auto& Player=*PC.Experience;
	using C=FlintAtlasCues::ECue;
	const FKey K=Event.Key;
	if (!Departing && bDeparting) Player.Play(C::Travel);
	else if (Confirm!=bConfirm) Player.Play(bConfirm ? C::Choose : C::Cancel);
	else if (bConfirm && AcceptChoice!=bAccept) Player.Play(C::Step);
	else if (K==EKeys::Gamepad_FaceButton_Top || K==EKeys::Y || K==EKeys::Gamepad_FaceButton_Left || K==EKeys::X)
	{
		if (Pin!=Selected || !Center.Equals(Target,.001) || !FMath::IsNearlyEqual(Scale,TargetScale,1.e-6))
			Player.Play(C::Recenter);
	}
	else if (Pin!=Selected) Player.Play(Selected==INDEX_NONE ? C::Cancel : C::Focus);
	else if (Overlay!=bOverlay || Reduced!=bReduced) Player.Play(C::Step);
	return false;
}

bool FCountyMap::DispatchInput(ARiderController& PC,const FInputKeyEventArgs& Event)
{
	if (bDeparting) return false;
	const FKey K=Event.Key;
	const auto& List=CountyDestinations();
	if (Event.Event==IE_Axis)
	{
		const float Raw=Event.AmountDepressed;
		if (!FMath::IsFinite(Raw)) return false;
		const float Dead=FMath::Clamp(PC.Experience->Settings.StickDead,.14f,.6f);
		const float Axis=FMath::Sign(Raw)*FMath::Clamp((FMath::Abs(Raw)-Dead)/(1.f-Dead),0.f,1.f);
		if (K==EKeys::Gamepad_LeftX) Stick.X=Axis;
		if (K==EKeys::Gamepad_LeftY) Stick.Y=-Axis;
		if (K==EKeys::Gamepad_RightTriggerAxis) Gas=FMath::Clamp((Raw-.07f)/.93f,0.f,1.f);
		if (K==EKeys::Gamepad_LeftTriggerAxis) Brake=FMath::Clamp((Raw-.07f)/.93f,0.f,1.f);
		return false;
	}
	if (Event.Event==IE_Released)
	{
		Keys.Remove(K);
		if (K==EKeys::LeftMouseButton && bDrag)
		{
			Pointer(PC);
			bDrag=false;
			if (bMoved || (Cursor-PressAt).SizeSquared()>25.) return false;
			if (bConfirm)
			{
				if (Cancel.IsInside(Cursor) || Accept.IsInside(Cursor))
				{
					bAccept=Accept.IsInside(Cursor);
					Choose();
				}
			}
			else if (Selected!=INDEX_NONE && Card.IsInside(Cursor))
			{
				if (Action.IsInside(Cursor)) Choose();
			}
			else
			{
				const int32 Pin=Pick(Cursor);
				if (Pin!=INDEX_NONE) Focus(Pin);
				else { Error.Reset(); Selected=INDEX_NONE; }
			}
		}
		return false;
	}
	if (Event.Event!=IE_Pressed) return false;
	if (K==EKeys::M || K==EKeys::Escape || K==EKeys::RightMouseButton || K==EKeys::Gamepad_FaceButton_Right)
		return Back(K==EKeys::M);
	if (K==EKeys::LeftMouseButton)
	{
		Pointer(PC);
		bDrag=true;
		bMoved=false;
		PressAt=Cursor;
		if (!bConfirm && (Selected==INDEX_NONE || !Card.IsInside(Cursor)))
			SetTarget(View.Center,View.Scale);
		return false;
	}
	if (K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom)
	{
		Choose();
		return false;
	}
	if (bConfirm)
	{
		if (K==EKeys::Gamepad_DPad_Left || K==EKeys::Left) bAccept=false;
		if (K==EKeys::Gamepad_DPad_Right || K==EKeys::Right) bAccept=true;
		return false;
	}
	if (K==EKeys::O) bOverlay=!bOverlay;
	if (K==EKeys::F6 || K==EKeys::Gamepad_RightThumbstick)
	{
		bReduced=!bReduced;
		SetTarget(Target,TargetScale);
	}
	if (K==EKeys::Gamepad_FaceButton_Top || K==EKeys::Y || K==EKeys::Gamepad_FaceButton_Left || K==EKeys::X)
	{
		const bool bFit=K==EKeys::Gamepad_FaceButton_Left || K==EKeys::X;
		Selected=INDEX_NONE;
		Error.Reset();
		if (bFit || !PC.GetPawn()) SetTarget(Bounds.GetCenter(),FitScale());
		else SetTarget(View.ToMetres(PC.GetPawn()->GetActorLocation()),FMath::Max(FitScale()*2.2,TargetScale));
	}
	if (K==EKeys::Gamepad_DPad_Up) SelectTowards({0.,-1.});
	if (K==EKeys::Gamepad_DPad_Down) SelectTowards({0.,1.});
	if (K==EKeys::Gamepad_DPad_Left) SelectTowards({-1.,0.});
	if (K==EKeys::Gamepad_DPad_Right) SelectTowards({1.,0.});
	if (!List.IsEmpty())
	{
		if (K==EKeys::Gamepad_LeftShoulder || K==EKeys::PageUp)
			Focus((FMath::Max(0,Selected)+List.Num()-1)%List.Num());
		if (K==EKeys::Gamepad_RightShoulder || K==EKeys::PageDown)
			Focus((Selected+1)%List.Num());
	}
	if (K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown)
	{
		Pointer(PC);
		const FVector2D Anchor=Cursor.X>=0 ? Cursor : View.Size*.5;
		const double Next=FMath::Clamp(TargetScale*(K==EKeys::MouseScrollUp ? 1.4 : 1./1.4),FitScale(),MaxScale());
		// Interrupt any ongoing slide. Preserve the actual point under the
		// pointer, even if the previous scroll step used another anchor.
		SetTarget(View.Unproject(Anchor)-(Anchor-View.Size*.5)/Next,Next);
	}
	if (K==EKeys::Left || K==EKeys::Right || K==EKeys::Up || K==EKeys::Down ||
		K==EKeys::Equals || K==EKeys::Hyphen || K==EKeys::Add || K==EKeys::Subtract)
	{
		Keys.Add(K);
		const double Step=View.Size.Y*.04;
		if (K==EKeys::Left || K==EKeys::Right) Pan({K==EKeys::Left ? -Step : Step,0.});
		else if (K==EKeys::Up || K==EKeys::Down) Pan({0.,K==EKeys::Up ? -Step : Step});
		else Zoom(K==EKeys::Equals || K==EKeys::Add ? 1.28 : 1./1.28,View.Size*.5);
	}
	return false;
}

bool FCountyMap::Advance(ARiderController& PC,float Dt)
{
	const FVector2D Size=CountyInteraction::Window(PC);
	if (Size!=View.Size)
	{
		const double Ratio=Size.Y/View.Size.Y;
		View.Size=Size;
		View.Scale=FMath::Clamp(View.Scale*Ratio,FitScale(),MaxScale());
		SetTarget(Target,TargetScale*Ratio);
	}
	bPad=PC.Experience->IsPad();
	Clock+=Dt;
	if (!bPad || bDrag) Pointer(PC);
	if (!bConfirm && !bDeparting && !bDrag)
	{
		FVector2D Axis=Stick;
		Axis.X+=double(Keys.Contains(EKeys::Right))-double(Keys.Contains(EKeys::Left));
		Axis.Y+=double(Keys.Contains(EKeys::Down))-double(Keys.Contains(EKeys::Up));
		if (Axis.SizeSquared()>1.) Axis.Normalize();
		const double Rate=Gas-Brake+double(Keys.Contains(EKeys::Equals)||Keys.Contains(EKeys::Add))
			-double(Keys.Contains(EKeys::Hyphen)||Keys.Contains(EKeys::Subtract));
		if (!Axis.IsZero()) Pan(Axis*(View.Size.Y*.94*Dt));
		if (Rate!=0.) Zoom(FMath::Exp(Rate*1.9*Dt),View.Size*.5);
	}
	if (Selected!=INDEX_NONE && !bConfirm && !bDeparting)
	{
		const FVector2D Diff=(CountyInteraction::Place(Selected)-Target)*TargetScale;
		if (FMath::Abs(Diff.X)>View.Size.X*.45 || FMath::Abs(Diff.Y)>View.Size.Y*.4)
		{
			Selected=INDEX_NONE;
			Error.Reset();
		}
	}
	const double Alpha=bReduced ? 1. : 1.-FMath::Exp(-Dt*(bDeparting ? 17. : 13.));
	View.Scale=1./FMath::Lerp(1./View.Scale,1./TargetScale,Alpha);
	View.Center=CountyInteraction::Constrain(FMath::Lerp(View.Center,Target,Alpha),View.Size,View.Scale);
	if (!bDeparting) return false;

	Fade=FMath::Min(1.f,Fade+Dt/(bReduced ? .12f : .34f));
	if (Fade<1.f) return false;
	bDeparting=false;
	auto* Bike=Cast<AMotorcyclePawn>(PC.GetPawn());
	if (Bike && CountyDestinations().IsValidIndex(Selected) && Bike->RequestTravel(CountyDestinations()[Selected].Id)) return true;
	// The departure lock also suppressed releases. Resume from a stationary
	// view, with no keys, analog commands or pending confirmation carried over.
	ClearInput();
	Error=TEXT("Parking unavailable. Choose another destination.");
	PC.Experience->Play(FlintAtlasCues::ECue::Reject);
	return false;
}
