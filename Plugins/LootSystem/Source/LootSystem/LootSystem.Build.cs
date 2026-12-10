using UnrealBuildTool;

public class LootSystem : ModuleRules
{
	public LootSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",          // event bus (Event.Loot.*)
			"InventorySystem",       // items and the container's inventory
			"InteractionContracts",  // containers are interactable and lockable
			"SaveFramework"          // ULootSubsystem is a global saveable (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"               // UAISense_Hearing::ReportNoiseEvent when searching
		});
	}
}
