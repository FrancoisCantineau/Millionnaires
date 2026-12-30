using UnrealBuildTool;

public class PauseMenuDialogueBridge : ModuleRules
{
	public PauseMenuDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"DialogueSystem",
			"GameplayCore",
			"PauseMenu"
		});
	}
}
