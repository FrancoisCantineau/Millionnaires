using UnrealBuildTool;

public class TerminalsPlanetWeatherBridge : ModuleRules
{
	public TerminalsPlanetWeatherBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Terminals",
			"PlanetWeather"
		});
	}
}
