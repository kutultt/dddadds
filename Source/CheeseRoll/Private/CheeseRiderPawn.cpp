#include "CheeseRiderPawn.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CheeseMouse.h"
#include "CGGameState.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Misc/Paths.h"

namespace
{
	/** Загружает /Game/Models/<Name>.<Name>; если ассет ещё не импортирован — тихо nullptr. */
	UStaticMesh* LoadModelMesh(const TCHAR* AssetName)
	{
		const FString AssetPath = FPaths::ProjectContentDir() / FString::Printf(TEXT("Models/%s.uasset"), AssetName);
		if (!FPaths::FileExists(AssetPath))
		{
			UE_LOG(LogTemp, Warning, TEXT("[CheeseRider] Модель не найдена: %s (импортируйте FBX через editor-python)"), AssetName);
			return nullptr;
		}
		const FString ObjPath = FString::Printf(TEXT("/Game/Models/%s.%s"), AssetName, AssetName);
		return Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, *ObjPath));
	}
}

ACheeseRiderPawn::ACheeseRiderPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	// Пион вращается физикой, а не контроллером.
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	CapsuleComp = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCylinder"));
	SetRootComponent(CapsuleComp);
	// ВАЖНО: базовый UShapeComponent по умолчанию даёт профиль OverlapAllDynamic
	// (QueryOnly) — пион без физики-profil'а падал бы сквозь уровень. ACharacter сам
	// ставит Pawn (Character.cpp:80); здесь то же самое (mapping.md §3: динамический
	// коллайдер, блокирующий WorldStatic/WorldDynamic).
	CapsuleComp->SetCollisionProfileName(TEXT("Pawn"));
	// R=70, H=140 (=2R): капсула вырождается в сферу катящегося цилиндра (как в Unity).
	CapsuleComp->SetCapsuleRadius(WheelRadius);
	CapsuleComp->SetCapsuleHalfHeight(WheelRadius);

	CheeseMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CheeseVisual"));
	CheeseMeshComp->SetupAttachment(CapsuleComp);
	CheeseMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Импорт FBX вышел осями Blender==UE: ось цилиндра сыра легла вдоль локальной X,
	// а по маппингу (mapping.md §1: «ось цилиндра Unity X -> UE Y») она должна быть
	// вдоль Y (ось качения, torque вокруг Y). Доворачиваем визуал на yaw+90.
	CheeseMeshComp->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));

	CheeseMeshPath = FSoftObjectPath(TEXT("/Game/Models/Cheese.Cheese"));
}

void ACheeseRiderPawn::BeginPlay()
{
	Super::BeginPlay();

	// Физика тела (порт EnsureRb): масса, демпферы, CCD.
	CapsuleComp->SetCapsuleRadius(WheelRadius);
	CapsuleComp->SetCapsuleHalfHeight(WheelRadius);
	CapsuleComp->SetSimulatePhysics(true);

	if (FBodyInstance* BI = CapsuleComp->GetBodyInstance())
	{
		BI->SetMassOverride(MassKg, true);
		BI->AngularDamping = AngularDamping;
		BI->LinearDamping = LinearDamping;
		BI->SetUseCCD(true);
	}

	// Визуальный сыр — ребёнок корня, катится вместе с ним.
	if (UStaticMesh* CheeseMesh = LoadModelMesh(TEXT("Cheese")))
	{
		CheeseMeshComp->SetStaticMesh(CheeseMesh);
	}

	// Мышь — отдельный актор (позицию/курс задаёт этот пион в тике).
	if (!MouseActor)
	{
		MouseActor = GetWorld()->SpawnActor<ACheeseMouse>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (MouseActor)
		{
			MouseActor->SetOwner(this);
		}
	}

	GameStateCache = GetRunState();

	// Отложенные скины (если UI применил профиль до спавна мыши).
	if (!PendingSkins.IsEmpty())
	{
		if (MouseActor)
		{
			MouseActor->SetEquippedSkins(PendingSkins);
		}
	}
}

void ACheeseRiderPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const bool bFinished = GetRunState() && GetRunState()->IsFinished();

	// После финиша ввод запрещён (Unity: Update early-return), физика катится до остановки.
	if (bFinished)
	{
		RollValue = 0.f;
		SteerValue = 0.f;
		bSprint = false;
	}

	TimeSinceJump += DeltaTime;

	ApplyWheelPhysics(DeltaTime);

	if (bCharging && !bFinished)
	{
		UpdateCharge(DeltaTime);
	}

	UpdateMouseVisual(DeltaTime);

	// Прогресс цели для HUD «как в Only Up» (F6); падение проверяет GameState::Tick.
	if (ACheeseRollGameState* GS = GetRunState())
	{
		GS->UpdateGoalProgress(GetActorLocation().X);
	}
}

// ---------------------------------------------------------------------------
// Ввод
// ---------------------------------------------------------------------------

void ACheeseRiderPawn::RollInput(float Value)
{
	if (GetRunState() && GetRunState()->IsFinished())
	{
		return;
	}
	RollValue = FMath::Clamp(Value, -1.f, 1.f);
	if (!FMath::IsNearlyZero(Value))
	{
		NotifyFirstMove();
	}
}

void ACheeseRiderPawn::SteerInput(float Value)
{
	SteerValue = FMath::Clamp(Value, -1.f, 1.f);
}

void ACheeseRiderPawn::JumpStarted()
{
	if (GetRunState() && GetRunState()->IsFinished())
	{
		return;
	}
	// Заряд начинается только стоя на земле (или в коайот-окне) и по истечении кулдауна.
	if (!(bGrounded || TimeSinceGrounded < CoyoteTime))
	{
		return;
	}
	if (TimeSinceJump < JumpCooldown)
	{
		return;
	}
	bCharging = true;
	ChargeAlpha = 0.f;
	NotifyFirstMove();
}

void ACheeseRiderPawn::JumpReleased()
{
	if (!bCharging)
	{
		return;
	}
	bCharging = false;
	const float Charge = ChargeAlpha;
	ChargeAlpha = 0.f;

	if (GetRunState() && GetRunState()->IsFinished())
	{
		return;
	}
	if (TimeSinceJump < JumpCooldown)
	{
		return;
	}
	if (!(bGrounded || TimeSinceGrounded < CoyoteTime))
	{
		return;
	}

	// F4: импульс × заряд; тап = минимальный прыжок (доля полного).
	const float Scale = FMath::Max(MinJumpFraction, Charge);
	CapsuleComp->AddImpulse(FVector(0.f, 0.f, JumpImpulse * Scale));
	TimeSinceJump = 0.f;
	NotifyFirstMove();
}

void ACheeseRiderPawn::SprintInput(bool bInSprint)
{
	bSprint = bInSprint;
}

void ACheeseRiderPawn::RespawnRequested()
{
	if (ACheeseRollGameState* GS = GetRunState())
	{
		GS->RequestRespawn(false);
	}
}

void ACheeseRiderPawn::SetEquippedSkins(const TArray<ECheeseSkin>& InSkins)
{
	PendingSkins = InSkins;
	if (MouseActor)
	{
		MouseActor->SetEquippedSkins(InSkins);
	}
}

void ACheeseRiderPawn::TeleportTo(const FVector& Pos)
{
	SetActorLocation(Pos, false, nullptr, ETeleportType::TeleportPhysics);

	if (CapsuleComp->IsSimulatingPhysics())
	{
		CapsuleComp->SetPhysicsLinearVelocity(FVector::ZeroVector);
		CapsuleComp->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	}

	MouseYaw = 0.f;
	BobPhase = 0.f;
	bCharging = false;
	ChargeAlpha = 0.f;
}

// ---------------------------------------------------------------------------
// Физика колеса (порт FixedUpdate из CheeseRider.cs)
// ---------------------------------------------------------------------------

namespace
{
	/** MoveTowards для float: в UE нет FMath::FMoveTowards (это Unity-хелпер). */
	float MoveTowardsFloat(float Current, float Target, float MaxDelta)
	{
		const float Diff = Target - Current;
		return (FMath::Abs(Diff) <= MaxDelta) ? Target : Current + (Diff > 0.f ? MaxDelta : -MaxDelta);
	}
}

void ACheeseRiderPawn::ApplyWheelPhysics(float DeltaTime)
{
	// Grounded: луч вниз из центра, исключая себя (Unity: Raycast + игнор своего Rigidbody).
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CheeseGroundCheck), false, this);
	QueryParams.AddIgnoredComponent(CapsuleComp.Get());

	FHitResult Hit;
	const FVector Start = GetActorLocation();
	bGrounded = GetWorld()->LineTraceSingleByChannel(
		Hit, Start, Start - FVector(0.f, 0.f, GroundCheckDist), ECC_Visibility, QueryParams);

	TimeSinceGrounded = bGrounded ? 0.f : TimeSinceGrounded + DeltaTime;

	if (!CapsuleComp->IsSimulatingPhysics())
	{
		return;
	}

	const FVector AngVel = CapsuleComp->GetPhysicsAngularVelocityInRadians();

	// --- Продольное вращение: ось качения в UE — Y; +ω_y => движение в +X (вперёд) ---
	float Target = 0.f;
	const float EffMax = MaxRollSpeed * (bSprint ? SprintMultiplier : 1.f);
	if (RollValue > 0.f)
	{
		Target = EffMax * RollValue;
	}
	else if (RollValue < 0.f)
	{
		Target = MaxReverseSpeed * RollValue; // RollValue отрицателен
	}

	const float Accel = FMath::IsNearlyZero(Target) ? RollDecel : RollAccel;
	const float NewW = MoveTowardsFloat(AngVel.Y, Target, Accel * DeltaTime);
	const float DW = NewW - AngVel.Y;
	if (!FMath::IsNearlyZero(DW))
	{
		// Эквивалент Unity AddTorque(ForceMode.VelocityChange): Δω задаётся напрямую.
		CapsuleComp->SetPhysicsAngularVelocityInRadians(FVector(0.f, DW, 0.f), /*bAddToCurrent*/ true);
	}

	// --- Руление вокруг Z (знак как в Unity: A=+1; проверить плейтестом, риск №5) ---
	const float TargetWy = SteerValue * MaxYawRate;
	const float NewWy = MoveTowardsFloat(AngVel.Z, TargetWy, YawAccel * DeltaTime);
	const float DWy = NewWy - AngVel.Z;
	if (!FMath::IsNearlyZero(DWy))
	{
		CapsuleComp->SetPhysicsAngularVelocityInRadians(FVector(0.f, 0.f, DWy), /*bAddToCurrent*/ true);
	}
}

void ACheeseRiderPawn::UpdateCharge(float DeltaTime)
{
	// Заряд 0→1 за ChargeTime (F4); в воздухе продолжает копить (прощение),
	// но прыжок по отпуску — только стоя/в коайот-окне.
	ChargeAlpha = FMath::Min(1.f, ChargeAlpha + DeltaTime / ChargeTime);
}

// ---------------------------------------------------------------------------
// Мышь (порт LateUpdate)
// ---------------------------------------------------------------------------

void ACheeseRiderPawn::UpdateMouseVisual(float DeltaTime)
{
	if (!MouseActor)
	{
		return;
	}

	FVector Pos = GetActorLocation() + FVector(0.f, 0.f, MouseStandHeight);

	const float Speed = CapsuleComp->GetPhysicsLinearVelocity().Size();
	if (bGrounded && Speed > BobSpeedThreshold)
	{
		// Лёгкое покачивание при езде («шевеление ножками»).
		BobPhase += DeltaTime * BobFrequency;
		Pos.Z += FMath::Sin(BobPhase) * BobAmplitude * FMath::Min(Speed / BobSpeedRange, 1.f);
	}
	MouseActor->SetActorLocation(Pos, false, nullptr, ETeleportType::TeleportPhysics);

	// Мышь всегда вертикальна и смотрит по направлению движения (сглаженный курс).
	FVector V = CapsuleComp->GetPhysicsLinearVelocity();
	V.Z = 0.f;
	if (V.SizeSquared() > MouseYawSpeedSqThreshold)
	{
		// UE: вперёд = +X, поэтому Atan2(Y, X) (в Unity было Atan2(X, Z)).
		const float TargetYaw = FMath::Atan2(V.Y, V.X) * (180.f / PI);
		const float Delta = FMath::FindDeltaAngleDegrees(MouseYaw, TargetYaw);
		MouseYaw += Delta * FMath::Min(MouseYawSmooth * DeltaTime, 1.f);
	}
	MouseActor->SetActorRotation(FRotator(0.f, MouseYaw, 0.f), ETeleportType::TeleportPhysics);
}

ACheeseRollGameState* ACheeseRiderPawn::GetRunState() const
{
	if (!GameStateCache.IsValid())
	{
		GameStateCache = GetWorld()->GetGameState<ACheeseRollGameState>();
	}
	return GameStateCache.Get();
}

void ACheeseRiderPawn::NotifyFirstMove()
{
	if (ACheeseRollGameState* GS = GetRunState())
	{
		GS->NotifyFirstMove();
	}
}
