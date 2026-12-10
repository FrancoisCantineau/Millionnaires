using UnrealBuildTool;

public class Upgrades : ModuleRules
{
	public Upgrades(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"UMG",                   // workbench screen (UUserWidget in a public header)
			"GameplayCore",          // event bus (Event.Upgrade.*, Event.Knowledge.Learned)
			"InventorySystem",       // materials are items, costs are paid from inventories
			"InteractionContracts",  // the workbench is interactable
			"SaveFramework"          // UUpgradeSubsystem is a global saveable (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"InputCore",             // EKeys (Escape closes the built-in screen)
			"AssetRegistry"          // auto-discovery of upgrade and recipe assets
		});
	}
}
