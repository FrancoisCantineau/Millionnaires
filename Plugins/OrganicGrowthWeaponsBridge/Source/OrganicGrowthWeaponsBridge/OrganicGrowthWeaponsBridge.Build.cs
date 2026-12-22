using UnrealBuildTool;

public class OrganicGrowthWeaponsBridge : ModuleRules
{
	public OrganicGrowthWeaponsBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"OrganicGrowth", // UOrganicGrowthLibrary::ApplyGrowthDamage
			"WeaponSystem",  // Event.Weapon.Hit, Damage.Kind.*, UWeaponDurabilityComponent
			"GameplayCore",  // event bus
		});
	}
}
