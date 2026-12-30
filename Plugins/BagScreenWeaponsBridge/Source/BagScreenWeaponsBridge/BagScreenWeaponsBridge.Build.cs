using UnrealBuildTool;

public class BagScreenWeaponsBridge : ModuleRules
{
	public BagScreenWeaponsBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"GameplayCore",
			"InventorySystem",
			"InventoryWeapons",
			"WeaponSystem"
		});
	}
}
