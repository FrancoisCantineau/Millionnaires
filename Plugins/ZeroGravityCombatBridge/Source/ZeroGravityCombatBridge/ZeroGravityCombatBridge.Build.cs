using UnrealBuildTool;

public class ZeroGravityCombatBridge : ModuleRules
{
	public ZeroGravityCombatBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ZeroGravity",
			"CombatCore",   // UHealthLibrary
			"GameplayCore", // event bus
		});
	}
}
