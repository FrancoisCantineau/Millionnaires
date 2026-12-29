using UnrealBuildTool;

public class PauseMenuPlayerHUDBridge : ModuleRules
{
	public PauseMenuPlayerHUDBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"GameplayCore",
			"InputCore",
			"PauseMenu",
			"PlayerHUD"
		});
	}
}
