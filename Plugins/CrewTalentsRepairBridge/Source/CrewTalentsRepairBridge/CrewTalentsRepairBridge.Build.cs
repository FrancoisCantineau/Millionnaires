using UnrealBuildTool;

public class CrewTalentsRepairBridge : ModuleRules
{
	public CrewTalentsRepairBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CrewTalents",
			"RepairPoints"
		});
	}
}
