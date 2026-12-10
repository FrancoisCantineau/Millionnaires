using UnrealBuildTool;

public class PlanetWeatherDeckMapBridge : ModuleRules
{
	public PlanetWeatherDeckMapBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"PlanetWeather",
			"DeckMap"
		});
	}
}
