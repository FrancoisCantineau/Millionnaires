#include "PlayerHUDShortcutsBridge.h"

#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "ShortcutComponent.h"
#include "ShortcutHandleComponent.h"
#include "ShortcutSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDShortcutsBridge"

void UPlayerHUDShortcutsBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const UShortcutSubsystem* Shortcuts = UShortcutSubsystem::Get(&Pawn);
	if (!Shortcuts)
	{
		return;
	}
	for (const UShortcutComponent* Shortcut : Shortcuts->GetPlacedShortcuts())
	{
		if (!Shortcut->GetOwner() || Shortcut->IsUnlocked())
		{
			continue;
		}
		TInlineComponentArray<UShortcutHandleComponent*> Handles;
		Shortcut->GetOwner()->GetComponents(Handles);
		for (const UShortcutHandleComponent* Handle : Handles)
		{
			if (Handle->GetWorker() == &Pawn)
			{
				FHUDProgress Work;
				Work.Id = TEXT("Shortcut");
				Work.Label = GameText::Get(TEXT("HUD.Shortcut.Working"), LOCTEXT("Working", "Opening the way"));
				Work.Ratio = (Shortcut->GetStepsDone() + Handle->GetProgress01()) / FMath::Max(1, Shortcut->Steps);
				HUD.SetProgress(Work);
				return;
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
