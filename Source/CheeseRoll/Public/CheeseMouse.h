#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CheeseRollTypes.h"
#include "Anim/MouseGait.h"
#include "CheeseMouse.generated.h"

class UPoseableMeshComponent;
class USkeletalMeshComponent;
class USkeletalMesh;

/** The visual rider follows the wheel after physics. All clothing shares its pose. */
UCLASS()
class ACheeseMouse : public AActor
{
	GENERATED_BODY()

public:
	ACheeseMouse();
	virtual void Tick(float DeltaTime) override;

	/** Надеть/снять набор скинов (вызывает контроллер из профиля). */
	void SetEquippedSkins(const TArray<ECheeseSkin>& InSkins);

	/** Меши грузятся в BeginPlay (ассеты появляются после python-импорта); вызов повторять безопасно. */
	void LoadMeshes();
	void SetActing(int32 Beat, float Sec, bool bSniff) { Gait.SetActing(Beat, Sec, bSniff); }
	void SetPuzzlePose(bool bWeight, bool bChewing, bool bCarrying) { Gait.SetPuzzlePose(bWeight, bChewing, bCarrying); }
	void UpdateGait(float DeltaTime, float Travel, const FVector& Velocity, bool bGrounded, float Charge, float StandHeight, float Tilt, float PitchLean = 0.f, bool bWalking = false, float LieDown = 0.f);
	void ResetGait() { Gait.Reset(); }

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UPoseableMeshComponent> MouseMesh;

protected:
	virtual void BeginPlay() override;

private:
	FMouseGait Gait;

	// Аксессуары (видимы только при надевании).
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> HatComp;
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> JacketComp;
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> PantsComp;
};
