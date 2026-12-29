using UnrealBuildTool;

public class CrewMomentsDialogueBridge : ModuleRules
{
	public CrewMomentsDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DialogueSystem",
			"CrewMoments"
		});
	}
}
