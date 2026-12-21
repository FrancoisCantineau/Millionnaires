using UnrealBuildTool;

public class Metro : ModuleRules
{
	public Metro(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Reusable: only the project's base plugins (event bus, saves, interaction contract).
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"GameplayTags",
			"GameplayCore",          // event bus, game texts, game clock (breakdowns per game hour)
			"InteractionContracts",  // station consoles and repair hatches are interactable (public header)
			"SaveFramework"          // ISaveable in a public header
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"               // emergency braking and repairs are heard by the AI (AISense_Hearing)
		});
	}
}
