// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SpinningHazard.generated.h"

/**
 * Вращающийся кубик-угроза (Unity SpinningCube.cs).
 * Вращается вокруг Z со скоростью 90 °/с. Конфигурация из mapping.md.
 */
UCLASS(ClassGroup=(CheeseRoll), meta=(BlueprintSpawnableComponent))
class USpinningHazardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpinningHazardComponent();

	/** Скорость вращения, градусов/секунду (90 в Unity). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	float RotationSpeedDegPerSec = 90.f;

	/** Текущий угол вокруг Z (для проверки попадания). */
	float CurrentAngleDeg = 0.f;

	//~ UActorComponent
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;
	//~ End of UActorComponent
};
