using UnrealBuildTool;

public class BagScreenConsumablesBridge : ModuleRules
{
	public BagScreenConsumablesBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"BagScreen",
			"Consumables",
			"GameplayCore",
			"GameplayTags",
			"InventoryConsumables",
			"InventorySystem"
		});
	}
}
