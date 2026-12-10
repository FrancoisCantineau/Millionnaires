using UnrealBuildTool;

public class PlanetWeatherAtmosphereBridge : ModuleRules
{
	public PlanetWeatherAtmosphereBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"PlanetWeather",
			"Atmosphere"
		});
	}
}
