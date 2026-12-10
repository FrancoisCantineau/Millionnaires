using UnrealBuildTool;

public class CrewRescue : ModuleRules
{
	public CrewRescue(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",          // event bus (recruited, distress, key placement)
			"InventorySystem",       // requirements: items the crewmate asks for
			"InteractionContracts",  // talk / recruit, locked rooms
			"SaveFramework"          // recruited crew and site assignment (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"               // walking back to the control room / following the player
		});
	}
}
