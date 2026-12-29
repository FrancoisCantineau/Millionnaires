using UnrealBuildTool;

public class DispatchWeaponsBridge : ModuleRules
{
	public DispatchWeaponsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Dispatch",
			"DispatchInventoryBridge",
			"InventoryWeapons",
			"InventorySystem",
			"WeaponSystem",
			"InteractionContracts",
			"GameplayCore"
		});
	}
}
