using UnrealBuildTool;

public class PauseMenuCameraFeelBridge : ModuleRules
{
	public PauseMenuCameraFeelBridge(ReadOnlyTargetRules Target) : base(Target)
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
			"CameraFeel",
			"GameplayCore",
			"PauseMenu"
		});
	}
}
