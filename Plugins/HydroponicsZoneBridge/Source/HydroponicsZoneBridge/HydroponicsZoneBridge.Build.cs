using UnrealBuildTool;

public class HydroponicsZoneBridge : ModuleRules
{
	public HydroponicsZoneBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Hydroponics",
			"ZoneResources"
		});
	}
}
