// Copyright CheeseRoll. All Rights Reserved.

#include "CGPlayerController.h"
#include "CheeseRiderPawn.h"
#include "UI/CheeseRollProfile.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

ACheeseRollPlayerController::ACheeseRollPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACheeseRollPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = false;

	CreateActions();

	if (!Profile)
	{
		Profile = UCheeseRollProfile::LoadOrCreate();
	}
	StickScale = Profile ? Profile->StickScale : 1.f;

	RebuildMappingContext();
	ApplyGraphicsFromProfile();
}

void ACheeseRollPlayerController::CreateActions()
{
	// Действия создаются кодом: проект не использует бинарные .uasset-ассеты.
	RollAction = NewObject<UInputAction>(this, TEXT("IA_Roll"));
	RollAction->ValueType = EInputActionValueType::Axis1D;
	// W(+1) и S(-1) должны складываться (нажали оба — ноль), а не брать максимум.
	RollAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;

	SteerAction = NewObject<UInputAction>(this, TEXT("IA_Steer"));
	SteerAction->ValueType = EInputActionValueType::Axis1D;
	SteerAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;

	StickAction = NewObject<UInputAction>(this, TEXT("IA_Stick"));
	StickAction->ValueType = EInputActionValueType::Axis2D;

	JumpAction = NewObject<UInputAction>(this, TEXT("IA_Jump"));
	JumpAction->ValueType = EInputActionValueType::Boolean;

	SprintAction = NewObject<UInputAction>(this, TEXT("IA_Sprint"));
	SprintAction->ValueType = EInputActionValueType::Boolean;

	RespawnAction = NewObject<UInputAction>(this, TEXT("IA_Respawn"));
	RespawnAction->ValueType = EInputActionValueType::Boolean;

	PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
	PauseAction->ValueType = EInputActionValueType::Boolean;
}

void ACheeseRollPlayerController::RebuildMappingContext()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	if (MappingContext)
	{
		Subsystem->RemoveMappingContext(MappingContext);
		MappingContext = nullptr;
	}

	// Сброс старых значений: после ребина привязки не должны «залипать».
	KbRollValue = 0.f;
	KbSteerValue = 0.f;
	StickValue = FVector2D::ZeroVector;

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("CheeseRollIMC"));

	auto MapBinding = [&](ERollInputAction ActionId, UInputAction* Action, bool bNegate)
	{
		if (!Action)
		{
			return;
		}

		FCGActionBinding Binding;
		if (Profile && Profile->Bindings.Find(ActionId))
		{
			Binding = Profile->Bindings[ActionId];
		}
		else
		{
			Binding = UCheeseRollProfile::GetDefaultBinding(ActionId);
		}

		auto AddKey = [&](const FKey& Key)
		{
			if (!Key.IsValid())
			{
				return;
			}
			FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
			if (bNegate)
			{
				// S/D и «назад/направо» на геймпаде дают отрицательное значение оси.
				Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
			}
		};

		AddKey(Binding.Keyboard);
		AddKey(Binding.Gamepad);
	};

	MapBinding(ERollInputAction::RollForward, RollAction, false);
	MapBinding(ERollInputAction::RollBack, RollAction, true);
	MapBinding(ERollInputAction::SteerLeft, SteerAction, false);
	MapBinding(ERollInputAction::SteerRight, SteerAction, true);
	MapBinding(ERollInputAction::Jump, JumpAction, false);
	MapBinding(ERollInputAction::Sprint, SprintAction, false);
	MapBinding(ERollInputAction::Respawn, RespawnAction, false);
	MapBinding(ERollInputAction::Pause, PauseAction, false);

	// Фиксированная привязка стика (аналоговая ось; ремапится только масштаб — F2 «Сенса»).
	MappingContext->MapKey(StickAction, EKeys::Gamepad_Left2D);

	Subsystem->AddMappingContext(MappingContext, /*Priority=*/0);
}

void ACheeseRollPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInputComponent)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[CheeseRoll] InputController: InputComponent не EnhancedInputComponent — проверьте Config/DefaultInput.ini"));
		return;
	}

	EnhancedInputComponent->BindAction(RollAction, ETriggerEvent::Triggered, this, &ThisClass::OnRollTriggered);
	EnhancedInputComponent->BindAction(RollAction, ETriggerEvent::Completed, this, &ThisClass::OnRollCompleted);
	EnhancedInputComponent->BindAction(SteerAction, ETriggerEvent::Triggered, this, &ThisClass::OnSteerTriggered);
	EnhancedInputComponent->BindAction(SteerAction, ETriggerEvent::Completed, this, &ThisClass::OnSteerCompleted);
	EnhancedInputComponent->BindAction(StickAction, ETriggerEvent::Triggered, this, &ThisClass::OnStickTriggered);
	EnhancedInputComponent->BindAction(StickAction, ETriggerEvent::Completed, this, &ThisClass::OnStickCompleted);

	EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ThisClass::OnJumpStarted);
	EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ThisClass::OnJumpReleased);
	EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ThisClass::OnJumpReleased);

	EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ThisClass::OnSprintStarted);
	EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ThisClass::OnSprintCompleted);
	EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Canceled, this, &ThisClass::OnSprintCompleted);

	EnhancedInputComponent->BindAction(RespawnAction, ETriggerEvent::Triggered, this, &ThisClass::OnRespawn);
	EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Triggered, this, &ThisClass::OnPause);
}

void ACheeseRollPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>();
	if (!Rider)
	{
		return;
	}

	// Клавиатура + стик; стик масштабируется чувствительностью (F2).
	const float Roll = FMath::Clamp(KbRollValue + StickValue.Y * StickScale, -1.f, 1.f);
	const float Steer = FMath::Clamp(KbSteerValue + StickValue.X * StickScale, -1.f, 1.f);

	Rider->RollInput(Roll);
	Rider->SteerInput(Steer);
}

// ---------------------------------------------------------------------------
// Обработчики
// ---------------------------------------------------------------------------

void ACheeseRollPlayerController::OnRollTriggered(const FInputActionValue& Value)
{
	KbRollValue = FMath::Clamp(Value.Get<float>(), -1.f, 1.f);
}

void ACheeseRollPlayerController::OnRollCompleted()
{
	KbRollValue = 0.f;
}

void ACheeseRollPlayerController::OnSteerTriggered(const FInputActionValue& Value)
{
	KbSteerValue = FMath::Clamp(Value.Get<float>(), -1.f, 1.f);
}

void ACheeseRollPlayerController::OnSteerCompleted()
{
	KbSteerValue = 0.f;
}

void ACheeseRollPlayerController::OnStickTriggered(const FInputActionValue& Value)
{
	StickValue = Value.Get<FVector2D>();
}

void ACheeseRollPlayerController::OnStickCompleted()
{
	StickValue = FVector2D::ZeroVector;
}

void ACheeseRollPlayerController::OnJumpStarted()
{
	if (ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>())
	{
		Rider->JumpStarted();
	}
}

void ACheeseRollPlayerController::OnJumpReleased()
{
	if (ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>())
	{
		Rider->JumpReleased();
	}
}

void ACheeseRollPlayerController::OnSprintStarted()
{
	if (ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>())
	{
		Rider->SprintInput(true);
	}
}

void ACheeseRollPlayerController::OnSprintCompleted()
{
	if (ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>())
	{
		Rider->SprintInput(false);
	}
}

void ACheeseRollPlayerController::OnRespawn()
{
	if (ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>())
	{
		Rider->RespawnRequested();
	}
}

void ACheeseRollPlayerController::OnPause()
{
	OnPauseToggleRequested.Broadcast();
}

// ---------------------------------------------------------------------------
// Профиль
// ---------------------------------------------------------------------------

void ACheeseRollPlayerController::ApplyProfile(UCheeseRollProfile* InProfile)
{
	Profile = InProfile;
	if (!Profile)
	{
		return;
	}

	StickScale = Profile->StickScale;

	if (MappingContext)
	{
		RebuildMappingContext();
	}

	ApplyGraphicsFromProfile();

	// Скины (F5): профиль → мышь пиона.
	if (ACheeseRiderPawn* Rider = GetPawn<ACheeseRiderPawn>())
	{
		Rider->SetEquippedSkins(Profile->EquippedSkins.Array());
	}
}

void ACheeseRollPlayerController::ApplyGraphicsFromProfile()
{
	if (!Profile)
	{
		return;
	}

	UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings();
	if (GameUserSettings)
	{
		// Оконный режим (F2 «Графика»).
		EWindowMode::Type WindowMode = EWindowMode::Windowed;
		switch (Profile->WindowMode)
		{
		case ERollWindowMode::Windowed:
			WindowMode = EWindowMode::Windowed;
			break;
		case ERollWindowMode::Borderless:
			WindowMode = EWindowMode::WindowedFullscreen;
			break;
		case ERollWindowMode::Fullscreen:
			WindowMode = EWindowMode::Fullscreen;
			break;
		}
		GameUserSettings->SetFullscreenMode(WindowMode);

		// Лимит FPS (0 = без лимита).
		GameUserSettings->SetFrameRateLimit(static_cast<float>(Profile->FPSCap));

		// Пресет → уровни качества (Low=0 … Epic=3).
		const int32 Quality = static_cast<int32>(Profile->GraphicsPreset);
		GameUserSettings->SetShadowQuality(Quality);
		GameUserSettings->SetViewDistanceQuality(Quality);
		GameUserSettings->SetAntiAliasingQuality(Quality);
		GameUserSettings->SetTextureQuality(Quality);
		GameUserSettings->SetVisualEffectQuality(Quality);
		GameUserSettings->SetGlobalIlluminationQuality(Quality);
		GameUserSettings->SetReflectionQuality(Quality);
		GameUserSettings->SetShadingQuality(Quality);

		GameUserSettings->ApplyNonResolutionSettings();
	}

	// Тени вкл/выкл и дальность прорисовки — консольными командами.
	if (UWorld* World = GetWorld())
	{
		if (GEngine)
		{
			GEngine->Exec(World, Profile->bShadows ? TEXT("r.ShadowQuality 3") : TEXT("r.ShadowQuality 0"));
			GEngine->Exec(World, *FString::Printf(TEXT("sg.ViewDistanceScale %f"), Profile->ViewDistance));
		}
	}
}
