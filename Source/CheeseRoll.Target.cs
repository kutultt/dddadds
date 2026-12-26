using UnrealBuildTool;

public class CheeseRollTarget : TargetRules
{
	public CheeseRollTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CheeseRoll");
		// См. CheeseRollEditor.Target.cs: unity склеивает CheeseMouse.cpp + CheeseRiderPawn.cpp → C2084.
		DisableUnityBuildForModules = new string[] { "CheeseRoll" };
	}
}
