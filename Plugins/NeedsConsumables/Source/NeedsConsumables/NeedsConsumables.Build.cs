using UnrealBuildTool;

public class NeedsConsumables : ModuleRules
{
	public NeedsConsumables(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Consumables",
			"NeedsSystem",
			"GameplayCore" // UGameClockSubsystem
		});
	}
}
