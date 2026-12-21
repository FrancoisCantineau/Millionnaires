using UnrealBuildTool;

public class DeckMapMetroBridge : ModuleRules
{
	public DeckMapMetroBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",
			"DeckMap",
			"Metro"
		});
	}
}
