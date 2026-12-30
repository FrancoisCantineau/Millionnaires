using UnrealBuildTool;

public class CreatureNestsCombatBridge : ModuleRules
{
	public CreatureNestsCombatBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Bridge plugin: the only place allowed to know both sides.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",   // event bus (weapon hits)
			"GameplayAbilities",   // damage spec (SetByCaller)
			"CreatureNests",
			"CombatCore"   // UDamageStatic::OnDamageApplied
		});
	}
}
