#include "Anim/FlagWaverComponent.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

UFlagWaverComponent::UFlagWaverComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// «Bumped ticks»: анимационные дельты применяются после движения/физики
	// (аналог [DefaultExecutionOrder(10)] после CheeseRider.LateUpdate в Unity).
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UFlagWaverComponent::BeginPlay()
{
	Super::BeginPlay();

	// Отрицательный PhaseOffset — случайный 0..10 с (Unity: Random.value * 10f).
	Phase = (PhaseOffset < 0.0f) ? FMath::FRandRange(0.0f, 10.0f) : PhaseOffset;

	ResolveTargetAndCaptureBase();
}

void UFlagWaverComponent::StartWinSpin()
{
	bWinSpinning = true;
}

void UFlagWaverComponent::StopWinSpin()
{
	bWinSpinning = false;
	WinSpinAngle = 0.0f;
}

void UFlagWaverComponent::SetGustActor(AActor* InGustActor)
{
	GustActor = InGustActor;
}

void UFlagWaverComponent::ResolveTargetAndCaptureBase()
{
	USceneComponent* Target = WaveTarget.Get();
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

	// Базой считается относительный трансформ цели на момент разрешения:
	// вращение вокруг основания шеста (аналог localRotation в Unity).
	BaseRelativeQuat = Target->GetRelativeTransform().GetRotation();
	ResolvedTarget = Target;
}

void UFlagWaverComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Ленивый поиск цели (компонент/полотнище могут появиться позже): повтор раз в секунду,
	// как _searchTimer в Unity-оригинале.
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

	// Уровень порыва: источник рядом — флажок «шевелится» сильнее.
	float GustTarget = 0.0f;
	if (bReactToGustSource)
	{
		const AActor* Source = GustActor.Get();
		const AActor* Owner = GetOwner();
		if (Source && Owner)
		{
			// У ActorComponent нет GetComponentTransform в 5.9 — берём позицию владельца.
			const float Dist = FVector::Dist(Source->GetActorLocation(), Owner->GetActorLocation());
			GustTarget = (Dist < GustRadius) ? 1.0f : 0.0f;
		}
	}
	Gust = FMath::Lerp(Gust, GustTarget, GustSmooth * DeltaTime);

	// Победное вращение вокруг шеста (включается координатором через StartWinSpin()).
	if (bSpinOnWin && bWinSpinning)
	{
		WinSpinAngle += WinSpinSpeed * DeltaTime;
	}

	const float T = World->GetTimeSeconds() + Phase;
	const float W = 2.0f * PI;
	const float Amp = 1.0f + GustBoost * Gust;

	const float TiltX = TiltAmplitude * Amp * FMath::Sin(W * TiltFrequency * T);
	const float TiltZ = TiltAmplitude * 0.6f * Amp * FMath::Sin(W * TiltFrequency * 0.77f * T + 1.3f);
	const float Flutter = FlutterAmplitude * Amp * FMath::Sin(W * FlutterFrequency * T + 0.7f) + WinSpinAngle;

	// Ремап осей (mapping.md): Unity Euler(tiltX вокруг X, flutter вокруг Y-шеста, tiltZ вокруг Z)
	// → UE FRotator(Pitch=tiltX вокруг Y, Yaw=flutter вокруг Z, Roll=tiltZ вокруг X).
	// Числовые значения углов не меняются; шест вертикален (UE +Z), flutter — вокруг шеста.
	const FQuat DeltaQuat = FQuat(FRotator(TiltX, Flutter, TiltZ));

	USceneComponent* Target = ResolvedTarget.Get();
	if (Target)
	{
		Target->SetRelativeRotation(BaseRelativeQuat * DeltaQuat);
	}
}
