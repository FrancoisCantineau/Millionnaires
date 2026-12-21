using UnrealBuildTool;

public class MetroCreatureBridge : ModuleRules
{
	public MetroCreatureBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"CreatureAI",
			"Metro"
		});
	}
}
