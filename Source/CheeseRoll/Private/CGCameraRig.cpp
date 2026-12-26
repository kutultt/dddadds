// Copyright CheeseRoll. All Rights Reserved.

#include "CGCameraRig.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraComponent.h"

ACameraRig::ACameraRig()
{
	PrimaryActorTick.bCanEverTick = true;
	// После физики и тиков gameplay: камера следует за уже сдвинувшимся пионом.
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(SceneRoot);
	CameraComp->SetFieldOfView(60.f);
}

void ACameraRig::SetTarget(APawn* InTarget)
{
	Target = InTarget;
	bInitialized = false;
}

void ACameraRig::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	APawn* TargetPawn = Target.Get();
	if (!TargetPawn)
	{
		return;
	}

	const FVector TargetPos = TargetPawn->GetActorLocation();
	const FVector DesiredPos = TargetPos + Offset;

	// Unity: Lerp/Slerp с t = smooth * Time.deltaTime (ограничено 0..1).
	const float Alpha = FMath::Clamp(Smooth * DeltaTime, 0.f, 1.f);

	FVector NewPos;
	if (!bInitialized)
	{
		NewPos = DesiredPos;
		bInitialized = true;
	}
	else
	{
		NewPos = FMath::Lerp(GetActorLocation(), DesiredPos, Alpha);
	}
	SetActorLocation(NewPos, false, nullptr, ETeleportType::TeleportPhysics);

	// Взгляд на цель + LookUp вверх (Unity LookRotation с up = Vector3.up).
	const FVector LookPos = TargetPos + FVector::UpVector * LookUp;
	const FVector Dir = (LookPos - NewPos).GetSafeNormal();
	if (!Dir.IsNearlyZero())
	{
		const FRotator DesiredRot = Dir.Rotation();
		const FRotator CurRot = GetActorRotation();

		FRotator NewRot;
		NewRot.Pitch = FMath::Lerp(CurRot.Pitch, DesiredRot.Pitch, Alpha);
		// Yaw — через кратчайшую дугу (иначе вращение через 180°).
		NewRot.Yaw = CurRot.Yaw + FMath::FindDeltaAngleDegrees(CurRot.Yaw, DesiredRot.Yaw) * Alpha;
		NewRot.Roll = 0.f;

		SetActorRotation(NewRot, ETeleportType::TeleportPhysics);
	}
}
