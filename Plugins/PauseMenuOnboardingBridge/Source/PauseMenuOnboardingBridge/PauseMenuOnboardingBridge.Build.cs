using UnrealBuildTool;

public class PauseMenuOnboardingBridge : ModuleRules
{
	public PauseMenuOnboardingBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"PauseMenu",
			"Onboarding",
			"GameplayCore",
			"InputCore"
		});
	}
}
