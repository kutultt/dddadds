// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "CGCheckpointTrigger.generated.h"

class ACheeseRollGameState;

/** Exit trigger. The class name remains stable for existing serialized maps. */
UCLASS()
class ACGCheckpointTrigger : public AActor
{
	GENERATED_BODY()

public:
	ACGCheckpointTrigger();

	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	bool IsFinish = false;

	/** Offset from the trigger centre to the wheel at the exit. */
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
