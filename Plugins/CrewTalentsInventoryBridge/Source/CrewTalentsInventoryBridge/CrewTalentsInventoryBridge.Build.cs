using UnrealBuildTool;

public class CrewTalentsInventoryBridge : ModuleRules
{
	public CrewTalentsInventoryBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"InventorySystem"
		});
	}
}
