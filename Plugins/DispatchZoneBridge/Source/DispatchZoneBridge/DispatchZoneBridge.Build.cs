using UnrealBuildTool;

public class DispatchZoneBridge : ModuleRules
{
	public DispatchZoneBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",	// GameText
			"Dispatch",
			"ZoneResources"
		});
	}
}
