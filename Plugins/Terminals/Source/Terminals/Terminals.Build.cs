using UnrealBuildTool;

public class Terminals : ModuleRules
{
	public Terminals(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Base plugins only: the systems a terminal drives (power, doors, gravity...) come in
		// through bridge plugins that register command handlers in UTerminalSubsystem.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"UMG",                   // UTerminalView / UTerminalScreenWidget (public headers)
			"Slate",
			"SlateCore",
			"GameplayCore",          // event bus, game texts
			"InteractionContracts",  // the terminal is interactable, ILockableInterface for the built-in lock commands
			"SaveFramework",         // unlocked folders, read files, knowledge (ISaveable in a public header)
			"ContextFramework"       // context pushed while in use (UContextDataAsset properties in public headers)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InputCore",             // keys
			"AIModule"               // an alarm after too many wrong passwords is heard by the AI
		});
	}
}
