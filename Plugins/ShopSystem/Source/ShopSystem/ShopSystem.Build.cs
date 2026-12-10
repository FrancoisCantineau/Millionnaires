using UnrealBuildTool;

public class ShopSystem : ModuleRules
{
	public ShopSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",          // event bus (purchases, power)
			"InventorySystem",       // items, currency fragment
			"InteractionContracts",  // slots and hatch are interactable components
			"SaveFramework"          // stock saved (ISaveable in a public header)
		});
	}
}
