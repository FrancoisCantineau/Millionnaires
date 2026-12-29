using UnrealBuildTool;

public class WeaponSystem : ModuleRules
{
	public WeaponSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"GameplayTags",
			"GameplayTasks",
			"GameplayAbilities",
			"Niagara",
			"UMG",
			"SlateCore",
			"Slate",
			"EnhancedInput",
			"CombatCore",
			"GameplayCore", // event bus, inputs, game texts
			"InteractionContracts" // dropped weapons are picked up by interacting
		});

		// UAISense_Hearing: attacks are heard by the AI (engine module, no game plugin).
		PrivateDependencyModuleNames.AddRange(new string[] { "AIModule" });
	}
}
