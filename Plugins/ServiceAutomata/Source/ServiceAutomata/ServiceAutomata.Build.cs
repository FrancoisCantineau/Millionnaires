using UnrealBuildTool;

public class ServiceAutomata : ModuleRules
{
	public ServiceAutomata(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"AIModule",              // AAIController (moving), hearing noise
			"GameplayCore",          // event bus, game texts
			"InteractionContracts",  // automata, dispensers and buttons are interactable
			"InventorySystem",       // give / transfer items
			"Consumables",           // serve a drink applied on the spot
			"SaveFramework"          // uses left, malfunctions, cleaned messes (ISaveable in a public header)
		});
	}
}
