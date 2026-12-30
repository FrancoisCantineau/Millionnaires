using UnrealBuildTool;

public class RepairPointsSaveBridge : ModuleRules
{
	public RepairPointsSaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RepairPoints",
			"SaveFramework"
		});
	}
}
