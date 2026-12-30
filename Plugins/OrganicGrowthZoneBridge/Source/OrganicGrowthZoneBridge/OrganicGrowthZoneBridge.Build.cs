using UnrealBuildTool;

public class OrganicGrowthZoneBridge : ModuleRules
{
	public OrganicGrowthZoneBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ZoneResources", // UZoneResourceSubsystem (stocks, danger)
		});
	}
}
