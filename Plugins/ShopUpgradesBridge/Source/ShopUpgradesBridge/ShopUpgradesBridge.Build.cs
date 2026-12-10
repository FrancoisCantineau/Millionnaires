using UnrealBuildTool;

public class ShopUpgradesBridge : ModuleRules
{
	public ShopUpgradesBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"InventorySystem",
			"Upgrades",
			"ShopSystem"
		});
	}
}
