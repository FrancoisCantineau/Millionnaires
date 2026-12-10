using UnrealBuildTool;

public class TerminalsZeroGravityBridge : ModuleRules
{
	public TerminalsZeroGravityBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ZeroGravity",   // area states
			"GameplayCore"   // GameText
		});
	}
}
