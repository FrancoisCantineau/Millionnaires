using UnrealBuildTool;

public class ShipMission : ModuleRules
{
	public ShipMission(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Feature plugin: depends only on base plugins. Glue with ShipWorld lives in MissionShipWorldBridge.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore"
		});
	}
}
