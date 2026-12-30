using UnrealBuildTool;

public class CrewRelayChoice : ModuleRules
{
	public CrewRelayChoice(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Reusable: a screen for the crew relay, whatever the crew is.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PlayerRecovery",
			"SlateCore",
			"UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore",
			"InputCore",
			"Slate"
		});
	}
}
