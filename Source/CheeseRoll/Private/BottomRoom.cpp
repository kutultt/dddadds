#include "BottomRoom.h"
#include "DepthNode.h"
#include "Components/StaticMeshComponent.h"

bool ABottomRoom::Contains(FVector World) const
{
	const FVector P=Local(World);
	return !Gate || (P.X>=-990 && P.X<=735 && FMath::Abs(P.Y)<415);
}
FVector ABottomRoom::Start() const
{
	return GetActorLocation()+(Kind==Ruler ? FVector(-577,-67,70+16) :
		Kind==Bridge ? FVector(-532,-130,262) : FVector(-582,-81,262));
}
void ABottomRoom::ResetPuzzle(bool RestartClock)
{
	if (RestartClock) Elapsed=0;
	Weight=-433;
	Angle=Bite=Swing=Spin=0;
	Cell={-474,-81,208};
	Grip=Chew=Carry=Plugged=Wind=Complete=false;
	if (Gate) Gate->CloseGate();
	Mechanism();
}
bool ABottomRoom::SetUp() const
{
	return Kind==Ruler ? Weight>=-235 : Kind==Bridge ? Swing>=1 : Plugged;
}
double ABottomRoom::Ground(FVector P) const
{
	if (P.X>666 || FMath::Abs(P.Y)>338) return 0;
	if (Kind==Ruler)
	{
		if (P.X>=259) return 190;
		if (FMath::Abs(P.Y)>141) return 0;
		if (P.X>=-270) return 75.+P.X*Angle;
		return (75.-270*Angle)*FMath::Clamp((P.X+660)/390.,0.,1.);
	}
	if (P.X>=232) return 192;
	if (P.X<=-170) return 192.*FMath::Clamp((P.X+930)/332.,0.,1.);
	return Kind==Bridge && SetUp() && FMath::Abs(P.Y)<=111 ? 192. : -500.;
}

const TCHAR* ABottomRoom::Action(FVector P) const
{
	if (Complete || FMath::Abs(P.Z-Ground(P))>6.) return nullptr;
	if (Kind==Ruler)
	{
		if (Grip) return TEXT("Puzzle.Release");
		if (FVector::Dist2D(P,{Weight,-67,0})<152 && P.X<=Weight-48 && FMath::Abs(P.Y+67)<84) return TEXT("Puzzle.Grab");
	}
	if (Kind==Bridge && Bite<1 && FVector::Dist2D(P,{-286,-130,0})<119) return TEXT("Puzzle.Gnaw");
	if (Kind==Blower && !Plugged)
	{
		if (Carry) return FVector::Dist2D(P,{-328,181,0})<138 ? TEXT("Puzzle.Plug") : TEXT("Puzzle.Drop");
		if (FVector::Dist2D(P,Cell)<144) return TEXT("Puzzle.Take");
	}
	return nullptr;
}

void ABottomRoom::Use(FVector World,bool Pressed)
{
	const FVector P=Local(World);
	if (!Pressed) { Chew=false; return; }
	const TCHAR* Key=Action(P);
	if (!Key) return;
	if (Kind==Ruler) Grip=!Grip;
	else if (Kind==Bridge) Chew=true;
	else if (!Carry) Carry=true;
	else
	{
		Carry=false;
		Plugged=FCString::Strcmp(Key,TEXT("Puzzle.Plug"))==0;
		Cell=Plugged ? FVector(-329,181,251) :
			FVector(FMath::Clamp(P.X,-585.,-211.),FMath::Clamp(P.Y,-280.,280.),208.);
	}
}
void ABottomRoom::Jump(FVector World,double& ZSpeed)
{
	if (Grip || Chew) return;
	const FVector P=Local(World);
	Wind=Plugged && P.X>=-432 && P.X<=-170 && FMath::Abs(P.Y)<148;
	ZSpeed=Wind ? 554. : 442.;
}

// The pawn supplies swept horizontal movement. This applies gravity, moving supports
// and walls to the same feet in room space, in steps of at most 1/90 s.
bool ABottomRoom::Step(float Dt,FVector& P,const FVector& Prev,double& ZSpeed,bool& Grounded,float& Yaw)
{
	if (!Complete) Elapsed+=Dt;
	if (Kind==Ruler)
	{
		if (Grip)
		{
			Weight=FMath::Clamp(Weight+(P.X-Prev.X),-472.,-207.);
			P.X=Weight-74; P.Y=-67; Yaw=0;
		}
		else if (P.Z<Ground({Weight,-67,0})+62 && FMath::Abs(P.Y+67)<65 && FMath::Abs(P.X-Weight)<68)
		{
			if (FMath::Abs(Prev.Y+67)>=65) P.Y=-67+FMath::Sign(Prev.Y+67)*65;
			else P.X=Weight+FMath::Sign(Prev.X-Weight)*68;
		}
		const float Torque=FMath::SmoothStep(-287.,-222.,Weight);
		const float Load=Grounded && Prev.X>-270 && Prev.X<259 && FMath::Abs(Prev.Y)<141 ? Prev.X/270. : 0.f;
		Angle=FMath::FInterpTo(Angle,.247f*Torque-.063f*Load*(1.f-Torque),Dt,7.f);
		if (P.X>=259 && Prev.X<259 && !SetUp()) P.X=258.99;
	}
	if (Kind==Bridge)
	{
		if (Chew)
		{
			P.X=-321; P.Y=-130; Yaw=0;
			Bite=FMath::Min(1.f,Bite+Dt/.95f);
			if (Bite>=1) Chew=false;
		}
		else if (Bite<1) Bite=FMath::Max(0.f,Bite-Dt*1.6f);
		if (Bite>=1) Swing=FMath::Min(1.f,Swing+Dt/.83f);
		if (Swing<1 && P.X>-203 && P.X<232 && FMath::Abs(P.Y)<130) P.X=-203;
	}
	if (Plugged) Spin=FMath::Fmod(Spin+Dt*516.f,360.f);
	if (Wind)
	{
		P.X=Prev.X+Dt*734.;
		P.Y=FMath::FInterpTo(Prev.Y,0.,Dt,3.);
		Yaw=0;
		if (P.X>=355) Wind=false;
	}
	if (P.X>=-938 && P.X<480 && FMath::Abs(Prev.Y)<=346) P.Y=FMath::Clamp(P.Y,-308.,308.);
	if (!Gate) P.X=FMath::Clamp(P.X,-1180.,872.);
	double Surface=Ground(P);
	if (Surface>Prev.Z+8 && !Grip)
	{
		// Never climb a vertical face by clipping against its side.
		P.X=Prev.X; P.Y=Prev.Y;

		Surface=Ground(P);
	}
	if (Grounded && Prev.Z-Surface>10.) Grounded=false;
	if (!Grounded)
	{
		ZSpeed-=1120.*Dt;
		P.Z=Prev.Z+ZSpeed*Dt;
		if (ZSpeed<=0. && P.Z<=Surface) { Grounded=true; ZSpeed=0; }
	}
	if (Grounded) P.Z=Surface;
	if (P.Z<53. && Kind!=Ruler && P.X>-171 && P.X<233) return false;
	if (!Complete && SetUp() && Grounded && P.X>=290 && P.X<666)
	{
		Complete=true;
		if (Gate) Gate->Activate();
	}
	return true;
}
void ABottomRoom::Mechanism()
{
	Status->SetVisibility(Complete,true);
	if (Kind==Ruler)
	{
		const double H=75.-270*Angle;
		Ramp->SetRelativeLocationAndRotation({-465,0,H*.5-7},FRotator(FMath::RadiansToDegrees(FMath::Atan(H/390.)),0,0));
		Ramp->SetRelativeScale3D({FMath::Sqrt(390.*390.+H*H)/100.,2.8,.14});
		Device->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(FMath::Atan(Angle)),0,0));
		Box->SetRelativeLocation({Weight,-67,Ground({Weight,-67,0})});
	}
	if (Kind==Bridge)
	{
		Cord->SetVisibility(Bite<1,true);
		Cord->SetRelativeScale3D({1-.68*Bite,1-.68*Bite,1.});
		Device->SetRelativeRotation(FRotator(90.*(1.-Swing*Swing),0,0));
	}
	if (Kind==Blower)
	{
		Blades->SetRelativeRotation(FRotator(0,Spin,0));
		Air->SetVisibility(Plugged,true);
		Air->SetRelativeLocation({-304.+FMath::Fmod(Spin,120.f),0,215.+.42*FMath::Fmod(Spin,120.f)});
		Powered->SetVisibility(Plugged,true);
		Battery->SetRelativeLocationAndRotation(Cell,FRotator::ZeroRotator);
	}
}
void ABottomRoom::Display(FVector World,float Yaw,FString& Prompt,FString& Hint)
{
	Mechanism();
	const FVector P=Local(World);
	if (Carry)
	{
		const FRotator R(0,Yaw,0);
		Battery->SetRelativeLocationAndRotation(P+R.RotateVector({30,0,55}),R);
	}
	const TCHAR* Key=Action(P);
	Prompt=Key ? Key : TEXT("");
	Hint=Elapsed>=120 && !Complete ? (Kind==Ruler ? TEXT("Puzzle.RulerHint") :
		Kind==Bridge ? TEXT("Puzzle.DoorHint") : TEXT("Puzzle.FanHint")) : TEXT("");
}