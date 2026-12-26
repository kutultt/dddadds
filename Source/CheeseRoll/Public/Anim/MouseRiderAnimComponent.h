#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MouseRiderAnimComponent.generated.h"

/**
 * Порт MouseRiderAnim.cs (Unity) → дополнительная анимация мыши поверх движения пиона:
 * кивки (тангаж), виляние (крен) и подрагивание курса пропорционально скорости езды;
 * при победе (SetWinCelebrating(true)) — радостное виляние на месте.
 *
 * ВАЖНО: координатор (аналог CheeseRider.LateUpdate) каждый кадр абсолюбно задаёт
 * позицию и поворот мыши; компонент применяет только ДЕЛЬТУ вращения и тикает
 * в группе TG_PostUpdateWork (после тиков пиона), поэтому дельты не накапливаются.
 * Позицию мыши не трогает.
 *
 * Куда вешать: на actor мыши (его корень движется вместе с мышью).
 * Части (голова/хвост/уши) задаются массивом PartTargets (или SetPartTargets/AddPartTarget);
 * если частей нет — graceful fallback: все дельты применяются к корневому
 * визуальному компоненту владельца целиком (кивание всего визуала).
 *
 * От Unity-оригинала: GameManager не опрашивается (запрет зависимостей от классов игры) —
 * режим победы включается координатором вызовом SetWinCelebrating(bool).
 */
UCLASS(ClassGroup = (CheeseRoll), meta = (BlueprintSpawnableComponent))
class UMouseRiderAnimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMouseRiderAnimComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Привязка целей-частей (голова/хвост/уши — USceneComponent импортированных мешей).
	 * Пустой массив = дельты применяются к корневому визуальному компоненту владельца целиком.
	 * Базовые повороты частей снимаются при вызове; компоненты вне тика.
	 */
	void SetPartTargets(const TArray<TObjectPtr<USceneComponent>>& InTargets);

	/** Добавить одну цель-часть (базовый поворот снимается сразу). */
	void AddPartTarget(USceneComponent* InTarget);

	/** Режим победы (аналог опроса GameManager.Finished в Unity): радостное виляние. */
	void SetWinCelebrating(bool bInCelebrating);

	/** Текущий режим победы. */
	bool IsWinCelebrating() const { return bWinCelebrating; }

protected:
	// --- Кивки (тангаж) ---

	/** Амплитуда кивка на максимальной скорости, градусы (Unity: 3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float NodAmplitude = 3.0f;

	/** Частота кивков, Гц (Unity: 5). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float NodFrequency = 5.0f;

	// --- Виляние (крен) ---

	/** Амплитуда виляния на максимальной скорости, градусы (Unity: 4). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float WagAmplitude = 4.0f;

	/** Частота виляния, Гц (Unity: 3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float WagFrequency = 3.0f;

	// --- Подрагивание курса ---

	/** Амплитуда подрагивания, градусы (Unity: 2). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float TwitchAmplitude = 2.0f;

	/** Частота подрагивания, Гц (Unity: 1.7). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float TwitchFrequency = 1.7f;

	// --- Скорость ---

	/** Скорость, при которой амплитуда максимальна, см/с (Unity: 1.8 м/с ×100 = 180; в ×4-сцене спеки — 360). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float RefSpeed = 180.0f;

	/** Скорость сглаживания скорости, 1/с (Unity: smooth = 8). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float Smooth = 8.0f;

	// --- При победе ---

	/** Радостное виляние при победе (Unity: celebrateOnWin). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim")
	bool bCelebrateOnWin = true;

	/** Амплитуда победного виляния, градусы (Unity: 10). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float WinWagAmplitude = 10.0f;

	/** Частота победного виляния, Гц (Unity: 7). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim", meta = (UIMin = "0"))
	float WinWagFrequency = 7.0f;

	// --- Части ---

	/**
	 * Цели-части (голова/хвост/уши). Пусто — fallback на корневой визуал владельца.
	 * Не включайте сюда корень, если части — его дети (иначе двойное вращение).
	 */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|MouseRiderAnim")
	TArray<TObjectPtr<USceneComponent>> PartTargets;

private:
	virtual void BeginPlay() override;

	/** Снимает базовые относительные повороты всех целей-частей (вне тика). */
	void CapturePartBases();

	// Скорость (см/с): измеряется по перемещению актора-владельца.
	FVector LastPos = FVector::ZeroVector;
	bool bHasLastPos = false;
	float SmoothedSpeed = 0.0f;

	// Накопленные фазы (единицы — циклы, как _phaseNod/_phaseWag/_phaseTwitch в Unity).
	float PhaseNod = 0.0f;
	float PhaseWag = 0.0f;
	float PhaseTwitch = 0.0f;

	// Базовые относительные повороты целей-частей; параллельный массив к PartTargets
	// (снимаются в BeginPlay / SetPartTargets / AddPartTarget — вне тика).
	TArray<FQuat> PartBaseQuats;

	bool bWinCelebrating = false;
};
