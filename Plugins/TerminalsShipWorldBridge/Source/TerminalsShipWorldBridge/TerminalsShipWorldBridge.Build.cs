using UnrealBuildTool;

public class TerminalsShipWorldBridge : ModuleRules
{
	public TerminalsShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"Terminals",     // command handlers (public header of the handlers)
			"ShipWorld",     // UIncidentManager, AShipDoor
			"GameplayCore"   // GameText
		});
	}
}
