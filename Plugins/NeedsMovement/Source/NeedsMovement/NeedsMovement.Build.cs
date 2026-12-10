using UnrealBuildTool;

public class NeedsMovement : ModuleRules
{
	public NeedsMovement(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"NeedsSystem",
			"MovementSpeedSystem"
		});
	}
}
