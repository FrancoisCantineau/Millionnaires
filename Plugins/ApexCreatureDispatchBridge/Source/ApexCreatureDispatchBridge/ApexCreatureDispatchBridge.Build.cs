using UnrealBuildTool;

public class ApexCreatureDispatchBridge : ModuleRules
{
	public ApexCreatureDispatchBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"ApexCreature",
			"Dispatch",
			"GameplayCore"
		});
	}
}
