#pragma once

#include "CoreMinimal.h"

/** Скины мыши (F5). White сохраняет старый индекс сохранений. Белая мышка теперь доступна всем. */
UENUM(BlueprintType)
enum class ECheeseSkin : uint8
{
	White		UMETA(DisplayName = "White"),
	SantaHat	UMETA(DisplayName = "SantaHat"),
	NJacket		UMETA(DisplayName = "NJacket"),
	NPants		UMETA(DisplayName = "NPants")
};

namespace CheeseRollMeshPaths
{
	inline constexpr auto Cheese = TEXT("/Game/Meadow/SM_Butterwheel.SM_Butterwheel");
	inline constexpr auto Mouse = TEXT("/Game/Meadow/Rider/SK_Sugar.SK_Sugar");
	inline constexpr auto SkinSantaHat = TEXT("/Game/Meadow/Rider/SK_Cap.SK_Cap");
	inline constexpr auto SkinNJacket = TEXT("/Game/Meadow/Rider/SK_Coat.SK_Coat");
	inline constexpr auto SkinNPants = TEXT("/Game/Meadow/Rider/SK_Breeches.SK_Breeches");
}

namespace CheeseRollScale
{
	static constexpr float WheelRadius = 70.f;
	static constexpr float WheelThickness = 42.f;
	static constexpr float MouseHeight = 120.f;
	static constexpr float FallZ = -300.f;
}
