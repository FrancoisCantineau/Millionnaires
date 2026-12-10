using UnrealBuildTool;

public class PlayerRecovery : ModuleRules
{
	public PlayerRecovery(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Base plugins only (GameplayCore: ship clock + event bus).
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"DeveloperSettings"
		});
	}
}
