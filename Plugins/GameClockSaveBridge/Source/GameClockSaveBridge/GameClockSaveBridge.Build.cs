using UnrealBuildTool;

public class GameClockSaveBridge : ModuleRules
{
	public GameClockSaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayCore",
			"SaveFramework"
		});
	}
}
