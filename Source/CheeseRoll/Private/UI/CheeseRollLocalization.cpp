#include "UI/CheeseRollLocalization.h"

ERollLanguage FCheeseRollLocalization::CurrentLanguage = ERollLanguage::English;

FString FCheeseRollLocalization::Get(const TCHAR* Key)
{
	// Таблица строк (F2). Английский — базовый, русский — полный перевод.
	static const FEntry Table[] =
	{
		// --- Главное меню / пауза ---
		{ TEXT("Menu.Title"),            TEXT("CHEESEROLL"),                 TEXT("CHEESEROLL") },
		{ TEXT("Menu.Play"),             TEXT("New game"),                  TEXT("Новая игра") },
		{ TEXT("Menu.Continue"),         TEXT("Continue"),                  TEXT("Продолжить") },
		{ TEXT("Menu.Settings"),         TEXT("Settings"),                  TEXT("Настройки") },
		{ TEXT("Menu.Skins"),            TEXT("Skins"),                     TEXT("Скины") },
		{ TEXT("Menu.Quit"),             TEXT("Quit"),                      TEXT("Выход") },

		// --- Настройки: вкладки и общее ---
		{ TEXT("Settings.Title"),              TEXT("Settings"),              TEXT("Настройки") },
		{ TEXT("Settings.Tab.Controls"),       TEXT("Controls"),              TEXT("Управление") },
		{ TEXT("Settings.Tab.Sensitivity"),    TEXT("Sensitivity"),           TEXT("Сенса") },
		{ TEXT("Settings.Tab.Language"),       TEXT("Language"),              TEXT("Язык") },
		{ TEXT("Settings.Tab.Graphics"),       TEXT("Graphics"),              TEXT("Графика") },
		{ TEXT("Settings.Back"),               TEXT("Back"),                  TEXT("Назад") },
		{ TEXT("Settings.PressKey"),           TEXT("Press a key..."),        TEXT("Нажмите клавишу...") },
		{ TEXT("Settings.PressButton"),        TEXT("Press a button..."),     TEXT("Нажмите кнопку...") },
		{ TEXT("Settings.CancelHint"),         TEXT("Esc - cancel"),          TEXT("Esc - отмена") },
		{ TEXT("Settings.Keyboard"),           TEXT("Keyboard"),              TEXT("Клавиатура") },
		{ TEXT("Settings.Gamepad"),            TEXT("Gamepad"),               TEXT("Геймпад") },
		{ TEXT("Settings.MouseYaw"),           TEXT("Mouse sensitivity"),     TEXT("Чувствительность мыши") },
		{ TEXT("Settings.StickScale"),         TEXT("Stick sensitivity"),     TEXT("Чувствительность стика") },

		// --- Настройки: графика ---
		{ TEXT("Settings.Preset"),             TEXT("Quality preset"),        TEXT("Пресет качества") },
		{ TEXT("Settings.Shadows"),            TEXT("Shadows"),               TEXT("Тени") },
		{ TEXT("Settings.ViewDistance"),       TEXT("View distance"),         TEXT("Дальность прорисовки") },
		{ TEXT("Settings.FPSCap"),             TEXT("FPS limit"),             TEXT("Лимит FPS") },
		{ TEXT("Settings.FPSCap.Unlimited"),   TEXT("Unlimited"),             TEXT("Без лимита") },
		{ TEXT("Settings.WindowMode"),         TEXT("Window mode"),           TEXT("Оконный режим") },
		{ TEXT("Settings.Window.Windowed"),    TEXT("Windowed"),              TEXT("В окне") },
		{ TEXT("Settings.Window.Borderless"),  TEXT("Borderless"),            TEXT("Без рамки") },
		{ TEXT("Settings.Window.Fullscreen"),  TEXT("Fullscreen"),            TEXT("На весь экран") },
		{ TEXT("Settings.Preset.Low"),         TEXT("Low"),                   TEXT("Низкий") },
		{ TEXT("Settings.Preset.Medium"),      TEXT("Medium"),                TEXT("Средний") },
		{ TEXT("Settings.Preset.High"),        TEXT("High"),                  TEXT("Высокий") },
		{ TEXT("Settings.Preset.Epic"),        TEXT("Epic"),                  TEXT("Эпик") },

		// --- Действия (вкладка «Управление», F1) ---
		{ TEXT("Action.RollForward"), TEXT("Roll forward"), TEXT("Вперёд (газ)") },
		{ TEXT("Action.RollBack"),    TEXT("Roll back"),    TEXT("Назад (тормоз)") },
		{ TEXT("Action.SteerLeft"),   TEXT("Steer left"),   TEXT("Руль влево") },
		{ TEXT("Action.SteerRight"),  TEXT("Steer right"),  TEXT("Руль вправо") },
		{ TEXT("Action.Jump"),        TEXT("Jump / grab"),  TEXT("Прыжок / зацепка") },
		{ TEXT("Action.Sprint"),      TEXT("Sprint"),       TEXT("Бег") },
		{ TEXT("Action.Respawn"),     TEXT("Respawn"),      TEXT("Респаун") },
		{ TEXT("Action.Pause"),       TEXT("Pause"),        TEXT("Пауза") },
		{ TEXT("HUD.JumpPower"),      TEXT("JUMP"),          TEXT("ПРЫЖОК") },
		{ TEXT("HUD.Balance"),        TEXT("Keep the dot in the centre"), TEXT("Удерживай точку в центре круга") },

		{ TEXT("Action.PuzzleUse"),   TEXT("Use / sniff"),     TEXT("Действие / нюх") },
		{ TEXT("Puzzle.Grab"), TEXT("Grip the weight"), TEXT("Взяться за груз") },
		{ TEXT("Puzzle.Release"), TEXT("Let go"), TEXT("Отпустить груз") },
		{ TEXT("Puzzle.Gnaw"), TEXT("Hold to gnaw"), TEXT("Удерживай, чтобы грызть") },
		{ TEXT("Puzzle.Take"), TEXT("Pick up battery"), TEXT("Взять батарейку") },
		{ TEXT("Puzzle.Drop"), TEXT("Put down battery"), TEXT("Положить батарейку") },
		{ TEXT("Puzzle.Plug"), TEXT("Insert battery"), TEXT("Вставить батарейку") },
		{ TEXT("Puzzle.RulerHint"), TEXT("Move the weight onto the mark. Climb the ruler to the shelf."), TEXT("Подвинь груз на метку и поднимись по линейке на полку.") },
		{ TEXT("Puzzle.DoorHint"), TEXT("Gnaw through the rope at the edge. Walk across the door."), TEXT("Перегрызи верёвку у края и пройди по дверце.") },
		{ TEXT("Puzzle.FanHint"), TEXT("Insert the battery. Jump from the arrows in front of the fan."), TEXT("Вставь батарейку и прыгни со стрелок перед вентилятором.") },
		{ TEXT("Puzzle.Controls"), TEXT("{0}  Jump     ·     {1}  Retry"), TEXT("{0}  Прыжок     ·     {1}  Заново") },
		{ TEXT("HUD.WestButton"), TEXT("X"), TEXT("X") },
		{ TEXT("HUD.ViewButton"), TEXT("View"), TEXT("View") },
		{ TEXT("Memory.Counter"), TEXT("Memories    {0} / 5"), TEXT("Воспоминания    {0} / 5") },
		{ TEXT("Memory.0"), TEXT("A button from home"), TEXT("Пуговица от маминого пальто") },
		{ TEXT("Memory.1"), TEXT("An old postage stamp"), TEXT("Марка со старого письма") },
		{ TEXT("Memory.2"), TEXT("My first coin"), TEXT("Моя первая монета") },
		{ TEXT("Memory.3"), TEXT("A glass marble"), TEXT("Стеклянный шарик из детства") },
		{ TEXT("Memory.4"), TEXT("The pantry key"), TEXT("Ключик от кладовой") },
		{ TEXT("Crossing.1"), TEXT("Jump from lid to lid"), TEXT("Перепрыгни по крышкам") },
		{ TEXT("Crossing.2"), TEXT("Push the tin up to the ledge"), TEXT("Подтолкни банку к полке") },
		{ TEXT("Crossing.3"), TEXT("Keep to the middle"), TEXT("Держись середины доски") },
		{ TEXT("Bottom.Scent"), TEXT("{0}   Sniff for Gouda"), TEXT("{0}   Принюхаться") },
		{ TEXT("Depth.Bottom"), TEXT("Gouda! Where did you roll off to?"), TEXT("Гауда! Куда же ты укатился?") },
		{ TEXT("Depth.Turn"), TEXT("Turn the valve"), TEXT("Повернуть вентиль") },
		{ TEXT("Depth.Open"), TEXT("The grate is lifting."), TEXT("Решётка поднимается.") },
		{ TEXT("Depth.Use"), TEXT("{0}    {1}"), TEXT("{0}    {1}") },
		{ TEXT("Depth.Dark"), TEXT("Blackwater. The firefly knows the way."), TEXT("Глухие завалы. Светлячок знает дорогу.") },
		{ TEXT("Dark.Guide"), TEXT("{0}   Send the firefly ahead"), TEXT("{0}   Послать светлячка вперёд") },
		{ TEXT("Crossing.4"), TEXT("Zigzag across the yellow steps"), TEXT("Прыгай зигзагом по жёлтым кромкам") },
		{ TEXT("Crossing.5"), TEXT("Jump aboard and wait for the far stop"), TEXT("Запрыгни в тележку и дождись остановки") },
		{ TEXT("Crossing.6"), TEXT("Jump before the grates give way"), TEXT("Прыгай, пока настил не рухнул") },
		{ TEXT("Lock.1"), TEXT("Match the lights from left to right"), TEXT("Повтори огни слева направо") },
		{ TEXT("Lock.2"), TEXT("Light up all three gauges"), TEXT("Зажги все три манометра") },
		{ TEXT("Lock.3"), TEXT("Catch the glowing load"), TEXT("Поймай подсвеченный груз") },
		{ TEXT("Lock.Approach"), TEXT("Stand on a pad   ·   {0}  Use   ·   {1}  Retry"), TEXT("Встань на плиту   ·   {0}  Действие   ·   {1}  Заново") },
		{ TEXT("Lock.Controls"), TEXT("{0}    ·    {1}  Retry"), TEXT("{0}    ·    {1}  Заново") },
		{ TEXT("Lock.Relay"), TEXT("Select this light"), TEXT("Выбрать цвет") },
		{ TEXT("Lock.Pump"), TEXT("Toggle valve"), TEXT("Переключить клапан") },
		{ TEXT("Lock.Magnet"), TEXT("Lower magnet"), TEXT("Опустить магнит") },
		{ TEXT("Lock.RelayHint"), TEXT("Step on the matching pads in the order shown at the top."), TEXT("Нажимай плиты по цветам верхних ламп слева направо.") },
		{ TEXT("Lock.PumpHint"), TEXT("The outer valves also change the adjacent gauge."), TEXT("Крайние клапаны переключают и соседний манометр.") },
		{ TEXT("Lock.MagnetHint"), TEXT("Lower the magnet as it passes over the lit load."), TEXT("Опусти магнит, когда он окажется над подсвеченным грузом.") },
		{ TEXT("Depth.Crack"), TEXT("Squeeze through the crack"), TEXT("Протиснуться в щель") },
		{ TEXT("Depth.Warren"), TEXT("The trail runs through the pipe."), TEXT("След уходит в трубу.") },
		{ TEXT("Depth.Leave"), TEXT("Descend into Blackwater"), TEXT("Спуститься в глухие завалы") },
		{ TEXT("Depth.Mount"), TEXT("Climb onto the Gouda"), TEXT("Забраться на Гауду") },
		{ TEXT("Depth.There"), TEXT("There it goes! Past that drain!"), TEXT("Вон он! Укатился за водосток!") },
		{ TEXT("Menu.Subtitle"), TEXT("Depths of the Dump"), TEXT("Глубины свалки") },
		{ TEXT("Subtitle.Next"), TEXT("{0} — next"), TEXT("{0} — дальше") },
		{ TEXT("Subtitle.Pip"), TEXT("Pip"), TEXT("Пип") },
		{ TEXT("Depth.Light"), TEXT("We made it, Gouda."), TEXT("Мы выбрались, Гауда.") },
		// --- HUD (F4/F6) ---
		{ TEXT("HUD.Time"),                 TEXT("TIME"),                          TEXT("ВРЕМЯ") },
		{ TEXT("HUD.Falls"),                TEXT("Falls: {0}"),                    TEXT("Падения: {0}") },
		{ TEXT("HUD.Height"),               TEXT("HEIGHT  {0} / {1} m"), TEXT("ВЫСОТА  {0} / {1} м") },
		{ TEXT("HUD.Message.Skin"),         TEXT("New skin unlocked!"),           TEXT("Открыт новый скин!") },
		{ TEXT("HUD.Message.Fall"),         TEXT("Falling!"),                     TEXT("Падение!") },
		{ TEXT("HUD.Win.Title"),            TEXT("Pip made it out!"),             TEXT("Пип выбрался!") },
		{ TEXT("HUD.Win.Time"),             TEXT("Time: {0}"),                     TEXT("Время: {0}") },
		{ TEXT("HUD.Win.Height"),           TEXT("Height  {0} m"),                TEXT("Высота  {0} м") },
		{ TEXT("HUD.Win.Best"),             TEXT("Peak height  {0} m"),           TEXT("Рекорд высоты  {0} м") },
		{ TEXT("HUD.Chase"),                TEXT("Wait up, cheese!"),             TEXT("Сыр, постой!") },
		{ TEXT("HUD.Drop"),                 TEXT("Wait for me!"),              TEXT("Подожди меня!") },
		{ TEXT("HUD.Wake"),                 TEXT("Where did my cheese go?"),      TEXT("А где мой сыр?") },
		{ TEXT("HUD.Search"),               TEXT("Find the cheese and walk up to it"), TEXT("Найди сыр и подойди к нему") },
		{ TEXT("HUD.SearchKeys"),           TEXT("{0}  /  Left stick"),           TEXT("{0}  /  Левый стик") },
		{ TEXT("HUD.Skip"),                 TEXT("{0}    Skip"),                   TEXT("{0}    Пропустить") },
		{ TEXT("HUD.Grab"),                 TEXT("{0}    Grab!"),                  TEXT("{0}    Зацепиться!") },
		{ TEXT("HUD.Space"),                TEXT("Space"),                        TEXT("Пробел") },
		{ TEXT("HUD.SouthButton"),          TEXT("A"),                            TEXT("A") },
		{ TEXT("HUD.Win.Again"),            TEXT("Again"),                         TEXT("Заново") },
		{ TEXT("HUD.Win.Menu"),             TEXT("Main menu"),                     TEXT("Главное меню") },

		// --- Скины (F5) ---
		{ TEXT("Skin.SantaHat"), TEXT("Santa Hat"),       TEXT("Новогодняя шапка") },
		{ TEXT("Skin.NJacket"),  TEXT("New Year Jacket"), TEXT("Новогодняя куртка") },
		{ TEXT("Skin.NPants"),   TEXT("New Year Pants"), TEXT("Новогодние штаны") },
		{ TEXT("Skin.Locked"),   TEXT("Not found"),       TEXT("Не найдено") },
		{ TEXT("Skin.Equip"),    TEXT("Equip"),           TEXT("Надеть") },
		{ TEXT("Skin.Unequip"),  TEXT("Remove"),          TEXT("Снять") },
	};

	const bool bRussian = (CurrentLanguage == ERollLanguage::Russian);

	for (const FEntry& Entry : Table)
	{
		if (FCString::Strcmp(Entry.Key, Key) == 0)
		{
			const TCHAR* Value = bRussian ? Entry.Russian : Entry.English;
			if (Value && Value[0] != TEXT('\0'))
			{
				return FString(Value);
			}
			// Пустой перевод — фолбэк на английский.
			if (Entry.English && Entry.English[0] != TEXT('\0'))
			{
				return FString(Entry.English);
			}
			break;
		}
	}

	// Ключ не найден — возвращаем его же (видно в UI при ошибке).
	return FString(Key);
}
