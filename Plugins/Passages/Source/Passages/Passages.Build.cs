using UnrealBuildTool;

public class Passages : ModuleRules
{
	public Passages(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"GameplayCore",          // event bus, game texts, action gate (IActionGateInterface in a public header)
			"InteractionContracts",  // handles are interactable, hatches are lockable
			"SaveFramework"          // passages opened for good (ISaveable in a public header)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AIModule"               // noises heard by the AI (AISense_Hearing)
		});
	}
}
