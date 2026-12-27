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
	AddBinding(ERollInputAction::PuzzleUse,   EKeys::E, EKeys::Gamepad_FaceButton_Left);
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
				// Rebuild the map using the current action list. Legacy save games
				// may contain enum values that no longer represent any input.
				auto SavedBindings = MoveTemp(Profile->Bindings);
				Profile->Bindings = GetDefault<UCheeseRollProfile>()->Bindings;
				for (auto& Entry : Profile->Bindings)
				{
					if (const auto* Saved = SavedBindings.Find(Entry.Key))
					{
						if (Saved->Keyboard.IsValid()) Entry.Value.Keyboard = Saved->Keyboard;
						if (Saved->Gamepad.IsValid()) Entry.Value.Gamepad = Saved->Gamepad;
					}
				}
				// Older profiles may already use E or X. Keep every existing action in place.
				TSet<FKey> InUse;
				for (const auto& Entry : Profile->Bindings)
				{
					if (Entry.Key == ERollInputAction::PuzzleUse) continue;
					InUse.Add(Entry.Value.Keyboard);
					InUse.Add(Entry.Value.Gamepad);
				}
				auto& Use = Profile->Bindings.FindChecked(ERollInputAction::PuzzleUse);
				if (InUse.Contains(Use.Keyboard))
				{
					for (const FKey& Key : { EKeys::E, EKeys::F, EKeys::Q, EKeys::C, EKeys::V,
						EKeys::G, EKeys::Z, EKeys::T, EKeys::X })
						if (!InUse.Contains(Key)) { Use.Keyboard = Key; break; }
				}
				if (InUse.Contains(Use.Gamepad))
				{
					for (const FKey& Key : { EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
						EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_FaceButton_Right,
						EKeys::Gamepad_RightThumbstick, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftTrigger,
						EKeys::Gamepad_FaceButton_Bottom })
						if (!InUse.Contains(Key)) { Use.Gamepad = Key; break; }
				}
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
	const FCGActionBinding* Found = GetDefault<UCheeseRollProfile>()->Bindings.Find(Action);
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
