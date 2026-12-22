using UnrealBuildTool;

public class ApexCreatureNestsBridge : ModuleRules
{
	public ApexCreatureNestsBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"CreatureNests",
			"GameplayCore"
		});
	}
}
