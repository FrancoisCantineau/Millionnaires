using UnrealBuildTool;

public class CreatureNestsLightSenseBridge : ModuleRules
{
	public CreatureNestsLightSenseBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"CreatureNests",
			"LightSense"
		});
	}
}
