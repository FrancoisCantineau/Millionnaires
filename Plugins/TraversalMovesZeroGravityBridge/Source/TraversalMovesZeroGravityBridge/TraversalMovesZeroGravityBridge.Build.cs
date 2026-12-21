using UnrealBuildTool;

public class TraversalMovesZeroGravityBridge : ModuleRules
{
	public TraversalMovesZeroGravityBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ZeroGravity",
		});
	}
}
