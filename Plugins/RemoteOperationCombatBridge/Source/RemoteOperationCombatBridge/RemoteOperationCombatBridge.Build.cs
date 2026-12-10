using UnrealBuildTool;

public class RemoteOperationCombatBridge : ModuleRules
{
	public RemoteOperationCombatBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayAbilities", // health attribute change delegate
			"RemoteOperation",
			"CombatCore",        // UBaseAttributeSet (health)
			"GameplayCore"       // event bus
		});
	}
}
