using UnrealBuildTool;

public class HydroponicsInventoryBridge : ModuleRules
{
	public HydroponicsInventoryBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"Hydroponics",
			"InventorySystem"
		});
	}
}
