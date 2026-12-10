using UnrealBuildTool;

public class RemoteOperation : ModuleRules
{
	public RemoteOperation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",             // FKey in public headers
			"EnhancedInput",         // input actions and mapping contexts in public headers
			"GameplayTags",
			"GameplayCore",          // event bus, game texts
			"InteractionContracts"   // terminal and machines are interactable
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InventorySystem",       // the controller item (category Item.Tool.RemoteController)
			"CableComponent",        // cable between the held controller and the port
			"AIModule"               // lure noise heard by AI, pausing a machine's AI brain
		});
	}
}
