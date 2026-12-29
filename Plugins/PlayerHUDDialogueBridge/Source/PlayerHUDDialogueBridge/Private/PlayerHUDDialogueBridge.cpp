#include "PlayerHUDDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "DialogueSpeaker.h"
#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"

namespace PlayerHUDDialoguePrivate
{
	constexpr int32 MaxLines = 4;
}

void UPlayerHUDDialogueBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	const UCommsSubsystem* Radio = UCommsSubsystem::Get(&Pawn);
	if (!Radio)
	{
		return;
	}
	// The one being said has its subtitle: only those that are over.
	const TArray<FCommsMessage>& History = Radio->GetHistory();
	TArray<FHUDRadioLine> Lines;
	for (int32 Index = FMath::Max(0, History.Num() - PlayerHUDDialoguePrivate::MaxLines); Index < History.Num(); ++Index)
	{
		const FCommsMessage& Message = History[Index];
		if (Message.Text.IsEmpty())
		{
			continue;
		}
		FHUDRadioLine Line;
		Line.Text = Message.Text;
		if (const UDialogueSpeaker* Speaker = Message.Speaker)
		{
			Line.Speaker = Speaker->DisplayName;
			Line.SpeakerColor = Speaker->NameColor;
		}
		Lines.Add(Line);
	}
	HUD.SetRadioLog(Lines);
}
