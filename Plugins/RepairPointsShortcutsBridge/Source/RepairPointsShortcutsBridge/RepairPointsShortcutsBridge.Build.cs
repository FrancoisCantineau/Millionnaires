using UnrealBuildTool;

public class RepairPointsShortcutsBridge : ModuleRules
{
	public RepairPointsShortcutsBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ShipShortcuts"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore"
		});
	}
}
