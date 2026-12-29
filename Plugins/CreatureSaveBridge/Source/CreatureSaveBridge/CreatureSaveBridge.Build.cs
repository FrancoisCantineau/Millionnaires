using UnrealBuildTool;

public class CreatureSaveBridge : ModuleRules
{
	public CreatureSaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"CreatureAI",
			"CombatCore",
			"GameplayAbilities",
			"GameplayTags",
			"SaveFramework"
		});
	}
}
