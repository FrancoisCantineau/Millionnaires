using UnrealBuildTool;

public class ServiceZoneBridge : ModuleRules
{
	public ServiceZoneBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ServiceAutomata",
			"ZoneResources"
		});
	}
}
