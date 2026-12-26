using UnrealBuildTool;

public class CheeseRollEditorTarget : TargetRules
{
	public CheeseRollEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CheeseRoll");
		// Unity-объединение .cpp склеивает CheeseMouse.cpp и CheeseRiderPawn.cpp в один TU →
		// две одинаковые anonymous-namespace LoadModelMesh = C2084. Файлы заморожены, поэтому
		// отключаем unity для модуля (ModuleRules.bUseUnity → Target.DisableUnityBuildForModules).
		DisableUnityBuildForModules = new string[] { "CheeseRoll" };
	}
}
