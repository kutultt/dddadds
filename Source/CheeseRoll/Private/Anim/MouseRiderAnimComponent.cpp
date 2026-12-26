#include "Anim/MouseRiderAnimComponent.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

UMouseRiderAnimComponent::UMouseRiderAnimComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// «Bumped ticks»: дельты применяются ПОСЛЕ тиков пиона/позиционирования мыши
	// (аналог [DefaultExecutionOrder(10)] после CheeseRider.LateUpdate в Unity),
	// поэтому дельты не накапливаются.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UMouseRiderAnimComponent::BeginPlay()
{
	Super::BeginPlay();

	CapturePartBases();
}

void UMouseRiderAnimComponent::SetPartTargets(const TArray<TObjectPtr<USceneComponent>>& InTargets)
{
	PartTargets = InTargets;
	CapturePartBases();
}

void UMouseRiderAnimComponent::AddPartTarget(USceneComponent* InTarget)
{
	PartTargets.Add(InTarget);
	CapturePartBases();
}

void UMouseRiderAnimComponent::SetWinCelebrating(bool bInCelebrating)
{
	bWinCelebrating = bInCelebrating;
}

void UMouseRiderAnimComponent::CapturePartBases()
{
	PartBaseQuats.Reset(PartTargets.Num());
	for (const TObjectPtr<USceneComponent>& Target : PartTargets)
	{
		USceneComponent* SceneTarget = Target;
		PartBaseQuats.Add(SceneTarget ? SceneTarget->GetRelativeTransform().GetRotation() : FQuat::Identity);
	}
}

void UMouseRiderAnimComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	const AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return;
	}

	// Скорость из изменения позиции актора-владельца (позицию задаёт координатор,
	// тикающий раньше нас; внешних зависимостей нет — как в Unity-оригинале).
	const FVector CurrentPos = Owner->GetActorLocation();
	if (!bHasLastPos)
	{
		LastPos = CurrentPos;
		bHasLastPos = true;
		return;
	}

	const float Dt = FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
	const float Speed = FVector::Dist(CurrentPos, LastPos) / Dt;
	LastPos = CurrentPos;
	SmoothedSpeed = FMath::Lerp(SmoothedSpeed, Speed, Smooth * DeltaTime);

	const float K = FMath::Clamp(SmoothedSpeed / FMath::Max(0.01f, RefSpeed), 0.0f, 1.0f);

	PhaseNod += DeltaTime * NodFrequency;
	PhaseWag += DeltaTime * WagFrequency;
	PhaseTwitch += DeltaTime * TwitchFrequency;
	const float W = 2.0f * PI;

	float Nod = NodAmplitude * K * FMath::Sin(PhaseNod * W);
	float Wag = WagAmplitude * K * FMath::Sin(PhaseWag * W);
	float Twitch = TwitchAmplitude * K * FMath::Sin(PhaseTwitch * W);

	// При победе — радостное виляние независимо от скорости (включается координатором
	// через SetWinCelebrating; в Unity — опрос GameManager.Finished).
	if (bCelebrateOnWin && bWinCelebrating)
	{
		const float WinT = World->GetTimeSeconds() * WinWagFrequency * W;
		Wag = WinWagAmplitude * FMath::Sin(WinT);
		Nod = WinWagAmplitude * 0.5f * FMath::Sin(WinT * 1.31f + 0.6f);
		Twitch = 0.0f;
	}

	// Ремап осей (mapping.md): Unity transform.Rotate(nod вокруг X, twitch вокруг Y,
	// wag вокруг Z, Space.Self) → UE FRotator(Pitch=nod вокруг Y, Yaw=twitch вокруг Z,
	// Roll=wag вокруг X). Числовые значения углов не меняются.
	const FQuat DeltaQuat = FQuat(FRotator(Nod, Twitch, Wag));

	if (PartTargets.Num() > 0)
	{
		// Части (голова/хвост/уши): дельта поверх базового поворота, снятого вне тика
		// (перезапись, без накопления).
		if (PartBaseQuats.Num() != PartTargets.Num())
		{
			// Защитный путь: PartTargets изменили в обход API — переснять базы.
			CapturePartBases();
		}
		for (int32 i = 0; i < PartTargets.Num(); ++i)
		{
			USceneComponent* Part = PartTargets[i];
			if (Part)
			{
				Part->SetRelativeRotation(PartBaseQuats[i] * DeltaQuat);
			}
		}
	}
	else
	{
		// Graceful fallback: частей нет — вращается весь корневой визуал целиком.
		// AddLocalRotation = Unity transform.Rotate(..., Space.Self): дельта поверх
		// текущего поворота; координатор сбрасывает поворот актора абсолютно каждый тик,
		// поэтому накопления нет.
		USceneComponent* Root = Owner->GetRootComponent();
		if (Root)
		{
			Root->AddLocalRotation(DeltaQuat);
		}
	}
}
