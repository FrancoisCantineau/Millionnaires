using UnrealBuildTool;

public class CreatureIntercomBridge : ModuleRules
{
	public CreatureIntercomBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"CreatureAI",
			"Intercom"
		});
	}
}
