#include "PlayerHUDInteractionBridge.h"

#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InteractionComponent.h"
#include "PlayerHUDInteractionSettings.h"
#include "PlayerHUDSubsystem.h"

void UPlayerHUDInteractionBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	UInteractionComponent* Interaction = Pawn.FindComponentByClass<UInteractionComponent>();
	if (!Interaction)
	{
		return;
	}
	Interaction->SetOwnPromptShown(false);

	FHUDPrompt Prompt;
	Prompt.Text = Interaction->GetFocusedInteractionText();
	if (Prompt.Text.IsEmpty())
	{
		return;
	}
	if (!bActionLoaded)
	{
		bActionLoaded = true;
		InteractAction = GetDefault<UPlayerHUDInteractionSettings>()->InteractAction.LoadSynchronous();
	}
	Prompt.Key = HUD.GetKeyText(InteractAction);
	HUD.SetPrompt(Prompt);
}
