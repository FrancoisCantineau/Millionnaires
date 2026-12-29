using UnrealBuildTool;

public class RemoteOperationSaveBridge : ModuleRules
{
	public RemoteOperationSaveBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RemoteOperation",
			"SaveFramework"
		});
	}
}
