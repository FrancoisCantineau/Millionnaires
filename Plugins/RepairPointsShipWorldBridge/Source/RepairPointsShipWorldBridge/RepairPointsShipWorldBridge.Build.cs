using UnrealBuildTool;

public class RepairPointsShipWorldBridge : ModuleRules
{
	public RepairPointsShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"RepairPoints",
			"ShipWorld"
		});

		// Private/Tests only.
		PrivateDependencyModuleNames.Add("GameplayCore");
	}
}
