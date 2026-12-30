using UnrealBuildTool;

public class TraversalMovesShortcutsBridge : ModuleRules
{
	public TraversalMovesShortcutsBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ShipShortcuts"
		});
	}
}
