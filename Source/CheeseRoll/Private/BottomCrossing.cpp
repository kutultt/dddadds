#include "BottomCrossing.h"
#include "Components/SceneComponent.h"

void ABottomCrossing::Build(int32 Kind)
{
	Type=Kind;
	BuildBank();
	if (Type==Lids) BuildLids();
	if (Type==Tin) BuildTin();
	if (Type==Plank) BuildPlank();
	Reset();
}

FVector ABottomCrossing::Start() const
{
	return GetActorTransform().TransformPosition({-500,0,70.+(Type==Tin ? 0. : Deck)});
}

void ABottomCrossing::Reset()
{
	Super::Reset();
	Clock=Slope=Rock=RockRate=0;
	TinX=TinStart;
	for (double& D:Dip) D=0;
	if (Type==Lids) AnimateLids(0,FVector::ZeroVector,false);
	if (TinBody)
	{
		TinBody->SetRelativeLocation({TinX,0,0});
		Indicator->SetVisibility(false,true);
	}
	if (Timber) Timber->SetRelativeRotation(FRotator::ZeroRotator);
}

void ABottomCrossing::AnimateLids(double Dt,FVector Feet,bool Loaded)
{
	for (int32 I=0;I<3;++I)
	{
		const double T=Clock*1.97+I*2.1;
		const double Offset=(I==1 ? 27. : -24.);
		const double X=-235.+212.*I, Y=Offset+FMath::Sin(T*.7)*8.;
		const bool Pressed=Loaded && FVector::DistSquared2D(Feet,{X,Y,0})<LidRadius*LidRadius;
		Dip[I]=FMath::FInterpTo(Dip[I],Pressed ? 9. : 0.,Dt,Pressed ? 6. : 3.);
		LidCenter[I]={X,Y,Deck+FMath::Sin(T)*4.-Dip[I]};
		Floats[I]->SetRelativeLocationAndRotation(LidCenter[I],FRotator(0,FMath::Sin(T*.5)*6.,0));
	}
}

void ABottomCrossing::AnimatePlank(double Dt,FVector& P,FVector Feet,bool Loaded)
{
	const bool OnBoard=Loaded && Feet.X>Back && Feet.X<Front && FMath::Abs(Feet.Y)<=61.;
	const double Torque=OnBoard ? FMath::Clamp(Feet.Y/58.,-1.,1.) : 0.;
	// The axle has spring returns and a little play. At the far edge the load
	// shifts the board to that side and produces a small lateral slide.
	const double Target=13.*Torque+FMath::Sin(Clock*3.7)*(OnBoard ? 2.6 : .65);
	RockRate+=((Target-Rock)*47.-RockRate*5.8)*Dt;
	Rock=FMath::Clamp(Rock+RockRate*Dt,-15.,15.);
	Slope=FMath::FInterpTo(Slope,OnBoard ? -.52*(Feet.X-Hinge)/360. : 0.,Dt,4.);
	Timber->SetRelativeRotation(FRotator(Slope,0,Rock));
	if (OnBoard) P.Y+=FMath::Sin(FMath::DegreesToRadians(Rock))*Dt*95.;
}

void ABottomCrossing::MoveTin(double Dt,FVector& P,FVector Feet,bool Loaded)
{
	if (Feet.Z>=TinHeight-3. || FMath::Abs(P.Y)>=85.) return;
	const double Width=FMath::Sqrt(FMath::Max(0.,85.*85.-P.Y*P.Y));
	if (FMath::Abs(P.X-TinX)>=Width) return;
	if (Loaded && Feet.X<TinX && P.X>Feet.X && FMath::Abs(P.Y)<60.)
	{
		const double Move=FMath::Min(165.*Dt,P.X-Feet.X);
		TinX=FMath::Min(TinStop,TinX+Move);
		TinBody->SetRelativeLocation({TinX,0,0});
		if (TinX>=TinStop) Indicator->SetVisibility(true,true);
	}
	// The tin travels in a shallow trough and can never be pushed over an edge.
	if (FMath::Abs(Feet.Y)>=60. && FMath::Abs(P.Y)<FMath::Abs(Feet.Y)) P.Y=Feet.Y;
	else P.X=Feet.X<TinX ? FMath::Min(P.X,TinX-Width) : FMath::Max(P.X,TinX+Width);
}

double ABottomCrossing::Surface(FVector P) const
{
	if (Type==Tin)
	{
		if (P.X>=Face-18.) return Shelf*FMath::Clamp((716.-P.X)/316.,0.,1.);
		if (FVector::DistSquared2D(P,{TinX,0,0})<=FMath::Square(74.)) return TinHeight;
		return 0;
	}
	if (P.X<=Back) return Deck*FMath::Clamp((P.X+925.)/295.,0.,1.);
	if (P.X>=Front) return Deck*FMath::Clamp((716.-P.X)/246.,0.,1.);
	if (Type==Lids)
	{
		for (const FVector& C:LidCenter)
			if (FVector::DistSquared2D(P,C)<=LidRadius*LidRadius) return C.Z;
	}
	if (Type==Plank && FMath::Abs(P.Y)<=61.)
	{
		// Use the moving board normal rather than a flat invisible walkway.
		const FVector Normal=FRotator(Slope,0,Rock).RotateVector(FVector::UpVector);
		return Deck-((P.X-Hinge)*Normal.X+P.Y*Normal.Y)/Normal.Z;
	}
	return -500.;
}

bool ABottomCrossing::Step(float Dt,FVector& P,const FVector& Prev,double& ZSpeed,bool& Grounded)
{
	Clock+=Dt;
	if (Type==Lids) AnimateLids(Dt,Prev,Grounded);
	if (Type==Plank) AnimatePlank(Dt,P,Prev,Grounded);
	if (Type==Tin) MoveTin(Dt,P,Prev,Grounded);

	double FloorZ=Surface(P);
	// A jump must actually clear the tin or shelf. Keep tangential motion so
	// the player can slide away from a blocked edge at any point.
	const bool EndLip=Type==Plank && Grounded && FMath::Abs(Prev.Y)<=61. &&
		((P.X>=Front && Prev.X<Front) || (P.X<=Back && Prev.X>Back));
	const double StepUp=EndLip ? 21. : 6.;
	if (FloorZ>Prev.Z+StepUp)
	{
		P.X=Prev.X;
		if (Surface(P)>Prev.Z+StepUp) P.Y=Prev.Y;
		FloorZ=Surface(P);
	}
	if (Grounded && Prev.Z>FloorZ+9.) Grounded=false;
	if (!Grounded)
	{
		ZSpeed-=1120.*Dt;
		P.Z=Prev.Z+ZSpeed*Dt;
		if (ZSpeed<=0. && P.Z<=FloorZ) { Grounded=true; ZSpeed=0.; }
	}
	if (Grounded) P.Z=FloorZ;
	return Type==Tin || P.X<=Back || P.X>=Front || P.Z>43.;
}
