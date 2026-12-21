using UnrealBuildTool;

public class TraversalMovesCombatBridge : ModuleRules
{
	public TraversalMovesCombatBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"TraversalMoves",
			"CombatCore",   // UHealthLibrary
			"GameplayCore", // event bus
		});
	}
}
