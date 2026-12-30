using UnrealBuildTool;

public class CreatureNestsShipWorldBridge : ModuleRules
{
	public CreatureNestsShipWorldBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"CreatureNests",
			"ShipWorld",   // incident manager
			"GameplayCore"   // game clock
		});
	}
}
