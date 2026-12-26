# AGENTS.md — память сессии CheeseRoll → Unreal Engine 5.9

> ОБНОВЛЯЙ ЭТОТ ФАЙЛ каждые ~30–50k токенов и при любой смене статуса. Читай его первым делом после рестарта/потери контекста.
> Последнее обновление: 26.12.2026 ~12:10 (координатор). СТАТУС: **юзер хочет плейтест**. UI-код от Astra ИНТЕГРИРОВАН (7 файлов из UI-C) → **CheeseRollEditor build GREEN** (build_ui2/build_trigger/build_plugin — все Succeeded). Фиксы сборки: (1) SCheeseRollMainMenu.h SLATE_EVENT→SLATE_ARGUMENT (multicast-делегат), (2) SCheeseRollSettingsMenu.h OnChanged.ExecuteIfBound, (3) **DisableUnityBuildForModules={"CheeseRoll"} в обоих Target.cs** — unity склеивал CheeseMouse.cpp+CheeseRiderPawn.cpp в один TU → две anonymous-namespace LoadModelMesh = C2084 (файлы заморожены, поэтому обход через target-файлы). Фикс багов (минимальный, по спеке mapping.md, замороженные файлы): CGCheckpointTrigger — гейт IsA<ACharacter>→**IsA<APawn>** (пион=APawn! чекпоинты не срабатывали) + поле **IsFinish** → GS->NotifyFinished() (раньше не вызывалось никем — финиша не было). В uproject включён **EditorScriptingUtilities** (Python: EditorLevelLibrary.new_level/save_current_level/spawn_actor_from_class — деприкейчено в 5.9, но работает). DefaultEngine.ini: GameDefaultMap/EditorStartupMap=/Game/Maps/CheeseTrack, GlobalDefaultGameMode=/Script/CheeseRoll.CGGameMode. ОСТАЛОСЬ: (a) проверка масштаба cheese.fbx (Cheese.uasset уже импортирован probe-ом, bbox не проверен — ожидаемо 140×42×140), (b) импорт остальных 16 FBX в /Game/Models, (c) level-build скрипт (раскладка §5 ниже; die БЕЗ SpinningHazard в v1 — компонент ненадёжно добавляется из Python; флаги без FlagWaver), (d) плейтест юзером. Скилл-пикапы на карте не сделаны (F5 unlock через карту — потом).

## цель
Перенос игры CheeseRoll (Unity 6 → UE 5.9), это МИГРАЦИЯ, не перестройка.
Игра: мышь катится на сыре-катке по столу (паркур). Юзер — по-русски, ответить должен отчёт + скриншоты.
Бюджет юзера ~6 часов; юзер ушёл, ждёт финальный отчёт «что сделал».

## репозитории
- `C:\Users\mvdov\CheeseRoll` — Unity, ЗАМОРОЖЕН (read-only референс), ветка feat/implementation. НЕ коммитить, НЕ менять (исключение: `blender/models_v2/` — новые v2-FBX от модельера, `blender/generate_models_v2.py`).
- `C:\Users\mvdov\CheeseRollUnreal` — UE-проект, ветка main. Коммиты: d81a098 (skeleton), f3c9685 (editor green), ebaea57 (весь core C++ + anim + UI profile/localization, build green).
- Git identity для коммитов: `-c user.name=mvdov -c user.email=mvdov@localhost`.

## документация (читать!)
- `C:\Users\mvdov\CheeseRoll\docs\unreal_port\mapping.md` — ЕДИНЫЙ источник констант и раскладки трассы (раздел 5 — координаты в см для spawning'а; раздел 7 — риски).
- `C:\Users\mvdov\CheeseRoll\docs\unreal_port\design.md` — архитектура, F1–F7, acceptance criteria.

## сборка
- UE 5.9: `C:\Users\mvdov\Epic Games\UE_5.9` (SOURCE BUILD: нет пресборенных game-lib; editor target работает; packaging/game-exe НЕ работает → плейтест только через PIE/редактор).
- Команда сборки:
  `& 'C:\Users\mvdov\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat' CheeseRollEditor Win64 Development -Project='C:\Users\mvdov\CheeseRollUnreal\CheeseRoll.uproject' -WaitMutex`
- Логи сборки складывать в `C:\Users\mvdov\AppData\Local\Temp\opencode\build_*.log` и grep'ить `error C`.
- Headless Python (импорт ассетов/уровня):
  `& 'C:\Users\mvdov\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' 'C:\Users\mvdov\CheeseRollUnreal\CheeseRoll.uproject' -run=PythonScript -Script='<file.py>' -unattended -nosplash`
  (commandlet UPythonScriptCommandlet существует; -ExecutePythonScript в commandlet НЕ работает).
- NetFxSDK workaround уже вписан в реестр HKCU (без админки).

## ФИЧЕРЫ (спека подтверждена юзером 25.12.2026)
- Масштаб: сыр R=70см/толщина 42; мышь 35см (поза меерката, origin у лап); мир ×4 (стол 12×5.6м, пол z=-300, трасса -460…+488 см).
- F1 Xbox/XInput + Switch Pro, полный ремап. F2 меню: [Играть][Настройки][Скины][Выход], вкладки Управление/Сенса/Язык(EN/RU)/Графика. F3 оптимизация ≥60fps. F4 charge jump (удержание 0→1 за 1.2с, жёлтый бар на HUD, tap=0.45 импульса, кулдаун 0.4с, coyote 0.15с). F5 4 скина на карте (White, шапка, куртка, штаны) — unlock/equip через меню Скины. F6 индикатор цели сверху (дистанция + прогресс-бар с чекпоинтами, как Only Up). F7 бег Shift+L3 (×1.5, ремап).
- Ядро игры не меняется: физика, чекпоинты, финишный флаг, падение→респаун; трасса: книга-рампа, карандашный мост, кружка+линейка, стиратель, вращающийся кубик.

## КЛЮЧЕВЫЕ ОТКРЫТИЯ UE 5.9 (важно, всё проверено по исходникам движка!)
- `APlayerController::SetupPlayerInputComponent(UInputComponent*)` УДАЛЁН → новый virtual `SetupInputComponent()` (без аргументов), биндиться от члена `InputComponent`. Вызывается из InitInputSystem (ClientInitialize, до BeginPlay).
- `EKeys` в 5.9 — НЕ enum, а struct со static const FKey-членами (InputCoreTypes.h:346). `EKeys::None`/`Unassigned` НЕТ; невалидный ключ = `FKey()` по умолчанию.
- `GetComponentTransform()` есть только у USceneComponent, НЕ у UActorComponent (5.9).
- `FMath::FMoveTowards` нет → свой хелпер MoveTowardsFloat (уже в CheeseRiderPawn.cpp).
- `FInternationalization::GetCurrentLanguage()` возвращает `FCultureRef` (TSharedRef<FCulture>), не указатель; нужен include `Internationalization/Culture.h`.
- `UGameUserSettings::GetGameUserSettings()` — статический метод класса UGameUserSettings.
- `AController::Pawn` — член базового класса: локальные переменные `Pawn` в контроллере ловят C4458 (в этом билде warning=error) → называть `Rider`.
- Include-пути: `Camera/CameraComponent.h`, `GameFramework/GameUserSettings.h`, `Internationalization/Internationalization.h`.
- `IsA<ACharacter>()` требует include `GameFramework/Character.h`.
- TObjectPtr-амфибку в `AddIgnoredComponent` лечит `.Get()`.
- BuildSettingsVersion.V8 обязателен в обоих target-файлах (V5 конфликтует с общими бинарями 5.9).
- `Config/DefaultInput.ini`: DefaultPlayerInputClass/DefaultInputComponentClass → EnhancedInput (иначе BindAction умрёт в рантайме).

## АРХИТЕКТУРА (всё C++, без Blueprints; HUD — Slate на viewport; уровень — editor-Python или C++-спавн)
- `CheeseRollTypes.h`: ECheeseSkin {White, SantaHat, NJacket, NPants}; CheeseRollMeshPaths (/Game/Models/Cheese, mouse, skin_white, skin_santa_hat, skin_njacket, skin_npants); CheeseRollScale {WheelRadius 70, WheelThickness 42, MouseHeight 35, FloorZ -300, FallZ -150, TrackStartX -460, TrackEndX 488}.
- `ACheeseRiderPawn` — колесо: капсула R=70 H=140 вдоль Y; torque-физика через SetPhysicsAngularVelocityInRadians(+Δω, bAddToCurrent=true) в TG_PrePhysics (= Unity AddTorque VelocityChange); Roll/Steer/Sprint/charge jump; мышь = отдельный актор ACheeseMouse, позиционируется пионом (MouseStandHeight≈71); PendingSkins; GetChargeAlpha() для HUD; SetEquippedSkins(TArray<ECheeseSkin>).
- `ACheeseRollGameState` — таймер, чекпоинты (RegisterCheckpointReached(i)), падения (FallZ), финиш, прогресс; SetPlayerPawn.
- `ACheeseRollPlayerController` — Enhanced Input (IA создаются в коде; IA_Roll/IA_Steer Axis1D Cumulative; IA_Stick Gamepad_Left2D; Jump/Sprint/Respawn/Pause Boolean; минус-направления через UInputModifierNegate); ApplyProfile; OnPauseToggleRequested; Tick шлёт Roll/Steer в пион.
- `ACameraRig` — отдельный актор, TG_PostUpdateWork, ставится view target в GameMode PostLogin.
- `ACGGameMode` — Gamestate/PC/Pawn классы; InitGame задаёт respawn points [(-460,0,8), (-140,0,0), (320,0,0), (392,0,0)], 3 чекпоинта; RestartPlayer без PlayerStart → спавн (-460,0,79); PostLogin: ApplyProfile + CameraRig + GS->SetPlayerPawn.
- `ACGCheckpointTrigger` — Box, IsFinish, Index; вызывает GS->RegisterCheckpointReached.
- `USpinningHazardComponent` — 90°/с вокруг Z.
- Anim (5 компонентов, ГОТОВЫ, агент отчитался): FlagWaver (StartWinSpin/StopWinSpin/SetGustActor), MouseRiderAnim (SetPartTargets/SetWinCelebrating), WinCelebration (TriggerCelebration), ConfettiBurst (TriggerBurst(loc,count); Gravity=1400), IdleWobble. Все тикают в TG_PostUpdateWork. Координатор должен вызвать их при победе.
- UI (ПИШЕТ ВНЕШНИЙ ChatGPT Astra 6.3 по промпту `CheeseRoll\docs\unreal_port\ui_prompt_for_chatgpt.md`; оба субагента остановлены юзером): готовы CheeseRollProfile (SaveGame, слот "CheeseRollProfile", биндинги FKey, язык, графика, скины), CheeseRollLocalization (таблица EN/RU заморожена), CheeseRollUIStyle.h, SCheeseRollMainMenu.h/.cpp, SCheeseRollSettingsMenu.h. Остались (задача ChatGPT): CheeseRollUIManager (UGameInstanceSubsystem), SCheeseRollSettingsMenu.cpp, SCheeseRollSkinsMenu.h/.cpp, SCheeseRollHUD.h/.cpp. Конвейер контрактов: ACheeseRiderPawn::GetChargeAlpha/SetEquippedSkins; ACheeseRollPlayerController::ApplyProfile/OnPauseToggleRequested; ACheeseRollGameState::GetGoalProgress/GetRespawnPoints/OnCheckpointReached/OnRunFinished/OnFallHappened.
- СЛАЙТ-РУТИНГ ВВОДА (проверено в 5.9): клавиши идут ТОЛЬКО по пути фокуса (tunnel OnPreviewKeyDown → bubble OnKeyDown, SlateApplication.cpp:5177-5217); если никто не обработал → `UnhandledKeyDownEventHandler` (:5221; `SetUnhandledKeyDownEventHandler`, SlateApplication.h:1603; делегат `DECLARE_DELEGATE_RetVal_OneParam(FReply, FOnKeyEvent, const FKeyEvent&)`, SlateDelegates.h:251). Фокус пуст → клавиша сразу в unhandled-handler. Игровой ввод (Enhanced Input) — другим путём: FSceneViewport::OnKeyDown → UGameViewportClient::InputKey → PC. Фокус: `SetUserFocus(uint32 UserIndex=0, TSharedPtr<SWidget>, EFocusCause)` (:774) и `SetUserFocusToGameViewport(uint32)` (:740). HUD-виджеты: HitTestInvisible + без фокуса (не блокируют ввод); меню: SetUserFocus на корень. Глобальный unhandled-handler в PIE может ловить и редакторские клавиши — фильтровать по состоянию/ключу.
- FKey: `ToString()` (FString, InputCoreTypes.h:91), `GetDisplayName(bool bLong=true)` (FText, :90); валидность — `IsValid()`; EKeys::None НЕТ.
- UGameInstanceSubsystem автосоздаётся движком (SubsystemCollection.cpp:259 GetDerivedClasses) — без CreateDefaultSubobject; в Initialize() ещё нет World → wiring через FTSTicker (0.25s) + переподписка после RestartLevel.

## РАСКЛАДКА ТРАССЫ (mapping.md раздел 5; UE см) — для level-build
table(0,0,0; верх z=0, пол z=-300) | board(-460,0,0) | book-ramp(-340,0,8.4 rot pitch-8) | book-stack(-248,0,0 и -248,0,16) | pencil×3(-40/48/136, 0, 1.8; rot yaw90) | mug(232,-20,0) | ruler(232,56,0) | eraser(380,0,0) | plank(432,0,0 yaw90) | die(432,0,5.6 + SpinningHazard) | book-finish(488,0,0 и 488,0,16) | finish_flag(488,0,32) | FinishTrigger(464,0,80 size 48×560×200, IsFinish) | checkpoint_flag×3(-140/320/392, 140, 0) | CheckpointTrigger×3(-140/320/392, 0, 100; size 48×560×240; Index 1..3).
PlayerSpawn(-460,0,79). RespawnLift=100.
Респаун: GS хранит точки; FallZ=-150 (решение координатора; риск №8: пол -300, сыр на полу ≈ -230 — порог -150 срабатывает ДО пола, ок).

## ИМПОРТ FBX (инвентарь готов)
- Файлы: `C:\Users\mvdov\CheeseRoll\blender\models_v2\` — 17 FBX (cheese, mouse, board, book, pencil, mug, ruler, eraser, die, plank, table, checkpoint_flag, finish_flag + skin_white, skin_santa_hat, skin_njacket, skin_npants). Габариты верифицированы модельером.
- FBX в МЕТРАХ → импорт с uniform scale ×100 (Interchange — дефолтный импортёр 5.9). Точный способ зада scale через Python ЕЩЁ НЕ НАЙДЕН → первый шаг: probe-скрипт (импорт cheese.fbx дефолтами + mesh.get_bounding_box(); ожидаемо 140×42×140 если автоскейл сработал, иначе 1.4×0.42×1.4).
- Имена ассетов: `/Game/Models/Cheese` (с заглавной!), остальные строчные (mouse, skin_white…). Контракт в CheeseRollTypes.h.
- Статики: get_bounds()/get_bounding_box() — BlueprintPure, доступны в Python.

## ПЛАН (остаток)
1. [ГОТОВО 26.12 ~11:00] Промпт для ChatGPT (UI) → `CheeseRoll\docs\unreal_port\ui_prompt_for_chatgpt.md` (юзер несёт в Astra 6.3; ждём код: UI manager + settings.cpp + skins menu + HUD).
2. [ПАРАЛЛЕЛЬНО, не конфликтует с UI] Probe-импорт cheese.fbx headless (фикс: bbox = `box_min`/`box_max`, НЕ `box_size`) → проверить автоскейл Interchange (ожидаемо 140×42×140 см); если нет — найти способ задать ×100.
3. Импортировать все 17 FBX в /Game/Models (cheese → `Cheese` с заглавной, остальные строчные).
4. Level-build: карта /Game/Maps/CheeseTrack (предпочтительно C++-спавн всего + минимальный .umap), DefaultEngine.ini (GameDefaultMap/EditorStartupMap/GlobalDefaultGameMode=/Script/CheeseRoll.CGGameMode).
5. Когда код от ChatGPT придёт: ревью → интеграция → пересборка CheeseRollEditor (только когда UI-файлы не пишет никто) → коммит. Пикапы скинов (unlock в UnlockedSkins) в C++ ещё НЕТ — добавить координатору.
6. Плейтест PIE: знак руля (риск №5 — инвертировать маппинг, не логику), charge jump, скорости ×2, визуальная проверка мыши/сыра (MouseStandHeight≈71), FallZ.
7. Скриншоты для юзера (рендеры уже есть: C:\Users\mvdov\AppData\Local\Temp\opencode\cheese_shots_v2\ hero.png/scale_check.png/skins.png — показать и УДАЛИТЬ).
8. Финальный отчёт юзеру по-русски; удалить временные PNG; коммиты обоих репо.

## СТИЛЬ РАБОТЫ
- Юзер просит: скриншоты проделанной работы + временные PNG удалять после показа.
- Субагенты: modeler DONE, anim DONE, UI — статус неизвестен после рестарта сервера (файлы появлялись до 10:04).
- Не запускать сборку пока UI-агент пишет файлы (transient errors); но headless-import можно гонять параллельно (использует старые DLL).