using UnrealBuildTool;

public class MissionCampaign : ModuleRules
{
	public MissionCampaign(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"ShipMission",
			"GameplayCore",
			"SaveFramework"
		});
	}
}
