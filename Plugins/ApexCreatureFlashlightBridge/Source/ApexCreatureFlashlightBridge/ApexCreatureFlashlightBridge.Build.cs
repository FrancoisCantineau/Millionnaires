using UnrealBuildTool;

public class ApexCreatureFlashlightBridge : ModuleRules
{
	public ApexCreatureFlashlightBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"Flashlight",
			"GameplayCore"
		});
	}
}
