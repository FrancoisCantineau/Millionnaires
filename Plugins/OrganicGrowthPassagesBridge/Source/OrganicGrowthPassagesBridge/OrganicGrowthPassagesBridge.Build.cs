using UnrealBuildTool;

public class OrganicGrowthPassagesBridge : ModuleRules
{
	public OrganicGrowthPassagesBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"OrganicGrowth", // EGrowthStage (public header of the bridge)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Passages",      // UPassageSubsystem (seals, opening)
			"GameplayCore",  // event bus
		});
	}
}
