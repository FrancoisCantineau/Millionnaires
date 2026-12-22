using UnrealBuildTool;

public class OrganicGrowth : ModuleRules
{
	public OrganicGrowth(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings", // UOrganicGrowthSettings
			"EnhancedInput",     // FInputActionValue, ETriggerEvent (torch input receiver)
			"GameplayCore",      // game clock, event bus, IInputReceiverInterface, GameText
			"SaveFramework",     // ISaveable (subsystem record "OrganicGrowth", torch fuel)
		});
	}
}
