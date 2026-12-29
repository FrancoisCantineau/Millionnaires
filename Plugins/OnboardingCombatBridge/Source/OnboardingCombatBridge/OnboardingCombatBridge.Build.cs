using UnrealBuildTool;

public class OnboardingCombatBridge : ModuleRules
{
	public OnboardingCombatBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Onboarding"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CombatCore",
			"GameplayTags"
		});
	}
}
