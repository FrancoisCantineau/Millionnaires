using UnrealBuildTool;

public class DispatchPlayerRecovery : ModuleRules
{
	public DispatchPlayerRecovery(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"GameplayTags",
			"Dispatch",
			"PlayerRecovery",
			"GameplayCore"
		});
	}
}
