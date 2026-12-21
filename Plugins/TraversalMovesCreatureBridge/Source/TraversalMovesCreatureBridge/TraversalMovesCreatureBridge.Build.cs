using UnrealBuildTool;

public class TraversalMovesCreatureBridge : ModuleRules
{
	public TraversalMovesCreatureBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"AIModule",      // AAIController (behaviour helpers)
			"TraversalMoves",
			"CreatureAI",
		});
	}
}
