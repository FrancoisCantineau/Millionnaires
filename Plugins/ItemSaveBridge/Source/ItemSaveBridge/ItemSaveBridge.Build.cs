using UnrealBuildTool;

public class ItemSaveBridge : ModuleRules
{
	public ItemSaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ItemSystem",
			"InventorySystem",
			"SaveFramework"
		});
	}
}
