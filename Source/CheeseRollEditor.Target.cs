using UnrealBuildTool;

public class CheeseRollEditorTarget : TargetRules
{
	public CheeseRollEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CheeseRoll");
	}
}
