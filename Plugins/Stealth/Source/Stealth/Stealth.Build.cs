using UnrealBuildTool;

public class Stealth : ModuleRules
{
	public Stealth(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Reusable: only the base plugins, no AI.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"EnhancedInput",         // input events of the receiver interface
			"GameplayCore",          // noises, event bus, input and action gate contracts, texts
			"InteractionContracts",  // hiding spots and things to pick up
			"SaveFramework"          // what the player carries, what lies around
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"LightSense"             // light on the player
		});
	}
}
