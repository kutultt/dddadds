// Copyright CheeseRoll. All Rights Reserved.

#include "SpinningHazard.h"

USpinningHazardComponent::USpinningHazardComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void USpinningHazardComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	CurrentAngleDeg = FMath::Fmod(CurrentAngleDeg + RotationSpeedDegPerSec * DeltaTime, 360.f);

	if (AActor* Owner = GetOwner())
	{
		Owner->AddActorLocalRotation(FRotator(0.f, 0.f, RotationSpeedDegPerSec * DeltaTime), false, nullptr, ETeleportType::None);
	}
}
