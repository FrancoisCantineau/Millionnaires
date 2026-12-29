using UnrealBuildTool;

public class DispatchMissionBridge : ModuleRules
{
	public DispatchMissionBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"GameplayCore",
			"SaveFramework",
			"Dispatch",
			"ShipMission",
			"ZoneResources"
		});
	}
}
