using UnrealBuildTool;

public class RemoteOperationShipWorldBridge : ModuleRules
{
	public RemoteOperationShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"RemoteOperation", // ports and relays (SetPowered)
			"ShipWorld"        // UIncidentManager
		});
	}
}
