using UnrealBuildTool;

public class InventoryConsumables : ModuleRules
{
	public InventoryConsumables(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"EnhancedInput",
			"InventorySystem",
			"Consumables",
		});
	}
}
