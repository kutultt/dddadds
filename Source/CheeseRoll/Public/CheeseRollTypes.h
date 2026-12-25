#pragma once

#include "CoreMinimal.h"

/** Скины мыши (F5). White — замена меша мыши; остальное — акссесуары поверх базовой мыши. */
UENUM(BlueprintType)
enum class ECheeseSkin : uint8
{
	White		UMETA(DisplayName = "White"),
	SantaHat	UMETA(DisplayName = "SantaHat"),
	NJacket		UMETA(DisplayName = "NJacket"),
	NPants		UMETA(DisplayName = "NPants")
};

/** Пути импортированных StaticMesh (контракт для python-импорта: /Game/Models/<name>). */
namespace CheeseRollMeshPaths
{
	static const FName Cheese(TEXT("Models/Cheese"));
	// Мышь и аксессуары грузятся по строчным путям:
	static const TCHAR* Mouse = TEXT("/Game/Models/mouse");
	static const TCHAR* SkinWhite = TEXT("/Game/Models/skin_white");
	static const TCHAR* SkinSantaHat = TEXT("/Game/Models/skin_santa_hat");
	static const TCHAR* SkinNJacket = TEXT("/Game/Models/skin_njacket");
	static const TCHAR* SkinNPants = TEXT("/Game/Models/skin_npants");
}

/** Ключевые константы масштаба (спека 25.12.2026): всё в сантиметрах. */
namespace CheeseRollScale
{
	static constexpr float WheelRadius = 70.f;			// сыр R=0.70 м
	static constexpr float WheelThickness = 42.f;		// толщина 0.42 м
	static constexpr float MouseHeight = 35.f;			// мышь 0.35 м
	static constexpr float FloorZ = -300.f;				// пол
	static constexpr float FallZ = -150.f;				// порог падения (решение координатора)
	static constexpr float TrackStartX = -460.f;
	static constexpr float TrackEndX = 488.f;
}
