using UnrealBuildTool;

public class PauseMenuShipWorldBridge : ModuleRules
{
	public PauseMenuShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore",
			"PauseMenu",
			"SaveFramework",
			"ShipWorld"
		});
	}
}
