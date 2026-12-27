#include "ScrapRun.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

void AScrapRun::Build(int32 Type, double HalfWidth, bool Hard)
{
	Style=Type;
	Narrow=Hard;
	Banks(HalfWidth);
	if (Style==Sorter) Press();
	else if (Style==Shuttle) Hoist();
	else Shutters();
	TInlineComponentArray<UStaticMeshComponent*> Parts(this);
	for (auto* Part:Parts) Part->SetCullDistance(4300.f);
	TInlineComponentArray<UPointLightComponent*> Lights(this);
	for (auto* Light:Lights) Light->SetMaxDrawDistance(3300.f);
	Reset();
}

FVector AScrapRun::Start() const
{
	return GetActorLocation()+FVector(-456.,0.,HeightOfDeck+70.);
}

void AScrapRun::Reset()
{
	Super::Reset();
	Carried=FVector::ZeroVector;
	Phase=-1.;
	Direction=1;
	Cart={-Dock,0.,HeightOfDeck};
	if (Carriage) Carriage->SetRelativeLocation(Cart);
	for (USceneComponent* Pulley:Pulleys)
	{
		const double Y=Pulley->GetRelativeLocation().Y;
		Pulley->SetRelativeLocationAndRotation({-Dock,Y,HeightOfDeck-10.},FRotator::ZeroRotator);
	}
	for (int32 I=0;I<Panels.Num();++I)
	{
		Delay[I]=-1.;
		Sink[I]=0.;
		Dead[I]=false;
		Panels[I]->SetRelativeLocationAndRotation({210.*(I-1),0.,HeightOfDeck},FRotator::ZeroRotator);
		Warnings[I]->SetVisibility(false,true);
	}
}

FVector AScrapRun::Tread(int32 I) const
{
	const double Offset=Narrow ? 60. : 48.;
	return {I==0 ? -250. : I==1 ? -84. : I==2 ? 84. : 250.,
		(I%2 ? Offset : -Offset),HeightOfDeck+(I==0 || I==3 ? 30. : 60.)};
}

int32 AScrapRun::OnHatch(FVector At) const
{
	const int32 I=FMath::RoundToInt(At.X/210.)+1;
	if (I<0 || I>2 || Dead[I] || FMath::Abs(At.X-210.*(I-1))>(Narrow ? 61. : 72.)) return -1;
	return FMath::Abs(At.Y)<=(Narrow ? 72. : 99.) ? I : -1;
}

bool AScrapRun::OnCart(FVector At) const
{
	return FMath::Abs(At.X-Cart.X)<=92. && FMath::Abs(At.Y-Cart.Y)<=(Narrow ? 68. : 93.);
}

double AScrapRun::FloorAt(FVector At) const
{
	const double Ax=FMath::Abs(At.X);
	if (Ax>=Bank)
		return HeightOfDeck*FMath::Clamp((EndOfRamp-Ax)/(EndOfRamp-Ramp),0.,1.);
	if (Style==Sorter)
	{
		for (int I=0;I<4;++I)
		{
			const FVector D=At-Tread(I);
			if (FMath::Abs(D.X)<=(Narrow ? 61. : 71.) && FMath::Abs(D.Y)<=(Narrow ? 46. : 43.))
				return Tread(I).Z;
		}
	}
	if (Style==Shuttle && OnCart(At)) return Cart.Z;
	if (Style==Hatch)
	{
		const int32 I=OnHatch(At);
		if (I>=0) return HeightOfDeck-Sink[I];
	}
	return -500.;
}

void AScrapRun::MoveCart(double Dt, FVector& P, const FVector& Prev, bool Grounded)
{
	const bool Riding=Grounded && OnCart(Prev) && FMath::Abs(Prev.Z-Cart.Z)<3.;
	const double Travel=Narrow ? 2.35 : 2.9;
	if (Phase<0.)
	{
		if (!Riding) return;
		Phase=0.;
	}
	Phase+=Dt;
	const double U=FMath::SmoothStep(0.,Travel,Phase-.65);
	const double Sag=FMath::Sin(PI*U);
	const FVector Next(Direction*Dock*(2.*U-1.),Narrow ? 34.*Sag : 0.,HeightOfDeck-22.*Sag);
	if (Riding)
	{
		Carried=Next-Cart;
		P.X+=Carried.X;
		P.Y+=Carried.Y;
	}
	Cart=Next;
	Carriage->SetRelativeLocation(Cart);
	for (USceneComponent* Pulley:Pulleys)
	{
		const double Y=Pulley->GetRelativeLocation().Y;
		Pulley->SetRelativeLocationAndRotation({Cart.X,Y,Cart.Z-10.},FRotator(-Cart.X*180./(PI*25.),0,0));
	}
	// Wait at the far end while the player disembarks. Return after an empty trip.
	if (Phase>=Travel+2.3 && !Riding)
	{
		Direction=-Direction;
		Phase=Direction<0 ? 0. : -1.;
	}
}

void AScrapRun::DropPanels(double Dt, FVector Prev, bool Grounded)
{
	const int32 Foot=Grounded ? OnHatch(Prev) : -1;
	const double Hold=Narrow ? .84 : 1.38;
	for (int32 I=0;I<3;++I)
	{
		if (Delay[I]<0.)
		{
			if (Foot!=I) continue;
			Delay[I]=0.;
			Warnings[I]->SetVisibility(true,true);
		}
		Delay[I]+=Dt;
		const double T=Delay[I]-Hold;
		const double Fall=FMath::Clamp(T,0.,.48);
		const double Lift=FMath::SmoothStep(.95,1.44,T);
		const double Sag=7.*FMath::SmoothStep(0.,Hold,Delay[I]);
		Sink[I]=(Sag+FMath::Min(107.,560.*Fall*Fall))*(1.-Lift);
		Dead[I]=T>=0.;
		const double Tilt=(I==1 ? -1. : 1.)*FMath::SmoothStep(0.,.36,Fall)*21.*(1.-Lift);
		Panels[I]->SetRelativeLocationAndRotation({210.*(I-1),0.,HeightOfDeck-Sink[I]},FRotator(Tilt,0,0));
		if (T>=1.44)
		{
			Delay[I]=-1.;
			Dead[I]=false;
			Warnings[I]->SetVisibility(false,true);
		}
	}
}

bool AScrapRun::Step(float Dt, FVector& P, const FVector& Prev, double& ZSpeed, bool& Grounded)
{
	Carried=FVector::ZeroVector;
	if (Style==Shuttle) MoveCart(Dt,P,Prev,Grounded);
	else if (Style==Hatch) DropPanels(Dt,Prev,Grounded);

	double Top=FloorAt(P);
	if (Top>Prev.Z+5.)
	{
		P.X=Prev.X;
		if (FloorAt(P)>Prev.Z+5.) P.Y=Prev.Y;
		Top=FloorAt(P);
		// An elevator may move over a falling mouse. Do not acquire it from underneath.
		if (Top>Prev.Z+5.) Top=-500.;
	}
	if (Grounded && Prev.Z>Top+8.) Grounded=false;
	if (!Grounded)
	{
		ZSpeed-=1120.*Dt;
		P.Z=Prev.Z+ZSpeed*Dt;
		if (ZSpeed<=0. && P.Z<=Top)
		{
			Grounded=true;
			ZSpeed=0.;
		}
	}
	if (Grounded) P.Z=Top;
	return FMath::Abs(P.X)>=Bank || P.Z>39.;
}
