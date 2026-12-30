using UnrealBuildTool;

public class ShortcutsDialogueBridge : ModuleRules
{
	public ShortcutsDialogueBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"ShipShortcuts",
			"DialogueSystem"
		});
	}
}
