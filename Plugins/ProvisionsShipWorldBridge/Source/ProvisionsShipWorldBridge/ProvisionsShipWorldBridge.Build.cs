using UnrealBuildTool;

public class ProvisionsShipWorldBridge : ModuleRules
{
	public ProvisionsShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Provisions",
			"ShipWorld"
		});
	}
}
