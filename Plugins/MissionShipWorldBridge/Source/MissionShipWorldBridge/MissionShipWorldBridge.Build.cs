using UnrealBuildTool;

public class MissionShipWorldBridge : ModuleRules
{
	public MissionShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ShipMission",
			"SaveFramework",
			"ShipWorld",
			"DeveloperSettings"
		});

		// Private/Tests only.
		PrivateDependencyModuleNames.Add("GameplayCore");
	}
}
