using UnrealBuildTool;

public class StealthDialogueBridge : ModuleRules
{
	public StealthDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"DialogueSystem",
			"GameplayCore",
			"GameplayTags",
			"Stealth"
		});
	}
}
