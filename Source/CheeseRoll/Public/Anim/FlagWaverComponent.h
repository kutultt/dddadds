#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FlagWaverComponent.generated.h"

/**
 * Порт FlagWaver.cs (Unity) → процедурное покачивание флага.
 *
 * Вся конструкция (шест + полотно) осциллирует вокруг основания (base):
 * наклон (tilt) + «трепетание» полотна (flutter).
 * При приближении актора-источника порыва амплитуда усиливается (сглаженный Lerp'ом).
 * При победе (вызов StartWinSpin()) добавляется медленное вращение вокруг шеста.
 *
 * Куда вешать: на actor флага (checkpoint_flag / finish_flag).
 * Компонент вращает целевой компонент (полотнище, свойство WaveTarget) относительно
 * его базового трансформа, снятого в BeginPlay; если цель не задана — вращается
 * корневой компонент владельца. Коллайдеры и gameplay не затрагиваются.
 *
 * От Unity-оригинала: игрок и GameManager не ищутся сами (запрет зависимостей от
 * классов игры) — координатор вызывает StartWinSpin()/SetGustActor() или задаёт
 * свойства в редакторе.
 */
UCLASS(ClassGroup = (CheeseRoll), meta = (BlueprintSpawnableComponent))
class UFlagWaverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFlagWaverComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Переключает на победное вращение вокруг шеста (аналог опроса GameManager.Finished в Unity). */
	void StartWinSpin();

	/** Возвращает к обычному покачиванию (победное вращение останавливается). */
	void StopWinSpin();

	/**
	 * Задаёт источник «порыв ветра» (аналог поиска CheeseRider в Unity).
	 * nullptr — порывы отключены.
	 */
	void SetGustActor(AActor* InGustActor);

protected:
	// --- Покачивание ---

	/** Наклон, градусы (Unity: 2.5; финишный флаг: 3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float TiltAmplitude = 2.5f;

	/** Частота покачиваний, Гц (Unity: 0.8). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float TiltFrequency = 0.8f;

	/** «Трепетание» полотна вокруг оси шеста, градусы (Unity: 6). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float FlutterAmplitude = 6.0f;

	/** Частота трепетания, Гц (Unity: 2.3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float FlutterFrequency = 2.3f;

	/** Сдвиг фазы в секундах; отрицательное — случайный 0..10 с (Unity: Random.value * 10). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver")
	float PhaseOffset = -1.0f;

	// --- Порыв ветра (когда источник рядом) ---

	/** Включать реакцию на источник порыва (Unity: reactToPlayer). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver")
	bool bReactToGustSource = true;

	/** Дистанция срабатывания, см (Unity: 0.45 м ×100 = 45; в ×4-сцене спеки — 180). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float GustRadius = 45.0f;

	/** Добавка к множителю амплитуды (1.5 => до 2.5×; Unity: gustBoost). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float GustBoost = 1.5f;

	/** Скорость сглаживания порыва, 1/с (Unity: gustSmooth = 3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float GustSmooth = 3.0f;

	/** Actor-источник порыва (аналог CheeseRider); можно задать и через SetGustActor(). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver")
	TObjectPtr<AActor> GustActor;

	// --- При победе ---

	/** Вращаться при победе (Unity: spinOnWin). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver")
	bool bSpinOnWin = true;

	/** Скорость вращения вокруг шеста, град/с (Unity: 60; финишный флаг: 120). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver", meta = (UIMin = "0"))
	float WinSpinSpeed = 60.0f;

	// --- Цель ---

	/**
	 * Компонент-полотнище, которое вращается. Если не задан — вращается корневой
	 * компонент владельца (полное совпадение с Unity, где компонент висит на GO флага).
	 */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|FlagWaver")
	TObjectPtr<USceneComponent> WaveTarget;

private:
	virtual void BeginPlay() override;

	/** Разрешает целевой компонент и снимает его базовый относительный трансформ. */
	void ResolveTargetAndCaptureBase();

	// Базовый относительный поворот цели (снят в BeginPlay / при смене цели).
	FQuat BaseRelativeQuat = FQuat::Identity;
	TWeakObjectPtr<USceneComponent> ResolvedTarget;

	float Phase = 0.0f;				// фазовый сдвиг, с
	float Gust = 0.0f;				// текущий уровень порыва 0..1
	float WinSpinAngle = 0.0f;		// накопленный угол победного вращения, градусы
	float SearchTimer = 0.0f;		// таймер ленивого повтора поиска цели, с
	bool bWinSpinning = false;		// победное вращение включено (StartWinSpin)
};
