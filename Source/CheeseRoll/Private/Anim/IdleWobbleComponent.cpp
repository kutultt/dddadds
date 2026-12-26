#include "Anim/IdleWobbleComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

UIdleWobbleComponent::UIdleWobbleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// «Bumped ticks»: анимационные дельты применяются после движения/физики
	// (аналог [DefaultExecutionOrder(10)] после CheeseRider.LateUpdate в Unity).
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UIdleWobbleComponent::BeginPlay()
{
	Super::BeginPlay();

	// Отрицательный PhaseOffset — случайный 0..10 с (Unity: Random.value * 10f).
	Phase = (PhaseOffset < 0.0f) ? FMath::FRandRange(0.0f, 10.0f) : PhaseOffset;

	ResolveTargetAndCaptureBase();
}

void UIdleWobbleComponent::ResolveTargetAndCaptureBase()
{
	const AActor* Owner = GetOwner();
	USceneComponent* Target = Owner ? Owner->GetRootComponent() : nullptr;

	if (!Target)
	{
		ResolvedTarget.Reset();
		return;
	}

	// Защита: не анимируем объект с динамической физикой (Unity: не-кинематический Rigidbody).
	const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Target);
	if (Primitive && Primitive->IsSimulatingPhysics())
	{
		UE_LOG(LogTemp, Warning, TEXT("[IdleWobble] '%s': у объекта динамическая физика — анимация отключена."), *Owner->GetName());
		bFailed = true;
		ResolvedTarget.Reset();
		return;
	}

	// Базой считается относительный трансформ цели на момент разрешения
	// (аналог localRotation/localScale в Unity).
	BaseRelativeQuat = Target->GetRelativeTransform().GetRotation();
	BaseRelativeScale = Target->GetRelativeScale3D();
	ResolvedTarget = Target;
}

void UIdleWobbleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bFailed)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Ленивый поиск цели (корневой компонент мог появиться позже): повтор раз в секунду.
	if (!ResolvedTarget.IsValid())
	{
		SearchTimer -= DeltaTime;
		if (SearchTimer <= 0.0f)
		{
			SearchTimer = 1.0f;
			ResolveTargetAndCaptureBase();
		}
		if (!ResolvedTarget.IsValid())
		{
			return;
		}
	}

	const float T = World->GetTimeSeconds() + Phase;
	const float W = 2.0f * PI;

	// Формулы 1:1 с Unity IdleWobble.Update.
	const float TiltX = TiltAmplitude * FMath::Sin(W * TiltFrequency * T);
	const float TiltZ = TiltAmplitude * 0.8f * FMath::Sin(W * TiltFrequency * 0.63f * T + 2.1f);
	const float Breath = 1.0f + BreathAmplitude * FMath::Sin(W * BreathFrequency * T + 0.9f);

	USceneComponent* Target = ResolvedTarget.Get();
	if (!Target)
	{
		return;
	}

	// Ремап осей (mapping.md): Unity Euler(tiltX, 0, tiltZ) → UE FRotator(Pitch, Yaw, Roll)
	// с теми же числовыми значениями. Поворот сохраняется поверх базовой ориентации
	// (импортированный меш может иметь ненулевой базовый поворот).
	Target->SetRelativeRotation(BaseRelativeQuat * FQuat(FRotator(TiltX, 0.0f, TiltZ)));
	Target->SetRelativeScale3D(BaseRelativeScale * Breath);
}
