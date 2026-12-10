using UnrealBuildTool;

public class InventoryWeapons : ModuleRules
{
	public InventoryWeapons(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"InventorySystem",
			"WeaponSystem"
		});
	}
}
