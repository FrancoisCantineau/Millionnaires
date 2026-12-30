using UnrealBuildTool;

public class BagScreen : ModuleRules
{
	public BagScreen(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Reusable: knows inventories, not what the items do.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"EnhancedInput",
			"GameplayCore",
			"GameplayTags",
			"InputCore",
			"InventorySystem",
			"UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore"
		});
	}
}
