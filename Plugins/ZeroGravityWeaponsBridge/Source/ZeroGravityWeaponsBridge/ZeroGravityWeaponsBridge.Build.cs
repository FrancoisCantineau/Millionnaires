using UnrealBuildTool;

public class ZeroGravityWeaponsBridge : ModuleRules
{
	public ZeroGravityWeaponsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ZeroGravity",
			"WeaponSystem",
		});
	}
}
