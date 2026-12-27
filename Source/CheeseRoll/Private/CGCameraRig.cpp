// Copyright CheeseRoll. All Rights Reserved.

#include "CGCameraRig.h"
#include "CGGameState.h"
#include "CheeseRiderPawn.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace
{
	constexpr float MaxYaw = 55.f;
	constexpr float MinElevation = 17.f;
	constexpr float MaxElevation = 37.f;
	constexpr float ArmLength = 850.f;
}

ACameraRig::ACameraRig()
{
	PrimaryActorTick.bCanEverTick = true;
	// PlayerCameraManager samples the view between PostPhysics and PostUpdateWork.
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(SceneRoot);
	CameraComp->SetFieldOfView(76.f);
}

void ACameraRig::SetTarget(APawn* InTarget)
{
	Target = InTarget;
	bInitialized = false;
}

void ACameraRig::SetPortrait(bool bEnabled)
{
	if (bPortrait == bEnabled) return;
	bPortrait = bEnabled;
	bInitialized = false;
	CameraComp->SetFieldOfView(bPortrait ? 58.f : 76.f);
}

void ACameraRig::AddLookInput(float YawDeg, float PitchDeg)
{
	if (bPortrait) return;
	if (auto* Pip=Cast<ACheeseRiderPawn>(Target.Get()); Pip && Pip->IsSearching())
	{
		Pip->TurnOnFoot(YawDeg);
		Elevation = FMath::Clamp(Elevation - PitchDeg, MinElevation, MaxElevation);
		return;
	}
	// Clamp the stored angles too, so reversing at a limit takes effect immediately.
	Yaw = FMath::Clamp(Yaw + YawDeg, -MaxYaw, MaxYaw);
	Elevation = FMath::Clamp(Elevation - PitchDeg, MinElevation, MaxElevation);
}

void ACameraRig::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	APawn* Rider = Target.Get();
	if (!Rider) return;
	const FVector Pos = Rider->GetActorLocation();
	if (bPortrait)
	{
		const FVector Eye(423, -319, 119);
		FRotator Facing = (FVector(-56, 0, 61) - Eye).Rotation();
		Facing.Yaw -= 11.f;
		SetActorLocationAndRotation(Pos + Eye, Facing);
		return;
	}

	const auto* Pip = Cast<ACheeseRiderPawn>(Rider);
	if (Pip && Pip->IsPrologue())
	{
		const int32 Beat=Pip->GetStoryBeat();
		const double T=Pip->GetBeatTime();
		FVector Eye, Aim;
		double Tilt=0.;
		if (Beat==1 && T<2.85)
		{
			// Start on Pip's face as the hub rolls into the foreground.
			const double U=FMath::SmoothStep(0.,2.85,T);
			Eye=Pos+FVector(289.+82.*U,254.-320.*U,-8.+42.*U);
			Aim=Pos+FVector(0.,64.+70.*U,1.);
		}
		else if (Beat==1 && T<6.4)
		{
			const double U=FMath::SmoothStep(2.85,6.4,T);
			Eye=Pos+FVector(-380.+38.*U,218.-331.*U,157.-88.*U);
			Aim=Pos+FVector(0.,181.,-5.);
		}
		else if (Beat==1 && T<10.65)
		{
			const double U=(T-6.4)/4.25;
			const double H=FMath::Clamp((T-7.52)/.96,0.,1.);
			Eye=Pos+FVector(339.+39.*U,-109.-235.*U,54.+101.*U-202.*H*(1.-H));
			Aim=Pos+FVector(-43.,147.,-10.-123.*H*(1.-H));
		}
		else if (Beat==1 && T<14.15)
		{
			const double U=FMath::SmoothStep(10.65,14.15,T);
			Eye=Pos+FVector(-123.+114.*U,-395.,311.-133.*U);
			Aim=Pos+FVector(0.,124.,-25.);
		}
		else if (Beat==1 || (Beat==2 && T<1.32))
		{
			const double U=Beat==1?(T-14.15)/2.17:(.85+T)/2.17;
			Eye=Pos+FVector(336.+44.*U,-89.+171.*U,186.+293.*U);
			Aim=Pos+FVector(0.,116.-103.*U,-28.-62.*U);
			Tilt=5.*U;
		}
		else if (Beat==2)
		{
			const double U=(T-1.32)/5.18;
			const double D=1.57+2.81*U;
			const double Radius=348.-102.*FMath::Sin(U*PI);
			Eye=Pos+FVector(Radius*FMath::Cos(D),Radius*FMath::Sin(D),-161.+510.*U);
			Aim=Pos+FVector(0.,0.,-22.);
			Tilt=13.*FMath::Sin(6.28*U);
		}
		else
		{
			const double Rise=FMath::SmoothStep(2.5,5.45,T);
			const double U=FMath::SmoothStep(5.2,9.5,T);
			const double D=-.76-2.38159*U;
			const double Radius=218.+54.*Rise+105.4*U;
			Eye=Pos+FVector(Radius*FMath::Cos(D),Radius*FMath::Sin(D),37.+46.*Rise+77.*U);
			Aim=Pos+FVector(-24.+24.*Rise+84.*U,0.,-34.+36.*Rise+14.*U);
		}
		FRotator Shot=(Aim-Eye).Rotation();
		Shot.Roll=Tilt;
		SetActorLocationAndRotation(Eye,Shot);
		bInitialized=false;
		return;
	}
	if (Pip && Pip->GetChapter()==5)
	{
		const double T=Pip->GetBeatTime();
		FVector Eye,Aim;
		if (T<8.65)
		{
			const double K=FMath::SmoothStep(0.,8.65,T);
			Eye=Pos+FVector(-643.,232.-552.*K,300.-119.*K);
			Aim=Pos+FVector(0,-121.+121.*K,86.);
		}
		else if (T<10.95)
		{
			const double U=FMath::SmoothStep(8.65,10.95,T);
			Eye=Pos+FVector(282.-71.*U,-214.-80.*U,157.+48.*U);
			Aim=Pos+FVector(0.,3.,88.);
		}
		else
		{
			// Hold on Pip and Gouda, framed against the open sky.
			const double U=FMath::SmoothStep(10.95,15.,T);
			Eye=Pos+FVector(-118.-145.*U,338.+247.*U,108.-49.*U);
			Aim=Pos+FVector(0.,0.,91.-26.*U);
		}
		SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
		return;
	}
	// No angular or planar lag. Cushion only short vertical impacts and snap on respawn.
	const double Dz = FollowZ - Pos.Z;
	const double Lag = bInitialized && FMath::Abs(Dz) < 100. ? Dz * FMath::Exp(-32. * DeltaTime) : 0.;
	FollowZ = Pos.Z + FMath::Clamp(Lag, -14., 14.);
	bInitialized = true;
	const bool bWalk=Pip && Pip->IsOnFoot();
	const FVector Pivot(Pos.X, Pos.Y, FollowZ + (bWalk ? 0. : 62.));

	// Orbit the rider in the track frame. The physics capsule spins on several axes.
	const auto* Run = GetWorld()->GetGameState<ACheeseRollGameState>();
	const double TrackYaw = Run ? Run->GetRouteFrame(Pos).Yaw : 0.;
	const bool Inspect=Pip && Pip->IsInPuzzle();
	FRotator View(Pip && Pip->IsAtConsole() ? -21.f : Inspect ? -FMath::Max(Elevation,31.f) : -Elevation, bWalk ? Pip->GetWalkYaw() : TrackYaw + Yaw, 0.);
	FVector Eye = Pivot - View.Vector() * (Pip && Pip->IsAtConsole() ? 521.f : Inspect ? 559.f : bWalk ? 410.f : ArmLength);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RiderCamera), false, Rider);
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, Pivot, Eye, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(20.f), Params) && !Hit.bStartPenetrating)
	{
		Eye = Hit.Location;
	}
	// Frame the mouse a little below centre so the next landing stays visible.
	View.Pitch += 6.5f;
	SetActorLocationAndRotation(Eye, View);
}
