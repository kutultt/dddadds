// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CGCameraRig.generated.h"

class USceneComponent;
class UCameraComponent;

/**
 * Камера следования (порт CameraRig.cs, mapping.md 2.3).
 * Плавное следование сзади и сверху за пионом, без мышиного лупа.
 * Offset (−380, 0, 220) см = Unity (0, 0.55, −0.95) м ×4 с ремапом осей;
 * LookUp 60 см = 0.15 м ×4; Smooth 6 (1/с) — без изменений.
 */
UCLASS()
class ACameraRig : public AActor
{
	GENERATED_BODY()

public:
	ACameraRig();

	/** Цель следования (пион). */
	void SetTarget(APawn* InTarget);

protected:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UCameraComponent> CameraComp;

	/** Смещение камеры относительно цели (UE см, ремап осей). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Camera")
	FVector Offset = FVector(-380.f, 0.f, 220.f);

	/** Скорость сглаживания (Lambda, 1/с) — как Unity smooth. */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Camera")
	float Smooth = 6.f;

	/** Точка взгляда: цель + LookUp вверх (см). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Camera")
	float LookUp = 60.f;

private:
	TWeakObjectPtr<APawn> Target;

	/** Первый тик: камера сразу на месте (без «подлёта» из нуля). */
	bool bInitialized = false;
};
