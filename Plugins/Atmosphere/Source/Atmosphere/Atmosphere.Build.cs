using UnrealBuildTool;

public class Atmosphere : ModuleRules
{
	public Atmosphere(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",  // UAtmosphereSettings (Project Settings > Game > Atmosphere)
			"GameplayCore"        // event bus: threats, incidents, scares
		});
	}
}
