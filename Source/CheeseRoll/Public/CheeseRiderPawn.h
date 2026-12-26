#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CheeseRollTypes.h"
#include "CheeseRiderPawn.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class ACheeseMouse;
class ACheeseRollGameState;

/**
 * Игрок: сыр-каток с мышью сверху (порт CheeseRider.cs, 1:1 torque-модель).
 *
 * Оси UE (ремап из mapping.md): трасса вдоль +X, ось цилиндра сыра вдоль Y, верх +Z.
 * Капсула R=70/H=140 (=2R) эквивалентна сфере — ориентация капсулы не важна.
 *
 * Управление приходит из ACheeseRollPlayerController (Enhanced Input):
 *   RollInput (-1..1): + вперёд (обод ω·R ≈ 980 см/с при 14 рад/с), − назад.
 *   SteerInput (-1..1): руление вокруг Z (знаки как в Unity: A=+1 — проверить плейтестом, риск №5).
 *   JumpStarted/JumpReleased: накопительный прыжок F4 (заряд 0..1 за ChargeTime, отпустил — импульс).
 *   SprintInput: бег F7 (×1.5 к maxRollSpeed, Shift/L3).
 *
 * Физика: угловая скорость правится напрямую (эквивалент Unity AddTorque(ForceMode.VelocityChange):
 * Δω задаётся явно, масса/инерция не участвуют). Тик в TG_PrePhysics (до шага физики).
 */
UCLASS()
class ACheeseRiderPawn : public APawn
{
	GENERATED_BODY()

public:
	ACheeseRiderPawn();

	virtual void Tick(float DeltaTime) override;

	// --- Ввод (вызывает контроллер) ---
	void RollInput(float Value);
	void SteerInput(float Value);
	void JumpStarted();
	void JumpReleased();
	void SprintInput(bool bInSprint);
	void RespawnRequested();

	// --- API для UI/HUD (контракт с UI-агентом) ---
	/** Заряд накопительного прыжка 0..1 (жёлтая полоска HUD, F4). */
	UFUNCTION(BlueprintCallable, Category = "CheeseRoll")
	float GetChargeAlpha() const { return ChargeAlpha; }

	/** Надеть скины мыши (профиль из SaveGame; F5). */
	UFUNCTION(BlueprintCallable, Category = "CheeseRoll")
	void SetEquippedSkins(const TArray<ECheeseSkin>& InSkins);

	/** Телепорт (порт CheeseRider.TeleportTo): позиция + обнуление скоростей. */
	void TeleportTo(const FVector& Pos);

	bool IsGrounded() const { return bGrounded; }
	ACheeseMouse* GetMouseActor() const { return MouseActor; }

protected:
	virtual void BeginPlay() override;

	// --- Компоненты ---
	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UCapsuleComponent> CapsuleComp;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UStaticMeshComponent> CheeseMeshComp;

	// --- Физика (mapping 2.1) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float WheelRadius = 70.f; // см (R=0.70 м по спеке)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float MassKg = 2.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float AngularDamping = 0.3f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float LinearDamping = 0.05f;

	// --- Скорости (угловые — как в Unity; линейные ободные ≈ ω·R) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float MaxRollSpeed = 14.f; // рад/с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float MaxReverseSpeed = 5.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float MaxYawRate = 2.2f; // рад/с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float RollAccel = 20.f; // рад/с²

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float RollDecel = 14.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float YawAccel = 8.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float SprintMultiplier = 1.5f; // F7: бег ×1.5

	// --- Прыжок (F4 накопительный) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float JumpImpulse = 1000.f; // кг·см/с (Δv=500 см/с → высота ≈127 см; стартовая точка ×2)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float JumpCooldown = 0.4f; // с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float ChargeTime = 1.2f; // с: 0→1 заряд

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float MinJumpFraction = 0.45f; // тап = минимальный прыжок (доля полного импульса)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float CoyoteTime = 0.15f; // с: прощение «сорвался с края»

	// --- Проверка земли ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Ground")
	float GroundCheckDist = 150.f; // см (R 70 + запас 80)

	// --- Мышь (визуал) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float MouseStandHeight = 71.f; // см: опора = R сыра над центром + зазор ≈1

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float BobFrequency = 12.f; // рад/с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float BobAmplitude = 1.6f; // см (×4)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float BobSpeedThreshold = 40.f; // см/с (×2)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float BobSpeedRange = 400.f; // см/с (×2)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float MouseYawSmooth = 10.f; // 1/с (LerpAngle)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float MouseYawSpeedSqThreshold = 800.f; // (см/с)², порог ≈28 см/с (×2)

	// --- Меши ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mesh")
	FSoftObjectPath CheeseMeshPath; // по умолчанию /Game/Models/Cheese.Cheese

private:
	float RollValue = 0.f;
	float SteerValue = 0.f;
	bool bSprint = false;

	bool bGrounded = false;
	float TimeSinceGrounded = 0.f;
	float TimeSinceJump = 1000000.f; // «бесконечность»: кулдаун прыжка уже прошёл

	bool bCharging = false;
	float ChargeAlpha = 0.f;

	float MouseYaw = 0.f;
	float BobPhase = 0.f;

	UPROPERTY()
	TObjectPtr<ACheeseMouse> MouseActor;

	// Скины, применённые до спавна мыши (применятся в BeginPlay).
	TArray<ECheeseSkin> PendingSkins;

	mutable TWeakObjectPtr<ACheeseRollGameState> GameStateCache;

	void ApplyWheelPhysics(float DeltaTime);
	void UpdateCharge(float DeltaTime);
	void UpdateMouseVisual(float DeltaTime);
	ACheeseRollGameState* GetRunState() const;
	void NotifyFirstMove();
};
