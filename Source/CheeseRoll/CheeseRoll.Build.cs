using UnrealBuildTool;

public class CheeseRoll : ModuleRules
{
	public CheeseRoll(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput", "Slate", "SlateCore", "ApplicationCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
