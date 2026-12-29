using UnrealBuildTool;

public class PlayerRecoveryMissionBridge : ModuleRules
{
	public PlayerRecoveryMissionBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"Engine",
			"GameplayCore",
			"ShipMission",
			"PlayerRecovery"
		});
	}
}
