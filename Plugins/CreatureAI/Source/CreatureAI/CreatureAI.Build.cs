using UnrealBuildTool;

public class CreatureAI : ModuleRules
{
	public CreatureAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"AIModule",
			"GameplayTasks",
			"NavigationSystem",
			"GameplayTags",
			"DeveloperSettings",
			"EnemyAI",
			"LightSense",
			"GameplayCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayAbilities",
			"CombatCore"
		});
	}
}
