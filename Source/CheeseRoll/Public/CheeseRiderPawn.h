#pragma once

#include "CoreMinimal.h"
#include <bit>
#include "GameFramework/Pawn.h"
#include "CheeseRollTypes.h"
#include "CheeseRiderPawn.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class ACheeseMouse;
class ADepthNode;
class ACheeseRollGameState;

/**
 * Игрок: сыр-каток с мышью сверху (катится по поверхности и сохраняет инерцию в полёте).
 *
 * Оси UE (ремап из mapping.md): трасса вдоль +X, ось цилиндра сыра вдоль Y, верх +Z.
 * Капсула R=70/H=140 (=2R) эквивалентна сфере — ориентация капсулы не важна.
 *
 * Управление приходит из ACheeseRollPlayerController (Enhanced Input):
 *   RollInput (-1..1): + вперёд (обод ω·R ≈ 980 см/с при 14 рад/с), − назад.
 *   SteerInput (-1..1): боковое качение, D = +Y.
 *   JumpStarted/JumpReleased: накопительный прыжок F4 (заряд 0..1 за ChargeTime, отпустил — импульс).
 *   SprintInput: бег F7 (×1.5 к maxRollSpeed, Shift/L3).
 *
 * Тик в TG_PrePhysics. После контакта колесо может зарядить обычный прыжок или оттолкнуться от пружины.
 */
UCLASS()
class ACheeseRiderPawn : public APawn
{
	GENERATED_BODY()

public:
	ACheeseRiderPawn();

	virtual void Tick(float DeltaTime) override;
	void UpdateRiderVisuals(float DeltaTime);
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// --- Ввод (вызывает контроллер) ---
	void RollInput(float Value);
	void SteerInput(float Value);
	void JumpStarted();
	void JumpReleased();
	void SprintInput(bool bInSprint);
	void RespawnRequested();
	void PuzzleUseStarted();
	void PuzzleUseReleased();
	bool IsInPuzzle() const { return ActiveRoom || ActiveCrossing || ActiveRun || ActiveLock; }
	bool IsAtConsole() const { return ActiveLock!=nullptr; }
	int32 RunKind() const { return ActiveRun ? CrossingId-3 : 0; }
	bool IsTransported() const { return bOnTrolley; }
	int32 ConsoleKind() const { return LockKind; }
	int32 GetMemoryCount() const { return std::popcount(MemoryMask); }
	int32 CrossingType() const { return CrossingId; }
	bool IsWalkingInAir() const { return IsSearching() && !FeetDown; }

	// --- API для UI/HUD (контракт с UI-агентом) ---
	/** Заряд накопительного прыжка 0..1 (жёлтая полоска HUD, F4). */
	UFUNCTION(BlueprintCallable, Category = "CheeseRoll")
	float GetChargeAlpha() const { return ChargeAlpha; }

	/** Надеть скины мыши (профиль из SaveGame; F5). */
	UFUNCTION(BlueprintCallable, Category = "CheeseRoll")
	void SetEquippedSkins(const TArray<ECheeseSkin>& InSkins);

	/** Телепорт (порт CheeseRider.TeleportTo): позиция + обнуление скоростей. */
	using APawn::TeleportTo;
	void TeleportTo(const FVector& Pos);

	void BeginAdventure(bool bResume=false);
	void SaveOnExit();
	void ReachRim();
	bool SaveDepths(bool bExact=false) const;
	int32 GetChapter() const { return Chapter; }
	const FString& GetFootPrompt() const { return FootPrompt; }
	const FString& GetFootHint() const { return FootHint; }
	float GetWalkYaw() const { return WalkYaw; }
	void TurnOnFoot(float Delta) { WalkYaw=FMath::UnwindDegrees(WalkYaw+Delta); }
	bool IsOnFoot() const { return StoryBeat != 0; }
	bool IsPrologue() const { return StoryBeat >= 1 && StoryBeat <= 3; }
	bool IsSearching() const { return StoryBeat == 4; }
	int32 GetStoryBeat() const { return StoryBeat; }
	float GetBeatTime() const { return BeatTime; }
	float GetFadeAlpha() const { return FadeAlpha; }
	bool CanGrab() const { return GrabTime > 0.f && RemountTime < 0.f; }
	FVector2D GetBalance() const { return Balance; }
	bool HasSlipped() const { return SlipTime >= 0.f; }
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
	float WheelRadius = CheeseRollScale::WheelRadius; // см (R=0.70 м по спеке)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float MassKg = 2.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float AngularDamping = 0.3f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Physics")
	float LinearDamping = 0.035f;

	// --- Скорости (угловые — как в Unity; линейные ободные ≈ ω·R) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float MaxRollSpeed = 14.f; // рад/с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float MaxReverseSpeed = 5.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float SideSpeed = 365.f; // см/с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float RollAccel = 18.5f; // рад/с²

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float RollDecel = 17.f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float SideAccel = 1450.f; // см/с²

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Speed")
	float SprintMultiplier = 1.5f; // F7: бег ×1.5

	// --- Прыжок (F4 накопительный) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float JumpImpulse = 1570.f; // 2 kg wheel, 785 cm/s at full charge

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float JumpCooldown = 0.2f; // с

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float ChargeTime = 0.54f; // seconds to full charge

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float MinJumpFraction = 0.30f; // тап = минимальный прыжок (доля полного импульса)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Jump")
	float CoyoteTime = 0.15f; // с: прощение «сорвался с края»

	// --- Проверка земли ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Ground")
	float GroundCheckDist = 77.f;

	// --- Мышь (визуал) ---
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float MouseStandHeight = 69.65f;

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float MouseYawSmooth = 10.f; // 1/с (LerpAngle)

	UPROPERTY(EditAnywhere, Category = "CheeseRoll|Mouse")
	float MouseYawSpeedSqThreshold = 800.f; // (см/с)², порог ≈28 см/с (×2)

private:
	int32 Chapter = 0;
	UPROPERTY() TArray<TObjectPtr<class ABottomCrossing>> Crossings;
	UPROPERTY() TObjectPtr<class ABottomCrossing> ActiveCrossing;
	UPROPERTY() TObjectPtr<class ABottomLife> Life;
	UPROPERTY() TObjectPtr<class ABottomFinds> Finds;
	uint8 MemoryMask=0;
	float SniffTime=0;
	int32 CrossingId=0;
	void UpdateDistrict(float Dt);
	void Smell();
	int32 TestRoom=0;
	UPROPERTY() TArray<TObjectPtr<ADepthNode>> Stations;
	UPROPERTY() TMap<TObjectPtr<ADepthNode>,TObjectPtr<class AScrapRun>> Runs;
	UPROPERTY() TMap<TObjectPtr<ADepthNode>,TObjectPtr<class ALockBench>> Locks;
	UPROPERTY() TMap<TObjectPtr<ADepthNode>,TObjectPtr<ADepthNode>> LinkedGates;
	UPROPERTY() TObjectPtr<class AScrapRun> ActiveRun;
	UPROPERTY() TObjectPtr<class ALockBench> ActiveLock;
	UPROPERTY() TObjectPtr<ADepthNode> LockNode;
	UPROPERTY() TObjectPtr<class AGlowScout> Scout;
	int32 LockKind=0;
	bool bOnTrolley=false;
	float Grace=0.f, EarlyJump=0.f;
	TMap<int32,float> Waiting;
	void InitWorkshop();
	void FindStation();
	void UpdateConsole(float Dt);
	void LaunchScout();
	UPROPERTY() TArray<TObjectPtr<class ABottomRoom>> Rooms;
	UPROPERTY() TObjectPtr<class ABottomRoom> ActiveRoom;
	bool FeetDown=true;
	double UpSpeed=0;
	void InitRooms();
	void ResetRoom();
	void FootJump();
	bool bExitWritten=false;
	void RestoreDepths(const class UDepthSave& File);
	float WalkYaw = 0.f;
	float HintTime = 0.f;
	FString FootPrompt;
	FString FootHint;
	UPROPERTY() TArray<TObjectPtr<ADepthNode>> DepthNodes;
	UPROPERTY() TObjectPtr<ADepthNode> Focus;
	void StartWalk(int32 Number);
	void Walk(float Dt);
	void Interact();
	void Hint(const TCHAR* Key, float Duration=4.f);

	int32 StoryBeat = 0;
	bool bPlayedIntro = false;
	float BeatTime = 0.f;
	float FadeAlpha = 0.f;
	FVector FootStart = FVector::ZeroVector;
	FVector StoryVelocity = FVector::ZeroVector;
	float FootYaw = 0.f;
	void SetBeat(int32 Beat);
	void TickAdventure(float Dt);
	void RollIntoLight(float Dt);
	float Glimpse=-1.f;
	FVector RollingAway=FVector::ZeroVector;
	void PoseOnFoot(float Dt);
	void SetRolling(bool bEnable);

	// X = right, Y = forward in the track frame.
	FVector2D Balance = FVector2D::ZeroVector;
	FVector2D BalanceRate = FVector2D::ZeroVector;
	FVector2D Grade = FVector2D::ZeroVector;
	FVector2D PriorSpeed = FVector2D::ZeroVector;
	bool bIcy = false;
	bool bBumpy = false;
	float SwayPhase = 0.f;
	float EdgeTime = 0.f;
	float SlipTime = -1.f;
	float GrabTime = 0.f;
	float RemountTime = -1.f;
	float SlideTravel = 0.f;
	float SettleTime = 0.f;
	FVector GrabPoint = FVector::ZeroVector;
	FVector SlipVelocity = FVector::ZeroVector;
	FVector RemountPoint = FVector::ZeroVector;
	FVector SlipSide = FVector::ZeroVector;
	bool bSlideGrounded = false;

	void UpdateBalance(float Dt);
	void StartSlip();
	void Slide(float Dt);
	void EndSlide(const FVector& Where);
	void AnimateSlip(float Dt);

	float RollAngle = 0.f;
	float RollValue = 0.f;
	float SteerValue = 0.f;
	bool bSprint = false;

	bool bGrounded = false;
	float TimeSinceGrounded = 10.f;
	float JumpBuffer = 0.f;
	float BufferedImpulse = 0.f;
	float ImpactSpeed = 0.f;
	float TimeSinceJump = 1000000.f; // «бесконечность»: кулдаун прыжка уже прошёл

	bool bCharging = false;
	float ChargeAlpha = 0.f;

	float MouseYaw = 0.f;

	UPROPERTY()
	TObjectPtr<ACheeseMouse> MouseActor;

	// Скины, применённые до спавна мыши (применятся в BeginPlay).
	TArray<ECheeseSkin> PendingSkins;

	mutable TWeakObjectPtr<ACheeseRollGameState> GameStateCache;

	void ApplyWheelPhysics(float DeltaTime);
	void Launch(float VerticalSpeed, bool bSpring);
	void UpdateCharge(float DeltaTime);
	ACheeseRollGameState* GetRunState() const;
	void NotifyFirstMove();
};
