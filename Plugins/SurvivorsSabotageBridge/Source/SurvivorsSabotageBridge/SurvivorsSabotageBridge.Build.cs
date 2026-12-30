using UnrealBuildTool;

public class SurvivorsSabotageBridge : ModuleRules
{
	public SurvivorsSabotageBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",  // event bus, game texts
			"SaveFramework",
			"Survivors",
			"Sabotage"
		});
	}
}
