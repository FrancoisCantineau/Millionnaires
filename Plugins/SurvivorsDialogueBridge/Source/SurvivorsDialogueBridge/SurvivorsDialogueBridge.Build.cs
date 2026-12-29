using UnrealBuildTool;

public class SurvivorsDialogueBridge : ModuleRules
{
	public SurvivorsDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DialogueSystem",
			"Survivors"
		});
	}
}
