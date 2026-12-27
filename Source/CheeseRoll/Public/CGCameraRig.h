// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CGCameraRig.generated.h"

class USceneComponent;
class UCameraComponent;

/** Chase camera and the close three-quarter portrait used on the main menu. */
UCLASS()
class ACameraRig : public AActor
{
	GENERATED_BODY()

public:
	ACameraRig();

	/** Цель следования (пион). */
	void SetTarget(APawn* InTarget);
	void SetPortrait(bool bEnabled);

	/** Input in degrees, positive looks right or up. */
	void AddLookInput(float YawDeg, float PitchDeg);

protected:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UCameraComponent> CameraComp;

private:
	TWeakObjectPtr<APawn> Target;
	bool bInitialized = false;
	bool bPortrait = false;
	double FollowZ = 0.;
	float Yaw = 12.f;
	float Elevation = 23.f;
};
