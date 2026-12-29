using UnrealBuildTool;

public class RemoteDrones : ModuleRules
{
	public RemoteDrones(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayCore",    // the noise of its feet
			"RemoteOperation", // operable component, machine interface, abilities
			"SurfaceCrawler"   // wall and ceiling movement, spider legs
		});
	}
}
