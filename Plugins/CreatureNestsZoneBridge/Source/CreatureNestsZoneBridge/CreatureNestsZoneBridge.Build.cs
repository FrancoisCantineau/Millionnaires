using UnrealBuildTool;

public class CreatureNestsZoneBridge : ModuleRules
{
	public CreatureNestsZoneBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ZoneResources",
			"GameplayCore"   // game clock
		});
	}
}
