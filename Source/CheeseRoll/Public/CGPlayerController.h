// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CGPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UCheeseRollProfile;
class ACheeseRiderPawn;
class ACameraRig;
struct FInputActionValue;

/** Пауза (Esc / Gamepad Menu): UI-меню подписывается на этот делегат. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPauseToggleRequested);

/**
 * Игровой контроллер (порт обвязки ввода Unity → Enhanced Input, F1).
 *
 * Действия создаются кодом (без .uasset):
 *   RollAction  (Axis1D, Cumulative): W/S + левый стик Y (StickAction отдельно).
 *   SteerAction (Axis1D, Cumulative): A/D + левый стик X.
 *   JumpAction / PuzzleUseAction / SprintAction / RespawnAction / PauseAction (Boolean).
 * Привязки клавиш берём из профиля (ремап F1/F2); стик — фиксированный
 * (аналоговая ось не ремапится, только масштаб чувствительности).
 */
UCLASS()
class ACheeseRollPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACheeseRollPlayerController();

	/** Применить профиль: биндинги, чувствительность, графика, скины. Вызывается UI и GameMode. */
	void ApplyProfile(UCheeseRollProfile* InProfile);

	UCheeseRollProfile* GetProfile() const { return Profile; }

	/** Пауза: UI-меню подписывается (открывает/закрывает меню, стапит игру). */
	UPROPERTY(BlueprintAssignable, Category = "CheeseRoll")
	FOnPauseToggleRequested OnPauseToggleRequested;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;

	// --- Действия Enhanced Input (созданы в коде) ---
	UPROPERTY()
	TObjectPtr<UInputAction> RollAction;

	UPROPERTY()
	TObjectPtr<UInputAction> SteerAction;

	/** Левый стик: Axis2D (X — руль, Y — вперёд/назад), фиксированная привязка Gamepad_Left2D. */
	UPROPERTY()
	TObjectPtr<UInputAction> StickAction;

	/** Правый стик: Axis2D — обзор камеры (орбита вокруг пиона), фиксированная привязка Gamepad_Right2D. */
	UPROPERTY()
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY()
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY()
	TObjectPtr<UInputAction> PuzzleUseAction;

	UPROPERTY()
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY()
	TObjectPtr<UInputAction> RespawnAction;

	UPROPERTY()
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY()
	TObjectPtr<UCheeseRollProfile> Profile;

	// --- Последние значения ввода ( combining в Tick ) ---
	float KbRollValue = 0.f;
	float KbSteerValue = 0.f;
	FVector2D StickValue = FVector2D::ZeroVector;
	float StickScale = 1.f;
	FVector2D LookStickValue = FVector2D::ZeroVector;

	void CreateActions();
	void RebuildMappingContext();
	void ApplyGraphicsFromProfile();

	/** Обзор камеры: мышь (free-look) + правый стик → орбита ACameraRig. Только в игровом режиме ввода. */
	void ApplyCameraLook(float DeltaTime);

	// --- Обработчики Enhanced Input ---
	void OnRollTriggered(const FInputActionValue& Value);
	void OnRollCompleted();
	void OnSteerTriggered(const FInputActionValue& Value);
	void OnSteerCompleted();
	void OnStickTriggered(const FInputActionValue& Value);
	void OnStickCompleted();
	void OnLookTriggered(const FInputActionValue& Value);
	void OnLookCompleted();
	void OnJumpStarted();
	void OnJumpReleased();
	void OnPuzzleUseStarted();
	void OnPuzzleUseReleased();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnRespawn();
	void OnPause();
};
