using UnrealBuildTool;

public class CrewVoicesDispatchBridge : ModuleRules
{
	public CrewVoicesDispatchBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"CrewVoices",
			"Dispatch"
		});
	}
}
