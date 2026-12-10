using UnrealBuildTool;

public class ShipWorld : ModuleRules
{
	public ShipWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Niagara",
			"SaveFramework",
			"InteractionContracts",  // AShipPowerPanel is interactable
			"GameplayCore",          // ship clock, event bus
			"DeveloperSettings"     // UShipWorldSettings
		});
	}
}
