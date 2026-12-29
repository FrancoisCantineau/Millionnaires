using UnrealBuildTool;

public class RepairPointsMissionBridge : ModuleRules
{
	public RepairPointsMissionBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ShipMission"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore"
		});
	}
}
