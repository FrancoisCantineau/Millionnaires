using UnrealBuildTool;

public class GameLoopChecks : ModuleRules
{
	public GameLoopChecks(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know all these systems.
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"GameplayCore",
			"SaveFramework",
			"ShipMission",
			"ShipWorld",
			"RepairPoints",
			"MissionCampaign",
			"Dispatch",
			"PlayerRecovery",
			"PlayerRecoveryMissionBridge",
			"MissionShipWorldBridge"
		});
	}
}
