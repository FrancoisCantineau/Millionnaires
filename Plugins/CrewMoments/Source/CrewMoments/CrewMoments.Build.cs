using UnrealBuildTool;

public class CrewMoments : ModuleRules
{
	public CrewMoments(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",          // event bus, game clock, game texts
			"InteractionContracts",  // moment spots are interactable
			"InventorySystem",       // records and keepsakes are items (fragments)
			"SaveFramework"          // seen scenes, knowledge, cooldowns, records (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AssetRegistry"          // conversation sets are discovered, no list to fill
		});
	}
}
