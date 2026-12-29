using UnrealBuildTool;

public class ShipShortcuts : ModuleRules
{
	public ShipShortcuts(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"SaveFramework",
			"GameplayCore",          // Event.Shortcut.* on the event bus, game texts
			"InteractionContracts"   // what the player aims at, lockable doors
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"               // noises heard by the creatures
		});
	}
}
