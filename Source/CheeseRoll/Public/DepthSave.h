#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DepthSave.generated.h"

/** One forward-only campaign. Only an orderly exit may write an exact wheel state. */
UCLASS()
class UDepthSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Version=1;
	UPROPERTY() int32 Chapter=0;
	UPROPERTY() uint8 Memories=0;
	UPROPERTY() int32 Falls=0;
	UPROPERTY() float Seconds=0.f;
	UPROPERTY() float Peak=0.f;
	UPROPERTY() bool bResumeWheel=false;
	UPROPERTY() FVector Location=FVector::ZeroVector;
	UPROPERTY() FVector Velocity=FVector::ZeroVector;
	UPROPERTY() FVector Angular=FVector::ZeroVector;
	UPROPERTY() FVector2D Balance=FVector2D::ZeroVector;
	UPROPERTY() FVector2D Rate=FVector2D::ZeroVector;
	UPROPERTY() float Edge=0.f;
	UPROPERTY() float Slip=-1.f;
	UPROPERTY() FVector Side=FVector::ZeroVector;
	UPROPERTY() float Sway=0.f;
	static UDepthSave* Read();
	static FString Slot() { return TEXT("CheeseRollDepths"); }
};
