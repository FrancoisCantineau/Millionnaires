using UnrealBuildTool;

public class OrganicGrowthDeckMapBridge : ModuleRules
{
	public OrganicGrowthDeckMapBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"OrganicGrowth", // EGrowthStage (public header of the bridge)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"DeckMap",      // UDeckMapSubsystem zone states
			"GameplayCore", // GameText
		});
	}
}
