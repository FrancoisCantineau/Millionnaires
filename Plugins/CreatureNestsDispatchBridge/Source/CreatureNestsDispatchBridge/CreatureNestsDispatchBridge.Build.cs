using UnrealBuildTool;

public class CreatureNestsDispatchBridge : ModuleRules
{
	public CreatureNestsDispatchBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"Dispatch",
			"GameplayCore"   // game texts
		});
	}
}
