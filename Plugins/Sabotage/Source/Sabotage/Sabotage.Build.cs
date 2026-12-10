using UnrealBuildTool;

public class Sabotage : ModuleRules
{
	public Sabotage(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"GameplayTags",
			"GameplayCore",          // event bus, game clock, game texts
			"InteractionContracts",  // clues, board and suspect cards are interactable
			"SaveFramework"          // ISaveable in a public header
		});
	}
}
