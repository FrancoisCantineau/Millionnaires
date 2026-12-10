using UnrealBuildTool;

public class ZeroGravityCreatureBridge : ModuleRules
{
	public ZeroGravityCreatureBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ZeroGravity",
			"CreatureAI",
			"GameplayCore",  // event bus
		});
	}
}
