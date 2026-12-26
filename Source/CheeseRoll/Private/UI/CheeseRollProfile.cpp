#include "UI/CheeseRollProfile.h"
#include "Kismet/GameplayStatics.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"

UCheeseRollProfile::UCheeseRollProfile()
{
	// Дефолты из маппинга (Unity): W/S — газ/тормоз, A/D — руль, Space — прыжок,
	// R — респаун, Shift — бег (F7), Escape / Gamepad Menu — пауза.
	auto AddBinding = [this](ERollInputAction Action, const FKey& KeyboardKey, const FKey& GamepadKey)
	{
		FCGActionBinding Binding;
		Binding.Keyboard = KeyboardKey;
		Binding.Gamepad = GamepadKey;
		Bindings.Add(Action, Binding);
	};
	AddBinding(ERollInputAction::RollForward, EKeys::W, EKeys::Gamepad_DPad_Up);
	AddBinding(ERollInputAction::RollBack,    EKeys::S, EKeys::Gamepad_DPad_Down);
	AddBinding(ERollInputAction::SteerLeft,   EKeys::A, EKeys::Gamepad_DPad_Left);
	AddBinding(ERollInputAction::SteerRight,  EKeys::D, EKeys::Gamepad_DPad_Right);
	AddBinding(ERollInputAction::Jump,        EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom);
	AddBinding(ERollInputAction::Sprint,      EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick);
	AddBinding(ERollInputAction::Respawn,     EKeys::R, EKeys::Gamepad_Special_Left);
	AddBinding(ERollInputAction::Pause,       EKeys::Escape, EKeys::Gamepad_Special_Right);
}

UCheeseRollProfile* UCheeseRollProfile::LoadOrCreate()
{
	const FString Slot = GetSlotName();

	if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
	{
		if (USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(Slot, 0))
		{
			if (UCheeseRollProfile* Profile = Cast<UCheeseRollProfile>(Loaded))
			{
				return Profile;
			}
		}
	}

	UCheeseRollProfile* Profile = NewObject<UCheeseRollProfile>(GetTransientPackage());
	Profile->Language = GetDefaultLanguage();
	return Profile;
}

void UCheeseRollProfile::Save(const UCheeseRollProfile* Profile)
{
	if (!Profile)
	{
		return;
	}
	UGameplayStatics::SaveGameToSlot(const_cast<UCheeseRollProfile*>(Profile), GetSlotName(), 0);
}

FCGActionBinding UCheeseRollProfile::GetDefaultBinding(ERollInputAction Action)
{
	UCheeseRollProfile Defaults;
	const FCGActionBinding* Found = Defaults.Bindings.Find(Action);
	return Found ? *Found : FCGActionBinding();
}

ERollLanguage UCheeseRollProfile::GetDefaultLanguage()
{
	const FInternationalization& Intl = FInternationalization::Get();
	// GetCurrentLanguage возвращает FCultureRef (TSharedRef<FCulture>), не указатель.
	const FCultureRef Culture = Intl.GetCurrentLanguage();
	const FString TwoLetter = Culture->GetTwoLetterISOLanguageName();
	if (TwoLetter.Equals(TEXT("ru"), ESearchCase::IgnoreCase))
	{
		return ERollLanguage::Russian;
	}
	return ERollLanguage::English;
}
