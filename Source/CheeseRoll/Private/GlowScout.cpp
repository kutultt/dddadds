#include "GlowScout.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

void AGlowScout::BeginPlay()
{
	Super::BeginPlay();
	Piece(2,{0,0,0},{12,8,8},0x41372a);
	Piece(2,{-6,0,0},{10,8,9},0xf6ea82,FRotator::ZeroRotator,6.f);
	Piece(2,{6,0,2},{7,9,7},0x322319);
	for(double S:{-1.,1.})
	{
		Piece(2,{8,S*3,3},{3,2,3},0x1e1413);
		Wings.Add(Piece(2,{-1,7*S,3},{13,10,1.2},0xceee98,FRotator::ZeroRotator,.41f));
	}
	Glow=Lamp({0,0,10},0xffe799,21,545);
	Glow->SetSourceRadius(28.f);
	for(int J=0;J<9;++J)
	{
		auto* Spark=Piece(2,{0,0,0},{2,2,2},0xeafd85,FRotator::ZeroRotator,2.1f);
		Spark->SetCastShadow(false);
		Sparks.Add(Spark);
	}
}

void AGlowScout::Fly(FVector Origin,FVector Destination)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(Firefly),false,this);
	FHitResult Hit;
	const FVector Start=Origin+FVector(0,0,70);
	Goal=Start+(Destination-Start).GetClampedToMaxSize(847.);
	if(GetWorld()->SweepSingleByChannel(Hit,Start,Goal,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(19.f),Params))
		Goal=Hit.Location-42.*(Goal-Start).GetSafeNormal();
	Flight=0;
}

void AGlowScout::Follow(float Dt,FVector Pivot,float Yaw)
{
	Age+=Dt;
	Flight+=Dt;
	const double S=FMath::Sin(3.2*Age);
	const FVector Perch=Pivot+FRotator(0,Yaw,0).RotateVector(FVector(65.+S*16.,-74.+13.*FMath::Cos(Age*2.),69.+12.*S));
	const double W=FMath::SmoothStep(0.,1.13,double(Flight))*(1.-FMath::SmoothStep(2.46,3.8,double(Flight)));
	const FVector Destination=FMath::Lerp(Perch,Goal,W)+FVector(0,17.*W*S,58.*W+12.*S);
	const FVector Before=GetActorLocation();
	const FVector Next=FVector::DistSquared(Before,Destination)>1600.*1600.?Destination:FMath::VInterpTo(Before,Destination,Dt,12.f);
	SetActorLocation(Next);
	Glow->SetIntensity((15.f+S*3.f)*(1.f+2.2f*W));
	for (int32 I=0;I<Wings.Num();++I)
		Wings[I]->SetRelativeRotation(FRotator(0,(I ? 1. : -1.)*23.,(I ? 1. : -1.)*58.*FMath::Sin(68.*Age)));
	for (int32 I=0;I<Sparks.Num();++I)
	{
		const double T=FMath::Fmod(.78*Age+I*.111,1.);
		const double A=14.*T+I*23.;
		Sparks[I]->SetRelativeLocation(.69*T*W*(Pivot-Next)+FVector(18.*FMath::Sin(A),16.*FMath::Cos(A),T*39.-10.));
		Sparks[I]->SetRelativeScale3D(FVector(.019*(.48+W)*FMath::Sin(T*PI)));
	}
}