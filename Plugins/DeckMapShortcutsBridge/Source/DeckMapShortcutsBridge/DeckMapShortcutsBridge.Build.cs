using UnrealBuildTool;

public class DeckMapShortcutsBridge : ModuleRules
{
	public DeckMapShortcutsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeckMap",
			"ShipShortcuts"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore"
		});
	}
}
