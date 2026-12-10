using UnrealBuildTool;

public class SurvivorsShipWorldBridge : ModuleRules
{
	public SurvivorsShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Survivors",
			"ShipWorld"
		});
	}
}
