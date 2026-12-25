using UnrealBuildTool;

public class CheeseRollEditor : ModuleRules
{
	public CheeseRollEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject" });

		PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd" });
	}
}
