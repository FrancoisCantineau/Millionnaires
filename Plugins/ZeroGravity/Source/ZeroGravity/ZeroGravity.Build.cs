using UnrealBuildTool;

public class ZeroGravity : ModuleRules
{
	public ZeroGravity(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"EnhancedInput",    // FInputActionValue, ETriggerEvent (input receiver)
			"GameplayCore",     // IInputReceiverInterface, event bus
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"ContextFramework", // pauses while another feature (ladder, duct) owns the input
		});
	}
}
