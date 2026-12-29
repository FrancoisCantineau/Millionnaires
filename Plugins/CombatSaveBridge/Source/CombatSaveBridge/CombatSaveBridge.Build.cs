using UnrealBuildTool;

public class CombatSaveBridge : ModuleRules
{
	public CombatSaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"CombatCore",
			"GameplayAbilities",
			"SaveFramework"
		});
	}
}
