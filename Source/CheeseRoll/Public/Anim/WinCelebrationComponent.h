#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WinCelebrationComponent.generated.h"

/**
 * Порт WinCelebration.cs (Unity) → празднование победы: после финиша цель
 * (визуальный сыр-каток) делает несколько затухающих подскоков и прокручивается
 * вокруг своей оси качения, затем плавно замирает. Анимация чисто визуальная:
 * трогает только относительный трансформ цели, физику не затрагивает.
 *
 * Куда вешать: на actor визуального сыра (или указать цель в CelebrationTarget /
 * SetCelebrationTarget()). Если цель не задана — берётся корневой компонент владельца.
 *
 * От Unity-оригинала: опрос GameManager.Finished заменён явным вызовом
 * TriggerCelebration() (координатор вызывает его при победе; запрет зависимостей
 * от классов игры). Защита «не анимируем объект с динамической физикой» сохранена
 * (проверка IsSimulatingPhysics() — аналог dynamic Rigidbody).
 */
UCLASS(ClassGroup = (CheeseRoll), meta = (BlueprintSpawnableComponent))
class UWinCelebrationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWinCelebrationComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Запуск празднования (аналог опроса GameManager.Finished в Unity). Повторный вызов во время праздника игнорируется. */
	void TriggerCelebration();

	/** Задать цель-сыра (аналог поля target в Unity). Пусто — корневой компонент владельца. */
	void SetCelebrationTarget(USceneComponent* InTarget);

	/** Идёт ли сейчас празднование. */
	bool IsCelebrating() const { return bCelebrating; }

protected:
	// --- Цель ---

	/**
	 * Компонент-сыр, который празднует. Если не задан — корневой компонент владельца
	 * (компонент висит на самом сыре). Базой считается относительный трансформ цели
	 * на момент разрешения.
	 */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration")
	TObjectPtr<USceneComponent> CelebrationTarget;

	// --- Подпрыгивание ---

	/** Высота подпрыгивания, см (Unity: 0.05 м ×100 = 5; в ×4-сцене спеки — 20). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float HopHeight = 5.0f;

	/** Подпрыгиваний в секунду (Unity: 2.5). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float HopFrequency = 2.5f;

	/** Затухание высоты, 1/с (экспонента; Unity: hopDecay = 1.2). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float HopDecay = 1.2f;

	/** Длительность празднования после победы, с (Unity: 4). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float HopDuration = 4.0f;

	// --- Вращение ---

	/** Скорость вращения вокруг оси качения, град/с (Unity: 240 вокруг X; после ремапа — вокруг UE Y). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float SpinSpeed = 240.0f;

	/** Затухание скорости вращения, 1/с (Unity: spinDecay = 0.6). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float SpinDecay = 0.6f;

	/** Нижний порог скорости вращения, град/с (Unity: spinMinSpeed = 30). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float SpinMinSpeed = 30.0f;

	// --- Завершение ---

	/** Скорость возврата в покоящееся положение, 1/с (Unity: returnSmooth = 2). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|WinCelebration", meta = (UIMin = "0"))
	float ReturnSmooth = 2.0f;

private:
	virtual void BeginPlay() override;

	/** Разрешает цель и снимает её базовый относительный трансформ; с защитой от динамической физики. */
	void ResolveTargetAndCaptureBase();

	TWeakObjectPtr<USceneComponent> ResolvedTarget;

	// Базовый относительный трансформ цели (снят в BeginPlay / при смене цели).
	FQuat BaseRelativeQuat = FQuat::Identity;
	FVector BaseRelativeLocalPos = FVector::ZeroVector;

	float SearchTimer = 0.0f;			// таймер ленивого повтора поиска цели, с
	bool bFailed = false;				// цель не подошла (динамическая физика) — не ретраим
	bool bCelebrating = false;			// празднование запущено (TriggerCelebration)
	float WinStartTime = -1.0f;			// момент начала празднования, с (< 0 — ещё не задан)
	float SpinAngle = 0.0f;				// накопленный угол прокрутки, градусы
};
