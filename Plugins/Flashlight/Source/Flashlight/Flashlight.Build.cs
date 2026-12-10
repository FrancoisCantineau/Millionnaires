using UnrealBuildTool;

public class Flashlight : ModuleRules
{
	public Flashlight(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"EnhancedInput",
			"GameplayCore", // IInputReceiverInterface, event bus
			"SaveFramework", // ISaveable
		});
	}
}
