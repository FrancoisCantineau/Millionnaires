using UnrealBuildTool;

public class PlayerRecoverySaveBridge : ModuleRules
{
	public PlayerRecoverySaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PlayerRecovery",
			"SaveFramework"
		});
	}
}
