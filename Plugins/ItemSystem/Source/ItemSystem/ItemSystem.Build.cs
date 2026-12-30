using UnrealBuildTool;

public class ItemSystem : ModuleRules
{
	public ItemSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge between the inventory (UItemDefinition) and interaction (IInteractionInterface).
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"DeveloperSettings",
				"Engine",
				"GameplayCore",
				"GameplayTags",
				"InteractionContracts",
				"InventorySystem",
			}
		);
	}
}
