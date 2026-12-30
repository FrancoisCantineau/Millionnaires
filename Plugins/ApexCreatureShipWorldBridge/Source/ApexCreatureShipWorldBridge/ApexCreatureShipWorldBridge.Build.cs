using UnrealBuildTool;

public class ApexCreatureShipWorldBridge : ModuleRules
{
	public ApexCreatureShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ApexCreature",
			"SaveFramework",
			"ShipWorld"
		});
	}
}
