using UnrealBuildTool;

public class CrewRescueIntercomBridge : ModuleRules
{
	public CrewRescueIntercomBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"CrewRescue",
			"Intercom"
		});
	}
}
