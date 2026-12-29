using UnrealBuildTool;

public class TerminalsHydroponicsBridge : ModuleRules
{
	public TerminalsHydroponicsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Terminals",
			"Hydroponics"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"GameplayCore"
		});
	}
}
