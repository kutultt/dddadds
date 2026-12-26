#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IdleWobbleComponent.generated.h"

/**
 * Порт IdleWobble.cs (Unity) → «дыхание»/покачивание декоративных объектов на столе
 * (кружка, стопка книг и т.п.): мягкий наклон в двух плоскостях + лёгкая пульсация масштаба.
 *
 * Фаза у каждого экземпляра случайна, поэтому объекты не качаются синхронно.
 *
 * Куда вешать: на actor декорации БЕЗ динамической физики («mug», стопка книг у старта).
 * НЕ вешать на то, по чём катится игрок (наклонная книга-горка, карандаши, линейка),
 * и на динамические объекты — компонент сам откажется работать и предупредит в логе.
 *
 * От Unity-оригинала: цель — корневой компонент владельца (в Unity скрипт висел на самом
 * GameObject и менял его локальный трансформ); если у цели динамическая физика
 * (IsSimulatingPhysics), компонент отключается и предупреждает (Unity: не-кинематический
 * Rigidbody). Базовый трансформ снимается в BeginPlay.
 */
UCLASS(ClassGroup = (CheeseRoll), meta = (BlueprintSpawnableComponent))
class UIdleWobbleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIdleWobbleComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	// --- Наклон ---

	/** Амплитуда наклона, градусы (Unity: 1.2). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|IdleWobble", meta = (UIMin = "0"))
	float TiltAmplitude = 1.2f;

	/** Частота наклона, Гц (Unity: 0.5). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|IdleWobble", meta = (UIMin = "0"))
	float TiltFrequency = 0.5f;

	// --- Дыхание (масштаб) ---

	/** Относительная амплитуда пульсации масштаба (0.01 = 1%) (Unity: 0.01). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|IdleWobble", meta = (UIMin = "0"))
	float BreathAmplitude = 0.01f;

	/** Частота «дыхания», Гц (Unity: 0.35). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|IdleWobble", meta = (UIMin = "0"))
	float BreathFrequency = 0.35f;

	/** Сдвиг фазы в секундах; отрицательное — случайный 0..10 с (Unity: Random.value * 10). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|IdleWobble")
	float PhaseOffset = -1.0f;

private:
	virtual void BeginPlay() override;

	/** Разрешает цель (корневой компонент владельца) и снимает её базовый трансформ. */
	void ResolveTargetAndCaptureBase();

	// Базовый относительный трансформ цели (снят в BeginPlay / при смене цели).
	FQuat BaseRelativeQuat = FQuat::Identity;
	FVector BaseRelativeScale = FVector::OneVector;
	TWeakObjectPtr<USceneComponent> ResolvedTarget;

	float Phase = 0.0f;			// фазовый сдвиг, с
	float SearchTimer = 0.0f;	// таймер ленивого повтора поиска цели, с
	bool bFailed = false;		// отключено (динамическая физика у цели)
};
