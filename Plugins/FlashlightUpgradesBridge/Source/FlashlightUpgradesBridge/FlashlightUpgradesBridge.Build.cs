using UnrealBuildTool;

public class FlashlightUpgradesBridge : ModuleRules
{
	public FlashlightUpgradesBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Upgrades",
			"Flashlight"
		});
	}
}
