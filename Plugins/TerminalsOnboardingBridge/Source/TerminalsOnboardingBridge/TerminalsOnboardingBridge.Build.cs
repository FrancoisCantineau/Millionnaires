using UnrealBuildTool;

public class TerminalsOnboardingBridge : ModuleRules
{
	public TerminalsOnboardingBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Terminals"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Onboarding",
			"GameplayCore"
		});
	}
}
