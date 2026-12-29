using UnrealBuildTool;

public class PlanetWeatherShipWorldBridge : ModuleRules
{
	public PlanetWeatherShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"SaveFramework",
			"ShipWorld"
		});
	}
}
