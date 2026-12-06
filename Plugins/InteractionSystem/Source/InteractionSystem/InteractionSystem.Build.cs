using UnrealBuildTool;

public class InteractionSystem : ModuleRules
{
	public InteractionSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"UMG",
				"GameplayTags",
				"EnhancedInput",
				// IInputReceiverInterface (input forwarded by the pawn) and IActionGateInterface
				// (blocked actions) - shared contracts, no dependency on ContextFramework.
				"GameplayCore",
				"InteractionContracts",
				// No dependency on items or inventory: picking up goes through IInteractionInterface
				// (implemented by AItemActor in ItemSystem), so interaction works in a game without inventory.
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"InputCore",
				"Slate",
				"SlateCore",
			}
		);
	}
}
