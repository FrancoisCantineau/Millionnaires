using UnrealBuildTool;

public class RemoteOperationCreatureBridge : ModuleRules
{
	public RemoteOperationCreatureBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"RemoteOperation",
			"CreatureAI"   // UCreatureComponent: what is a creature
		});
	}
}
