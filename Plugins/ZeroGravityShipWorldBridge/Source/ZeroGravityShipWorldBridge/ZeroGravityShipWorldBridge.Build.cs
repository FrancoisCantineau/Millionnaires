using UnrealBuildTool;

public class ZeroGravityShipWorldBridge : ModuleRules
{
	public ZeroGravityShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ZeroGravity",
			"ShipWorld",            // UIncidentManager (public header of the bridge subsystem)
			"InteractionContracts", // IInteractionInterface (gravity generator panel)
			"GameplayCore",         // GameText
		});
	}
}
