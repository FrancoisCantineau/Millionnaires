using UnrealBuildTool;

public class AtmosphereZoneBridge : ModuleRules
{
	public AtmosphereZoneBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Atmosphere",
			"ZoneResources"
		});
	}
}
