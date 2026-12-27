#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CGLaunchPad.generated.h"

class UStaticMeshComponent;

/** Collision stays at the mouth of the toaster or the rim of the trampoline.
 *  Only the bread or elastic bed follows the spring animation. */
UCLASS()
class ACGLaunchPad : public AActor
{
	GENERATED_BODY()

public:
	ACGLaunchPad();
	float Fire(float ImpactSpeed);

	UPROPERTY(VisibleAnywhere, Category="Picnic")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category="Picnic")
	TObjectPtr<UStaticMeshComponent> Surface;

	UPROPERTY(VisibleAnywhere, Category="Picnic")
	TObjectPtr<UStaticMeshComponent> Landing;

	UPROPERTY(EditAnywhere, Category="Picnic")
	bool bToaster = false;

	UPROPERTY(EditAnywhere, Category="Picnic", meta=(ClampMin="1"))
	float LaunchSpeed = 1265.f;

protected:
	virtual void Tick(float DeltaTime) override;

private:
	float SpringTime = 0.f;
};
