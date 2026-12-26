#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ConfettiBurstComponent.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Один кусочек конфетти: actor с UStaticMeshComponent (кубик /Engine/BasicShapes/Cube).
 * Движение кинематическое — ручная интеграция физики в TickComponent
 * UConfettiBurstComponent (без Rigidbody/коллайдеров, физику не затрагивает).
 * Actor'ы создаются пулом внутри UConfettiBurstComponent и переиспользуются.
 */
UCLASS()
class AConfettiPiece : public AActor
{
	GENERATED_BODY()

public:
	AConfettiPiece();

	/** Кинематическое состояние кусочка (владеет UConfettiBurstComponent, не сам actor). */
	FVector Velocity = FVector::ZeroVector;		// см/с
	FVector SpinRate = FVector::ZeroVector;		// град/с
	float Age = 0.0f;							// время жизни, с
	bool bActive = false;						// кусочек сейчас летит

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll|Confetti")
	TObjectPtr<UStaticMeshComponent> Mesh;
};

/**
 * Порт ConfettiBurst.cs (Unity) → взрыв мелких ярких кубиков-конфетти на финише.
 *
 * От Unity-оригинала:
 * - автосрабатывание при победе (опрос GameManager.Finished) заменено явным вызовом
 *   TriggerBurst() координатором (запрет зависимостей от классов игры);
 * - вместо создания/уничтожения GameObject'ов и клонов материалов — пул заранее
 *   выделенных actor'ов с UStaticMeshComponent (куб /Engine/BasicShapes/Cube) и
 *   пул динамических материалов по одному на цвет (нет аллокаций в тике);
 * - количество кусочков ограничено пулом (MaxPoolSize) — «лимит частиц».
 *
 * Куда вешать: на любой actor в сцене (например, на сыр/корень игрока); точка
 * взрыва передаётся в TriggerBurst(Location, Count).
 */
UCLASS(ClassGroup = (CheeseRoll), meta = (BlueprintSpawnableComponent))
class UConfettiBurstComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UConfettiBurstComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Мгновенный запуск взрыва (аналог Unity Burst()). Можно вызывать из любого места.
	 * @param Location точка взрыва (см);
	 * @param Count количество кусочков (< 0 — взять BurstCount из свойства).
	 * Активных кусочков больше MaxPoolSize не поднимается (лимит частиц).
	 */
	UFUNCTION(BlueprintCallable, Category = "CheeseRoll|ConfettiBurst")
	void TriggerBurst(FVector Location, int32 Count = -1);

protected:
	// --- Взрыв ---

	/** Количество кусочков по умолчанию (Unity: count = 28). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0", ClampMin = "0"))
	int32 BurstCount = 28;

	/** Высота начала взлёта над точкой, см (Unity: 0.35 м ×100 = 35; в ×4-сцене спеки — 140). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float BurstHeight = 35.0f;

	/** Разлёт в стороны, см (Unity: 0.18 ×100 = 18; в ×4-сцене — 72). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float Spread = 18.0f;

	/** Начальная вертикальная скорость, см/с (Unity: 1.6 ×100 = 160; в ×4-сцене — 640; ×rand 0.6..1.3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float UpSpeed = 160.0f;

	/** Скорость разлёта в стороны, см/с (Unity: 0.8 ×100 = 80; в ×4-сцене — 320). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float SideSpeed = 80.0f;

	/**
	 * «Конфетная» гравитация, см/с² — значение из mapping.md (Unity: 3.5 м/с², меньше
	 * обычной — парение; ×100-сцена: 350, ×4-сцена: 1400; обычная гравитация UE ≈ 980).
	 */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float Gravity = 1400.0f;

	/** Время жизни кусочка, с (Unity: lifeTime = 3). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float LifeTime = 3.0f;

	/** Время усадки в конце жизни, с (Unity: fadeTime = 0.6). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float FadeTime = 0.6f;

	// --- Вид ---

	/** Размер кубика, см (Unity: 0.012 ×100 = 1.2; в ×4-сцене — 4.8). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "0"))
	float PieceSize = 1.2f;

	/** Лимит частиц: максимум кусочков в пуле одновременно. */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst", meta = (UIMin = "1", ClampMin = "1"))
	int32 MaxPoolSize = 64;

	/** Цвета конфетти (Unity: 5 — сырный, красный, синий, зелёный, розовый). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst")
	TArray<FLinearColor> Colors =
	{
		FLinearColor(0.95f, 0.75f, 0.20f, 1.0f),	// сырный
		FLinearColor(0.90f, 0.20f, 0.20f, 1.0f),	// красный
		FLinearColor(0.30f, 0.70f, 1.00f, 1.0f),	// синий
		FLinearColor(0.50f, 0.90f, 0.40f, 1.0f),	// зелёный
		FLinearColor(1.00f, 0.60f, 0.80f, 1.0f),	// розовый
	};

	/** Имя цветового параметра материала (у /Engine/BasicShapes/BasicShapeMaterial есть «Color»; запасной — «BaseColor»). */
	UPROPERTY(EditAnywhere, Category = "CheeseRoll|ConfettiBurst")
	FName ColorParameterName = FName(TEXT("Color"));

private:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Загружает меш/материалы и доводит пул до MaxPoolSize (вне тика). */
	void EnsurePool();

	/** Запускает один кусочек из точки Origin. */
	void ActivatePiece(AConfettiPiece* Piece, const FVector& Origin);

	/** Гасит кусочек (по таймеру жизни): скрывает и помечает неактивным. */
	void DeactivatePiece(AConfettiPiece* Piece);

	// Пул кусочков (UPROPERTY — чтобы GC не собрал активные actor'ы).
	UPROPERTY()
	TArray<TObjectPtr<AConfettiPiece>> Pool;

	// Динамические материалы по одному на цвет (аналог клонов материалов в Unity).
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> ColorMaterials;

	// Кэш меша кубика (UPROPERTY — защита от GC).
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;
};
