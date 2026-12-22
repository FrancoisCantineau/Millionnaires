using UnrealBuildTool;

public class ApexCreatureAIBridge : ModuleRules
{
	public ApexCreatureAIBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ApexCreature",
			"GameplayAbilities",
			"CombatCore",
			"CreatureAI",
			"LightSense",
			"GameplayCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule",
			"NavigationSystem"
		});
	}
}
