#include "CheeseRiderPawn.h"
#include "DepthAudio.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CheeseMouse.h"
#include "CGGameState.h"
#include "CGLaunchPad.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

ACheeseRiderPawn::ACheeseRiderPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	CreateDefaultSubobject<UDepthAudio>(TEXT("DepthAudio"));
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
	// Keep the disc vertical even when the spherical collider rolls sideways.
	CheeseMeshComp->SetAbsolute(false, true, false);
}

void ACheeseRiderPawn::BeginPlay()
{
	Super::BeginPlay();
	FCoreDelegates::OnPreExit.AddUObject(this,&ThisClass::SaveOnExit);

	// Физика тела (порт EnsureRb): масса, демпферы, CCD.
	CapsuleComp->SetCapsuleRadius(WheelRadius);
	CapsuleComp->SetCapsuleHalfHeight(WheelRadius);
	// A soft cheese rind absorbs the normal impulse. Only launch pads add energy.
	UPhysicalMaterial* Rind = NewObject<UPhysicalMaterial>(this);
	Rind->Restitution = 0.f;
	Rind->bOverrideRestitutionCombineMode = true;
	Rind->RestitutionCombineMode = EFrictionCombineMode::Min;
	Rind->Friction = .6f;
	CapsuleComp->SetPhysMaterialOverride(Rind);
	CapsuleComp->SetSimulatePhysics(true);

	if (FBodyInstance* BI = CapsuleComp->GetBodyInstance())
	{
		CapsuleComp->SetMassOverrideInKg(NAME_None, MassKg, true);
		CapsuleComp->SetAngularDamping(AngularDamping);
		CapsuleComp->SetLinearDamping(LinearDamping);
		BI->SetUseCCD(true);
	}

	CheeseMeshComp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, CheeseRollMeshPaths::Cheese));

	// Мышь — отдельный актор (позицию/курс задаёт этот пион в тике).
	if (!MouseActor)
	{
		MouseActor = GetWorld()->SpawnActor<ACheeseMouse>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (MouseActor)
		{
			MouseActor->SetOwner(this);
			UpdateRiderVisuals(0.f);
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

void ACheeseRiderPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SaveOnExit();
	FCoreDelegates::OnPreExit.RemoveAll(this);
	if (IsValid(MouseActor)) MouseActor->Destroy();
	Super::EndPlay(EndPlayReason);
}

void ACheeseRiderPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const bool bFinished = GetRunState() && GetRunState()->IsFinished();

	if (IsOnFoot())
	{
		TickAdventure(DeltaTime);
		return;
	}
	if (HasSlipped())
	{
		Slide(DeltaTime);
		if (auto* GS = GetRunState()) GS->UpdateGoalProgress(GetActorLocation());
		return;
	}
	if (bFinished)
	{
		RollValue = SteerValue = 0.f;
		bSprint = false;
	}

	FadeAlpha = FMath::Max(0.f, FadeAlpha - DeltaTime/.42f);
	if (FadeAlpha > 0.f) RollValue=SteerValue=0.f;
	TimeSinceJump += DeltaTime;

	ApplyWheelPhysics(DeltaTime);
	if (!bFinished) UpdateBalance(DeltaTime);

	if (bCharging && !bFinished)
	{
		UpdateCharge(DeltaTime);
	}


	// Прогресс цели для HUD «как в Only Up» (F6); падение проверяет GameState::Tick.
	if (ACheeseRollGameState* GS = GetRunState())
	{
		GS->UpdateGoalProgress(GetActorLocation());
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
	if (!IsOnFoot() && !FMath::IsNearlyZero(Value))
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
	if (Chapter==5) { GetRunState()->NotifyFinished(); return; }
	if (IsPrologue()) { SetBeat(4); return; }
	if (IsSearching()) { FootJump(); return; }
	if (IsOnFoot()) return;
	if (CanGrab()) { EndSlide(GrabPoint); return; }
	if (FadeAlpha > 0.f) return;
	if (HasSlipped() || (GetRunState() && GetRunState()->IsFinished())) return;
	// Start charging during flight as well as on the ground. Only launch from support.
	JumpBuffer = 0.f;
	bCharging = true;
	ChargeAlpha = MinJumpFraction;
	NotifyFirstMove();
}

void ACheeseRiderPawn::JumpReleased()
{
	if (!bCharging) return;
	bCharging = false;
	const float VerticalSpeed = JumpImpulse * ChargeAlpha / MassKg;
	ChargeAlpha = 0.f;
	if (HasSlipped() || (GetRunState() && GetRunState()->IsFinished())) return;

	if (TimeSinceJump >= JumpCooldown && (bGrounded || TimeSinceGrounded < CoyoteTime))
	{
		Launch(VerticalSpeed, false);
	}
	else
	{
		// Forgive a release up to 120 ms before landing, once. Springs take priority.
		JumpBuffer = .12f;
		BufferedImpulse = VerticalSpeed;
	}
}

void ACheeseRiderPawn::SprintInput(bool bInSprint)
{
	bSprint = bInSprint;
}

void ACheeseRiderPawn::RespawnRequested()
{
	if (IsSearching()) { if (IsInPuzzle()) ResetRoom(); else StartWalk(Chapter); return; }
	if (IsOnFoot()) return;
	if (HasSlipped()) return;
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
	SetRolling(true);
	SetActorLocation(Pos, false, nullptr, ETeleportType::TeleportPhysics);

	if (CapsuleComp->IsSimulatingPhysics())
	{
		CapsuleComp->SetPhysicsLinearVelocity(FVector::ZeroVector);
		CapsuleComp->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	}

	Balance = BalanceRate = Grade = PriorSpeed = FVector2D::ZeroVector;
	EdgeTime = SwayPhase = GrabTime = SettleTime = FadeAlpha = 0.f;
	RemountTime = -1.f;
	bIcy = bBumpy = false;
	SlipTime = -1.f;
	JumpBuffer = BufferedImpulse = ImpactSpeed = 0.f;
	MouseYaw = 0.f;
	RollAngle = 0.f;
	TimeSinceJump = JumpCooldown;
	bGrounded = false;
	TimeSinceGrounded = CoyoteTime;
	if (MouseActor) MouseActor->ResetGait();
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
	if (!CapsuleComp->IsSimulatingPhysics()) return;
	const FVector Start = GetActorLocation();
	const FVector Velocity = CapsuleComp->GetPhysicsLinearVelocity();
	const auto* Run = GetRunState();
	const FRotator Frame = Run ? Run->GetRouteFrame(Start) : FRotator::ZeroRotator;
	const FVector Local = Frame.UnrotateVector(Velocity);
	// A short, inset wheel sweep keeps contact over rounded rims. A side scrape
	// cannot recharge the jump and an ascending wheel cannot fire a spring.
	FCollisionQueryParams Query(SCENE_QUERY_STAT(CheeseGroundCheck), false, this);
	FHitResult Hit;
	const float Probe = WheelRadius - 4.f;
	bGrounded = Velocity.Z <= 100.f && TimeSinceJump > .12f &&
		GetWorld()->SweepSingleByChannel(Hit, Start, Start - FVector::UpVector*(GroundCheckDist-Probe),
			FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Probe), Query) &&
		Hit.ImpactNormal.Z > .72;
	if (bGrounded)
	{
		const FVector Normal = Frame.UnrotateVector(Hit.ImpactNormal);
		Grade = FVector2D(Normal.Y, Normal.X);
		bIcy = Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Ice"));
		bBumpy = Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("Bumps"));
	}
	TimeSinceGrounded = bGrounded ? 0.f : TimeSinceGrounded + DeltaTime;
	ImpactSpeed = bGrounded ? ImpactSpeed : FMath::Max(0.f, -float(Velocity.Z));

	// Drive the point of contact without fighting gravity or cancelling the
	// impulse from a wall. Matching spin to translation avoids a second kick on landing.
	const float Cruise = Run && Run->IsSpiral() ? 520.f : MaxRollSpeed * WheelRadius;
	const float Forward = RollValue * (RollValue < 0.f ? MaxReverseSpeed*WheelRadius
		: Cruise * (bSprint ? SprintMultiplier : 1.f));
	const float Traction = bIcy ? .28f : 1.f;
	const float Grip = bGrounded ? Traction : (FMath::IsNearlyZero(RollValue) ? .055f : .28f);
	const float Accel = (FMath::IsNearlyZero(RollValue) ? RollDecel : RollAccel) * WheelRadius;
	const float X = MoveTowardsFloat(Local.X, Forward, Accel * Grip * DeltaTime);
	const float Y = MoveTowardsFloat(Local.Y, SideSpeed * SteerValue, SideAccel * (bGrounded ? Traction : .48f) * DeltaTime);
	{
		const FVector Delta = Frame.RotateVector(FVector(X-Local.X,Y-Local.Y,0.));
		CapsuleComp->SetPhysicsLinearVelocity(bGrounded ? FVector::VectorPlaneProject(Delta,Hit.ImpactNormal) : Delta,true);
		if (bGrounded)
		{
			CapsuleComp->SetPhysicsAngularVelocityInRadians(Frame.RotateVector(FVector(-Y,X,0.)/WheelRadius));
		}
	}

	if (bGrounded && Run && !Run->IsFinished())
	{
		if (auto* Pad = Cast<ACGLaunchPad>(Hit.GetActor()))
		{
			Launch(Pad->Fire(ImpactSpeed), true);
		}
		else if (JumpBuffer > 0.f)
		{
			Launch(BufferedImpulse, false);
		}
	}
	if (bGrounded) ImpactSpeed = 0.f;
	JumpBuffer = FMath::Max(0.f, JumpBuffer - DeltaTime);
}

void ACheeseRiderPawn::Launch(float VerticalSpeed, bool bSpring)
{
	// Set a repeatable takeoff velocity, even just after rolling off an edge.
	FVector V = CapsuleComp->GetPhysicsLinearVelocity();
	V.Z = VerticalSpeed;
	if (bSpring)
	{
		// A lip angled down the course gives slow arrivals enough forward momentum.
		const FVector Along = GetRunState()->GetRouteFrame(GetActorLocation()).Vector();
		const double AlongSpeed = FVector::DotProduct(V, Along);
		V += Along * (FMath::Clamp(AlongSpeed, 480., 555.) - AlongSpeed);
	}
	CapsuleComp->SetPhysicsLinearVelocity(V);
	bGrounded = false;
	TimeSinceGrounded = CoyoteTime;
	TimeSinceJump = JumpBuffer = ImpactSpeed = 0.f;
	NotifyFirstMove();
}

void ACheeseRiderPawn::UpdateCharge(float DeltaTime)
{
	ChargeAlpha = FMath::Min(1.f, ChargeAlpha + (1.f-MinJumpFraction)*DeltaTime / FMath::Max(ChargeTime,.01f));
}

// ---------------------------------------------------------------------------
// Мышь (порт LateUpdate)
// ---------------------------------------------------------------------------

void ACheeseRiderPawn::UpdateRiderVisuals(float DeltaTime)
{
	if (!MouseActor)
	{
		return;
	}

	if (IsOnFoot()) { PoseOnFoot(DeltaTime); return; }
	if (HasSlipped()) { AnimateSlip(DeltaTime); return; }

	// Integrate travel in the heading frame. Reverse rolls the same wheel backwards.
	const ACheeseRollGameState* Run = GetRunState();
	const FRotator Frame = Run ? Run->GetRouteFrame(GetActorLocation()) : FRotator::ZeroRotator;
	const FVector V = Frame.UnrotateVector(CapsuleComp->GetPhysicsLinearVelocity());
	const float Heading = FMath::RadiansToDegrees(FMath::Atan2(V.Y, FMath::Max(180., FMath::Abs(V.X))));
	const float TargetYaw = V.SizeSquared2D() > MouseYawSpeedSqThreshold ? FMath::Clamp(Heading, -55.f, 55.f) : 0.f;
	MouseYaw = FMath::FInterpTo(MouseYaw, TargetYaw, DeltaTime, MouseYawSmooth);
	const FRotator Facing(0.f, Frame.Yaw + MouseYaw, 0.f);
	const FVector Axle = Facing.RotateVector(FVector::RightVector);
	const float Travel = bGrounded ? FVector::DotProduct(V, FRotator(0.f, MouseYaw, 0.f).Vector())
		: FVector::DotProduct(CapsuleComp->GetPhysicsAngularVelocityInRadians(), Axle) * WheelRadius;
	RollAngle = FMath::Fmod(RollAngle + Travel * DeltaTime / WheelRadius, 2.f * PI);
	CheeseMeshComp->SetWorldRotation(Facing.Quaternion() * FQuat(FVector::RightVector, RollAngle));
	// Keep the contact frame level. Only the skeleton leans and bobs.
	const FVector Top = GetActorLocation() + FVector::UpVector * MouseStandHeight
		+ Facing.RotateVector(FVector::RightVector) * (4.5f * Balance.X) + Facing.Vector() * (3.f * Balance.Y);
	MouseActor->SetActorLocationAndRotation(Top, Facing, false, nullptr, ETeleportType::TeleportPhysics);
	MouseActor->UpdateGait(DeltaTime, Travel, V, bGrounded, ChargeAlpha, MouseStandHeight, Balance.X, Balance.Y);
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
