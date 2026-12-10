using UnrealBuildTool;

public class AccessControl : ModuleRules
{
	public AccessControl(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",          // event bus
			"InventorySystem",       // key items (UItemFragment)
			"InteractionContracts",  // the lock is interactable, the owner is lockable
			"SaveFramework"          // unlocked locks and learned codes (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"               // forcing a lock is heard by the AI
		});
	}
}
