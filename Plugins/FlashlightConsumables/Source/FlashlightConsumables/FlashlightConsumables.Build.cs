using UnrealBuildTool;

public class FlashlightConsumables : ModuleRules
{
	public FlashlightConsumables(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Consumables",
			"Flashlight"
		});
	}
}
