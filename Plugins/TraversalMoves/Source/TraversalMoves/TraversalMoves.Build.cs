using UnrealBuildTool;

public class TraversalMoves : ModuleRules
{
	public TraversalMoves(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"EnhancedInput", // FInputActionValue, ETriggerEvent (input receiver)
			"GameplayCore",  // IInputReceiverInterface, IActionGateInterface, event bus
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule",      // UAISense_Hearing: creatures hear the moves
		});
	}
}
