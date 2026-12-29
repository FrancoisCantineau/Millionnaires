using UnrealBuildTool;

public class StealthCreatureBridge : ModuleRules
{
	public StealthCreatureBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"CreatureAI"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Stealth"
		});
	}
}
