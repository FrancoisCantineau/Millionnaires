using UnrealBuildTool;

public class OnboardingShipBridge : ModuleRules
{
	public OnboardingShipBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"Onboarding",
			"ShipWorld",
			"ShipMission"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore"
		});
	}
}
