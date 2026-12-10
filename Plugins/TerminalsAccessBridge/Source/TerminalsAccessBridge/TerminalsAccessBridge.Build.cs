using UnrealBuildTool;

public class TerminalsAccessBridge : ModuleRules
{
	public TerminalsAccessBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Terminals",        // handler and credential provider (public header)
			"AccessControl",    // UAccessLockComponent, UAccessSubsystem, key fragment
			"InventorySystem",  // the user's inventories
			"GameplayCore"      // GameText
		});
	}
}
