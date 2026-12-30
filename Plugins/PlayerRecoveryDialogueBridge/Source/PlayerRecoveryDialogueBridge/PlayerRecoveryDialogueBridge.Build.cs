using UnrealBuildTool;

public class PlayerRecoveryDialogueBridge : ModuleRules
{
	public PlayerRecoveryDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayCore",
			"DialogueSystem",
			"PlayerRecovery"
		});
	}
}
