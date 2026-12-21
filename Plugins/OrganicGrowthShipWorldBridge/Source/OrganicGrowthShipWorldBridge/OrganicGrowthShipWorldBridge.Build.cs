using UnrealBuildTool;

public class OrganicGrowthShipWorldBridge : ModuleRules
{
	public OrganicGrowthShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"OrganicGrowth",
			"ShipWorld",     // UIncidentManager, FShipIncident (public header of the bridge)
			"GameplayCore",  // game clock
		});
	}
}
