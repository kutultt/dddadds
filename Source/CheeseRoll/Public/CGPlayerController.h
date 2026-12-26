// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CGPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UCheeseRollProfile;
class ACheeseRiderPawn;
struct FInputActionValue;

/** Пауза (Esc / Gamepad Menu): UI-меню подписывается на этот делегат. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPauseToggleRequested);

/**
 * Игровой контроллер (порт обвязки ввода Unity → Enhanced Input, F1).
 *
 * Действия создаются кодом (без .uasset):
 *   RollAction  (Axis1D, Cumulative): W/S + левый стик Y (StickAction отдельно).
 *   SteerAction (Axis1D, Cumulative): A/D + левый стик X.
 *   JumpAction / SprintAction / RespawnAction / PauseAction (Boolean).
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

	UPROPERTY()
	TObjectPtr<UInputAction> JumpAction;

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

	void CreateActions();
	void RebuildMappingContext();
	void ApplyGraphicsFromProfile();

	// --- Обработчики Enhanced Input ---
	void OnRollTriggered(const FInputActionValue& Value);
	void OnRollCompleted();
	void OnSteerTriggered(const FInputActionValue& Value);
	void OnSteerCompleted();
	void OnStickTriggered(const FInputActionValue& Value);
	void OnStickCompleted();
	void OnJumpStarted();
	void OnJumpReleased();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnRespawn();
	void OnPause();
};
