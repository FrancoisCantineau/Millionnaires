using UnrealBuildTool;

public class SabotageShipWorldBridge : ModuleRules
{
	public SabotageShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"GameplayTags",
			"GameplayCore",   // event bus, game texts
			"SaveFramework",  // ISaveable in a public header
			"Sabotage",
			"ShipWorld"
		});
	}
}
