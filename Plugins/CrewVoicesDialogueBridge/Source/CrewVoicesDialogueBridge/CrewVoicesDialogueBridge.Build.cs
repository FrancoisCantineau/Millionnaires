using UnrealBuildTool;

public class CrewVoicesDialogueBridge : ModuleRules
{
	public CrewVoicesDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"CrewVoices",
			"DialogueSystem"
		});
	}
}
