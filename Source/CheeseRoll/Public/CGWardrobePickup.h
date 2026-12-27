#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CGWardrobePickup.generated.h"

class UStaticMeshComponent;
class USphereComponent;

/** A collectible placed off the racing line. The map sets the mesh and its offset. */
UCLASS()
class ACGWardrobePickup : public AActor
{
	GENERATED_BODY()
public:
	ACGWardrobePickup();

	UPROPERTY(EditAnywhere, Category = "CheeseRoll", meta = (ClampMin = "0", ClampMax = "3"))
	int32 SkinIndex = 0;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UStaticMeshComponent> Prize;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<USphereComponent> PickupZone;

	UFUNCTION()
	void Collect(AActor* Me, AActor* Other);
};
