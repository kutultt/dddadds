#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "InputCoreTypes.h"
#include "CheeseRollTypes.h"
#include "CheeseRollProfile.generated.h"

/** Язык интерфейса (F2). */
UENUM(BlueprintType)
enum class ERollLanguage : uint8
{
	English,
	Russian
};

/** Пресет качества графики (F2: вкладка «Графика»). */
UENUM(BlueprintType)
enum class ERollGraphicsPreset : uint8
{
	Low,
	Medium,
	High,
	Epic
};

/** Оконный режим (F2: вкладка «Графика»). */
UENUM(BlueprintType)
enum class ERollWindowMode : uint8
{
	Windowed,
	Borderless,
	Fullscreen
};

/** Действия управления, которые ремапятся в меню «Управление» (F1/F2). */
UENUM(BlueprintType)
enum class ERollInputAction : uint8
{
	RollForward,
	RollBack,
	SteerLeft,
	SteerRight,
	Jump,
	Sprint,
	Respawn,
	Pause
};

/** Привязка действия: отдельно клавиатура и геймпад (F1). */
USTRUCT(BlueprintType)
struct FCGActionBinding
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Binding")
	FKey Keyboard; // по умолчанию невалидный (FKey() — пустой)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Binding")
	FKey Gamepad;
};

/**
 * Профиль игрока: язык, биндинги, чувствительности, графика, скины (F2/F5).
 * Хранится через UGameplayStatics в слот "CheeseRollProfile".
 */
UCLASS()
class UCheeseRollProfile : public USaveGame
{
	GENERATED_BODY()

public:
	UCheeseRollProfile();

	/** Имя слота сохранения. */
	static FString GetSlotName() { return FString(TEXT("CheeseRollProfile")); }

	/** Загрузить профиль из слота; если нет — создать с дефолтами (язык из системной локали). */
	static UCheeseRollProfile* LoadOrCreate();

	/** Сохранить профиль в слот. */
	static void Save(const UCheeseRollProfile* Profile);

	/** Дефолтная привязка действия (клавиатура + геймпад). */
	static FCGActionBinding GetDefaultBinding(ERollInputAction Action);

	/** Язык по системной локали: ru → Russian, иначе English. */
	static ERollLanguage GetDefaultLanguage();

	// --- Данные ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile")
	ERollLanguage Language = ERollLanguage::English;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile")
	TMap<ERollInputAction, FCGActionBinding> Bindings;

	/** Чувствительность мыши (множитель yaw). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float MouseYaw = 1.f;

	/** Масштаб стика геймпада. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float StickScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile")
	ERollGraphicsPreset GraphicsPreset = ERollGraphicsPreset::Medium;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile")
	bool bShadows = true;

	/** Дальность прорисовки (множитель sg.ViewDistanceScale). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float ViewDistance = 1.f;

	/** Лимит FPS; 0 = без лимита. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile", meta = (ClampMin = "0", ClampMax = "240"))
	int32 FPSCap = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CheeseRoll|Profile")
	ERollWindowMode WindowMode = ERollWindowMode::Borderless;

	/** Найденные на карте скины (F5). */
	UPROPERTY()
	TSet<ECheeseSkin> UnlockedSkins;

	/** Надетые скины/аксессуары (F5). White взаимоисключающ с аксессуарами. */
	UPROPERTY()
	TSet<ECheeseSkin> EquippedSkins;
};
