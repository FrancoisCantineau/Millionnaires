using UnrealBuildTool;

public class Millionnaires : ModuleRules
{
	public Millionnaires(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"UMG",

			// Gameplay
			"GameplayTags",
			"GameplayAbilities",
			"GameplayTasks",

			// Animation (optional components of ABaseCharacter)
			"MotionWarping",
			"ContextualAnimation",

			// Contracts and base plugins only. Feature plugins (inventory, interaction, traversal,
			// day/night...) are components added to the player in Blueprint, so the game module does
			// not need them and each can be disabled on its own.
			"GameplayCore",
			"ContextFramework",
			"InteractionContracts",
			"CharacterContracts",
			"Consumables",   // HealthEffect, BatteryEffect (game glue)
			"Flashlight",    // BatteryEffect
			"InputChallenge",
			"InputGlyphCore",
			"CombatCore",
			"WeaponSystem",
			"EnemyAI",
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Slate",
			"SlateCore",
		});

		// Headers at the module root (MillionnairesCharacter.h...) are included from Public/.
		PublicIncludePaths.Add("Millionnaires");
	}
}
