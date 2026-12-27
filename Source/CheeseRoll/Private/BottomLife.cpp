#include "BottomLife.h"
#include "CheeseRiderPawn.h"
#include "DepthAudio.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

namespace
{
	constexpr double CanRadius = 18.;
	constexpr float LampPower = 202.f;
	const FRotator Flat = FRotator::ZeroRotator;
	const FRotator Across(0,0,90);
}

void ABottomLife::Install(FVector Origin, float Yaw, int32 Mode)
{
	const FRotator Road(0,Yaw,0);
	auto Place=[&](double X,double Y,double Z){ return Origin+Road.RotateVector({X,Y,Z}); };
	if (Mode==0)
	{
		AddTin(Place(0,-28,CanRadius),Yaw-39.f,true);
		AddTin(Place(53,30,CanRadius),Yaw+44.f,false);
	}
	else if (Mode==1)
	{
		AddBeetle(Place(-26,6,2),Yaw+24.f,0);
		AddBeetle(Place(18,-52,2),Yaw-44.f,1);
		AddBeetle(Place(46,49,2),Yaw+72.f,2);
	}
	else if (Mode==2)
	{
		const double Side=Fixtures.Num()%2 ? -1. : 1.;
		AddLamp(Place(0,Side*154,293));
	}
}

void ABottomLife::AddTin(FVector At,float Heading,bool Red)
{
	FProp& Tin=Tins.AddDefaulted_GetRef();
	Tin.Home=At;
	Tin.Heading=Heading;
	auto* Jar=Group(At);
	Tin.Pivot=Jar;
	Jar->SetRelativeRotation(FRotator(0,Heading,0));
	Piece(1,{0,0,0},{34,34,53},Red?0xb44530:0x2b8479,Across,.11f,Jar);
	Piece(1,{0,-9,0},{34.6,34.6,9},0xffcf78,Across,.14f,Jar);
	Piece(1,{0,10,0},{34.6,34.6,3},0xf2c584,Across,.08f,Jar);
	for (double S:{-1.,1.})
	{
		Piece(1,{0,S*26,0},{36,36,3},0xbac3b7,Across,.1f,Jar);
		Piece(1,{0,S*27.6,0},{29,29,1},0x626f77,Across,.06f,Jar);
	}
	Piece(2,{0,28.3,7},{11,1.7,9},0x161b23,Flat,.05f,Jar);
	Piece(2,{0,29,-1},{7,2,11},0xe2d6bd,Flat,.06f,Jar);
}

void ABottomLife::AddBeetle(FVector At,float Heading,int32 Index)
{
	FBeetle& Bug=Bugs.AddDefaulted_GetRef();
	Bug.Home=At;
	Bug.Heading=Heading;
	Bug.Turn=Index==1 ? -36.f : Index==2 ? 40.f : 12.f;
	auto* Body=Group(At);
	Bug.Pivot=Body;
	Body->SetRelativeRotation(FRotator(0,Heading,0));
	Body->SetRelativeScale3D(FVector(Index==0 ? 1.1 : Index==1 ? .8 : .94));
	constexpr uint32 Black=0x16141f;
	Piece(2,{10,0,6},{16,18,13},Black,Flat,.08f,Body);
	for (int I=0; I<2; ++I)
	{
		const double S=I ? 1. : -1.;
		// Insects alternate two tripods. The middle leg belongs to the opposite side.
		auto* Tripod=NewObject<USceneComponent>(this);
		Tripod->SetupAttachment(Body);
		Tripod->RegisterComponent();
		Bug.Legs[I]=Tripod;
		for (double X:{-1.,0.,1.})
		{
			const double Side=X==0 ? -S : S;
			Piece(0,{10*X,Side*10,2},{2,16,2.5},Black,FRotator(0,-Side*X*27,-Side*16),.06f,Tripod);
		}
		Piece(2,{-3,S*5.2,7},{27,10,15},Index==2?0x94613c:0x226d71,Flat,.22f,Body);
		Piece(2,{14,S*6,8},{3,3,3},0xffac43,Flat,.75f,Body);
		Piece(0,{19,S*8,10},{15,1.4,1.4},Black,FRotator(19,S*31,0),.1f,Body);
	}
}

void ABottomLife::AddLamp(FVector At)
{
	FFixture& Fixture=Fixtures.AddDefaulted_GetRef();
	Fixture.Base=At-FVector(0,0,293);
	// A porcelain socket, enamel shade and wire basket on a salvaged flex.
	auto* Base=Group(At);
	constexpr uint32 Cage=0x453535;
	Piece(1,{0,0,280},{5,5,430},0x191926,Flat,.05f,Base);
	Piece(1,{0,0,63},{22,22,31},0x604434,Flat,.09f,Base);
	for (int I=0; I<3; ++I) Piece(1,{0,0,53.+I*7},{26,26,4},0xb77741,Flat,.1f,Base);
	Piece(2,{0,0,40},{82,82,28},0x356862,Flat,.14f,Base);
	Piece(1,{0,0,35},{96,96,6},0xab6534,Flat,.15f,Base);
	Piece(1,{0,0,31},{87,87,3},0xffda98,Flat,.21f,Base);
	Piece(1,{0,0,-29},{51,51,6},Cage,Flat,.12f,Base);
	for (int I=0; I<6; ++I)
	{
		const FVector Side=FRotator(0,I*60.,0).RotateVector({25,0,0});
		Piece(1,Side,{3,3,62},Cage,Flat,.12f,Base);
	}
	auto* Bulb=Piece(2,{0,0,3},{45,45,60},0xffc66d,Flat,1.f,Base);
	// Never change the shared palette entry when one light flickers.
	auto* Glass=UMaterialInstanceDynamic::Create(Paint,this);
	Glass->SetVectorParameterValue(TEXT("Paint"),FLinearColor(FColor(255,190,92)));
	Glass->SetScalarParameterValue(TEXT("Light"),4.5f);
	Bulb->SetMaterial(0,Glass);
	Fixture.Glass=Glass;
	Fixture.Light=Lamp(At-FVector(0,0,47),0xffaa57,LampPower,699.f);
}

FVector ABottomLife::ClearPath(FVector Start,FVector Delta,float Radius) const
{
	// One sweep per reaction. Props themselves have no collision and never block Pip.
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(ScrapLife),false,this);
	if (GetWorld()->SweepSingleByChannel(Hit,Start,Start+Delta,FQuat::Identity,ECC_Visibility,
		FCollisionShape::MakeSphere(Radius),Params))
		return Delta*FMath::Max(0.f,Hit.Time-.04f);
	return Delta;
}

void ABottomLife::Update(float Dt,ACheeseRiderPawn* Pip)
{
	if (!Pip || !Pip->IsSearching() || Pip->GetChapter()!=1 || Dt<=0) return;
	const FVector Feet=Pip->GetActorLocation()-FVector(0,0,70);
	for (FProp& Tin:Tins)
	{
		const double D=FVector::DistSquared(Feet,Tin.Home);
		if (D>FMath::Square(1600.))
		{
			if (Tin.Age>=0)
			{
				Tin.Age=-1;
				Tin.Pivot->SetRelativeLocationAndRotation(Tin.Home,FRotator(0,Tin.Heading,0));
			}
			continue;
		}
		if (Tin.Age>=1.f) continue;
		const FRotator Heading(0,Tin.Heading,0);
		if (Tin.Age<0)
		{
			if (D>FMath::Square(86.) || Pip->IsWalkingInAir()) continue;
			const FVector Away=(Tin.Home-Feet).GetSafeNormal2D();
			const FVector Axis=Heading.Vector()*FMath::Sign(FVector::DotProduct(Away,Heading.Vector()));
			const FVector Push=(Away*.48+Axis*.52).GetSafeNormal2D();
			Tin.Delta=ClearPath(Tin.Home,Push*153.,15.f);
			Tin.Age=0;
			if (auto* Audio=Pip->FindComponentByClass<UDepthAudio>()) Audio->RattleCan(Axis.Y>0 ? 1.f : .82f);
		}
		Tin.Age=FMath::Min(1.f,Tin.Age+Dt/.94f);
		const double T=Tin.Age;
		const double Slide=T*(2.-T);
		const double Bounce=FMath::Abs(FMath::Sin(3.*PI*T))*FMath::Square(1.-T);
		const double Roll=Slide*FVector::DotProduct(Tin.Delta,Heading.Vector())/CanRadius;
		const FQuat Spin=FQuat(FVector::RightVector,Roll);
		Tin.Pivot->SetRelativeLocationAndRotation(Tin.Home+Tin.Delta*Slide+FVector(0,0,18.*Bounce),Heading.Quaternion()*Spin);
	}
	for (FBeetle& Bug:Bugs)
	{
		const double D=FVector::DistSquared(Feet,Bug.Home);
		if (D>FMath::Square(1600.))
		{
			if (Bug.Age>=0)
			{
				Bug.Age=-1;
				Bug.Pivot->SetRelativeLocationAndRotation(Bug.Home,FRotator(0,Bug.Heading,0));
			}
			continue;
		}
		if (Bug.Age>=1.f) continue;
		if (Bug.Age<0)
		{
			if (D>FMath::Square(200.)) continue;
			const FVector Away=(Bug.Home-Feet).GetSafeNormal2D();
			const FVector Flee=FRotator(0,Bug.Turn,0).RotateVector(Away);
			Bug.Delta=ClearPath(Bug.Home+FVector(0,0,16),Flee*255.,14.f);
			Bug.Age=0;
		}
		Bug.Age=FMath::Min(1.f,Bug.Age+Dt/(.77f+.002f*FMath::Abs(Bug.Turn)));
		const double T=Bug.Age;
		const FVector Side=FVector::CrossProduct(FVector::UpVector,Bug.Delta.GetSafeNormal2D());
		const double Bend=FMath::Sin(T*5.*PI)*FMath::Sin(T*PI);
		const double Step=FMath::Sin(22.*PI*T);
		Bug.Pivot->SetRelativeLocationAndRotation(Bug.Home+Bug.Delta*(T*(1.67-.67*T))+Side*(9.*Bend),
			FRotator(0,Bug.Delta.Rotation().Yaw+13.*Bend,Step*4.));
		for (int I=0; I<2; ++I) Bug.Legs[I]->SetRelativeLocation(FVector((I?3.:-3.)*Step,0,0));
	}
	for (FFixture& Fixture:Fixtures)
	{
		if (FVector::DistSquared2D(Fixture.Base,Feet)>FMath::Square(690.))
		{
			if (Fixture.Age>=0)
			{
				Fixture.Light->SetIntensity(LampPower);
				Fixture.Glass->SetScalarParameterValue(TEXT("Light"),4.5f);
				Fixture.Age=-1;
			}
			continue;
		}
		if (Fixture.Age>=1.f) continue;
		if (Fixture.Age<0)
		{
			if (FVector::DistSquared2D(Fixture.Base,Feet)>FMath::Square(430.)) continue;
			Fixture.Age=0;
		}
		Fixture.Age+=Dt;
		const float T=Fixture.Age;
		// Two irregular dips and a short recovery, once per pass.
		const float A=1.f-FMath::SmoothStep(.025f,.103f,FMath::Abs(T-.12f));
		const float B=1.f-FMath::SmoothStep(.069f,.213f,FMath::Abs(T-.57f));
		const float Lit=1.f-.93f*A-.85f*B;
		Fixture.Light->SetIntensity(LampPower*Lit);
		Fixture.Glass->SetScalarParameterValue(TEXT("Light"),4.5f*Lit*Lit);
	}
}
