using UnrealBuildTool;

public class PassagesCreatureBridge : ModuleRules
{
	public PassagesCreatureBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"AIModule",
			"GameplayTags",
			"Passages",
			"CreatureAI"
		});
	}
}
