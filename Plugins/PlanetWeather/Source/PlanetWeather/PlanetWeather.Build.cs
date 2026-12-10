using UnrealBuildTool;

public class PlanetWeather : ModuleRules
{
	public PlanetWeather(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",   // event bus, game clock, game texts
			"SaveFramework"   // ISaveable in a public header
		});
	}
}
