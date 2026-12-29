using UnrealBuildTool;

public class DeckMapPlayerRecoveryBridge : ModuleRules
{
	public DeckMapPlayerRecoveryBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"DeckMap",
			"PlayerRecovery"
		});
	}
}
