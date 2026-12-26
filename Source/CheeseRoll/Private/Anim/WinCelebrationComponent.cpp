#include "Anim/WinCelebrationComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

UWinCelebrationComponent::UWinCelebrationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// «Bumped ticks»: анимация применяется после движения/физики пиона
	// (корень едет, визуальный сыр празднует поверх).
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UWinCelebrationComponent::BeginPlay()
{
	Super::BeginPlay();

	ResolveTargetAndCaptureBase();
}

void UWinCelebrationComponent::TriggerCelebration()
{
	if (bCelebrating)
	{
		return;
	}

	bCelebrating = true;

	UWorld* World = GetWorld();
	WinStartTime = World ? World->GetTimeSeconds() : -1.0f;
}

void UWinCelebrationComponent::SetCelebrationTarget(USceneComponent* InTarget)
{
	CelebrationTarget = InTarget;
	bFailed = false;
	ResolveTargetAndCaptureBase();
}

void UWinCelebrationComponent::ResolveTargetAndCaptureBase()
{
	USceneComponent* Target = CelebrationTarget.Get();
	if (!Target)
	{
		const AActor* Owner = GetOwner();
		Target = Owner ? Owner->GetRootComponent() : nullptr;
	}

	if (!Target)
	{
		ResolvedTarget.Reset();
		return;
	}

	// Защита: не анимируем объект с динамической физикой (Unity: dynamic Rigidbody).
	const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Target);
	if (Primitive && Primitive->IsSimulatingPhysics())
	{
		UE_LOG(LogTemp, Warning, TEXT("[WinCelebration] Цель имеет динамическую физику — анимация отключена."));
		bFailed = true;
		ResolvedTarget.Reset();
		return;
	}

	BaseRelativeQuat = Target->GetRelativeTransform().GetRotation();
	BaseRelativeLocalPos = Target->GetRelativeLocation();
	ResolvedTarget = Target;
}

void UWinCelebrationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bFailed)
	{
		return;
	}

	// Ленивый поиск цели (могли добавиться позже): повтор раз в полсекунды, как в Unity.
	if (!ResolvedTarget.IsValid())
	{
		SearchTimer -= DeltaTime;
		if (SearchTimer <= 0.0f)
		{
			SearchTimer = 0.5f;
			ResolveTargetAndCaptureBase();
		}
		if (!ResolvedTarget.IsValid())
		{
			return;
		}
	}

	// До вызова TriggerCelebration() ничего не трогаем (в Unity — опрос GameManager.Finished).
	if (!bCelebrating)
	{
		return;
	}

	UWorld* World = GetWorld();
	USceneComponent* Target = ResolvedTarget.Get();
	if (!World || !Target)
	{
		return;
	}

	if (WinStartTime < 0.0f)
	{
		WinStartTime = World->GetTimeSeconds();
	}
	const float T = World->GetTimeSeconds() - WinStartTime;

	if (T < HopDuration)
	{
		// Подпрыгивание с затуханием (абсолютная фаза от начала праздника, как в Unity).
		const float Decay = FMath::Exp(-HopDecay * T);
		const float Phase = T * HopFrequency * 2.0f * PI;
		const float Y = HopHeight * Decay * FMath::Abs(FMath::Sin(Phase));
		Target->SetRelativeLocation(BaseRelativeLocalPos + FVector::UpVector * Y);

		// Прокрутка вокруг оси качения с затуханием скорости.
		const float Spin = FMath::Max(SpinMinSpeed, SpinSpeed * FMath::Exp(-SpinDecay * T));
		SpinAngle += Spin * DeltaTime;
	}
	else
	{
		// Плавный возврат в покоящееся положение (угол замирает).
		const FVector CurrentPos = Target->GetRelativeLocation();
		const float Alpha = FMath::Min(ReturnSmooth * DeltaTime, 1.0f);
		Target->SetRelativeLocation(CurrentPos + (BaseRelativeLocalPos - CurrentPos) * Alpha);
	}

	// Вращение вокруг оси качения: после ремапа (mapping.md) — локальная ось Y (pitch),
	// в Unity — AngleAxis(_spinAngle, Vector3.right) вокруг локальной X.
	// Отличие от Unity: поворот сохраняется поверх базовой ориентации цели
	// (импортированный меш может иметь ненулевой базовый поворот).
	Target->SetRelativeRotation(BaseRelativeQuat * FQuat(FRotator(SpinAngle, 0.0f, 0.0f)));
}
