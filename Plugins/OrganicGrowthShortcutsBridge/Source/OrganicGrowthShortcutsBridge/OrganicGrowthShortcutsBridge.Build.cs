using UnrealBuildTool;

public class OrganicGrowthShortcutsBridge : ModuleRules
{
	public OrganicGrowthShortcutsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"OrganicGrowth", // Event.Growth.BreachOpened
			"ShipShortcuts", // UShortcutSubsystem
			"GameplayCore",  // event bus
		});
	}
}
