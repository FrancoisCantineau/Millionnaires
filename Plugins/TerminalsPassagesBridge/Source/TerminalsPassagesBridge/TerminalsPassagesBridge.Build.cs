using UnrealBuildTool;

public class TerminalsPassagesBridge : ModuleRules
{
	public TerminalsPassagesBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Terminals",     // command handler (public header)
			"Passages",      // elevators, bulkheads, seals
			"GameplayCore"   // GameText
		});
	}
}
