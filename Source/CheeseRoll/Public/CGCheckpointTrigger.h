// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "CGCheckpointTrigger.generated.h"

class ACheeseRollGameState;

/**
 * Триггер контрольной точки (Unity Checkpoint.cs).
 * Box Volume 360x1160x500 (x100 -> 36000 x 116000 x 50000).
 * При входе игрока сообщает GameState новый индекс.
 */
UCLASS()
class ACGCheckpointTrigger : public AActor
{
	GENERATED_BODY()

public:
	ACGCheckpointTrigger();

	/** Индекс контрольной точки (0 = старт). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	int32 CheckpointIndex = 0;

	/** Финишный триггер (mapping.md §2.4): вместо чекпоинта зовёт NotifyFinished. */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	bool IsFinish = false;

	/** Точка появления после падения (local; спавним в мире). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	FVector RespawnOffset = FVector::ZeroVector;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UBoxComponent> Box;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);
};
