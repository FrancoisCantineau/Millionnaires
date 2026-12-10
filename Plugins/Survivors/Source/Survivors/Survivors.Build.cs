using UnrealBuildTool;

public class Survivors : ModuleRules
{
	public Survivors(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",          // event bus (FEventContext in a public header), game texts
			"InteractionContracts",  // intercom and survivor are interactable, hideout doors are lockable
			"InventorySystem",       // deals: items asked and given
			"SaveFramework"          // ISaveable in a public header
		});
	}
}
