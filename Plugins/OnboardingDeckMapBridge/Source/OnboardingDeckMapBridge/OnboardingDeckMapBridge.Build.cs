using UnrealBuildTool;

public class OnboardingDeckMapBridge : ModuleRules
{
	public OnboardingDeckMapBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"Onboarding",
			"DeckMap"
		});
	}
}
