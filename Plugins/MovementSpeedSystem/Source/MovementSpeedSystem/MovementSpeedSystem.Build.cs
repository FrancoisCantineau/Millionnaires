using UnrealBuildTool;

public class MovementSpeedSystem : ModuleRules
{
	public MovementSpeedSystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"AIModule",
			"EnhancedInput",
			"GameplayCore", // IInputReceiverInterface (sprint input forwarded by the pawn)
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
