using UnrealBuildTool;

public class DispatchShipWorldBridge : ModuleRules
{
	public DispatchShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Dispatch",
			"ShipWorld",
			"GameplayCore"
		});
	}
}
