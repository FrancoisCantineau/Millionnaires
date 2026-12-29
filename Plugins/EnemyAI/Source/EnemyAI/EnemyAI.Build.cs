using UnrealBuildTool;

public class EnemyAI : ModuleRules
{
	public EnemyAI(ReadOnlyTargetRules Target) : base(Target)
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
			"GameplayAbilities",
			"CombatCore",
			"GameplayCore"            // noises (Noise/GameplayNoiseSubsystem)
		});
	}
}
