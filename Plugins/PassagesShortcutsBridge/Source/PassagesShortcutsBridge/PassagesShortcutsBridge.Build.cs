using UnrealBuildTool;

public class PassagesShortcutsBridge : ModuleRules
{
	public PassagesShortcutsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"SaveFramework",
			"Passages",
			"ShipShortcuts"
		});
	}
}
