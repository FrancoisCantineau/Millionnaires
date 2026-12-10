using UnrealBuildTool;

public class PlanetWeatherDispatchBridge : ModuleRules
{
	public PlanetWeatherDispatchBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"Dispatch",
			"GameplayCore"
		});
	}
}
