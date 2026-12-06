// Copyright Epic Games, Inc. All Rights Reserved.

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
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"Niagara",

			// Gameplay
			"GameplayTags",
			"GameplayAbilities",
			"GameplayTasks",

			// Contracts and base plugins only. Feature plugins (inventory, interaction, traversal,
			// day/night...) are components added to the player in Blueprint, so the game module does
			// not need them and each can be disabled on its own.
			"InteractionContracts",
			"CharacterContracts",
			"Consumables",   // HealthEffect, BatteryEffect (game glue)
			"Flashlight",    // BatteryEffect
			
			//Animtation
			"MotionWarping",    
			"ContextualAnimation", 
			
			//Inputs
			"InputChallenge",
			"InputGlyphCore",
			
			"ContextFramework",
			"GameplayCore",
			"CombatCore",
			"WeaponSystem",
			"EnemyAI",
			

		});
		
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
		}

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Millionnaires",
			"Millionnaires/Variant_Horror",
			"Millionnaires/Variant_Horror/UI",
			"Millionnaires/Variant_Shooter",
			"Millionnaires/Variant_Shooter/AI",
			"Millionnaires/Variant_Shooter/UI",
			"Millionnaires/Variant_Shooter/Weapons",
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
