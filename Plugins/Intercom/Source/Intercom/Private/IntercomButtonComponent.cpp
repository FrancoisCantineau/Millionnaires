#include "IntercomButtonComponent.h"

#include "IntercomSettings.h"
#include "IntercomStation.h"
#include "IntercomSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "IntercomButton"

UIntercomButtonComponent::UIntercomButtonComponent()
{
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);
	InitBoxExtent(FVector(3.f, 6.f, 4.f));
}

void UIntercomButtonComponent::Interact_Implementation(AActor* Interactor)
{
	if (PressSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PressSound, GetComponentLocation());
	}
	const AIntercomStation* Console = Cast<AIntercomStation>(GetOwner());
	UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this);
	if (!Intercom || (Console && !Console->bWorking))
	{
		return;
	}
	switch (Action)
	{
	case EIntercomButtonAction::Answer:
		Intercom->AnswerCall();
		break;
	case EIntercomButtonAction::Ask:
		Intercom->AskQuestion(Question);
		break;
	case EIntercomButtonAction::HangUp:
		Intercom->HangUp();
		break;
	case EIntercomButtonAction::AnswerOrHangUp:
		if (!Intercom->HangUp())
		{
			Intercom->AnswerCall();
		}
		break;
	}
}

FText UIntercomButtonComponent::GetInteractionDisplayName_Implementation() const
{
	const UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this);
	const bool bOnLine = Intercom && Intercom->GetConnectedCallId() != 0;
	const bool bRinging = Intercom && Intercom->GetRingingCallCount() > 0;
	const FText Answer = GameText::Get(TEXT("Intercom.Button.Answer"), LOCTEXT("Answer", "Answer the intercom"));
	const FText HangUp = GameText::Get(TEXT("Intercom.Button.HangUp"), LOCTEXT("HangUp", "Hang up"));
	const FText Silent = GameText::Get(TEXT("Intercom.Button.Silent"), LOCTEXT("Silent", "Intercom (silent)"));
	switch (Action)
	{
	case EIntercomButtonAction::Answer:
		return bRinging && !bOnLine ? Answer : Silent;
	case EIntercomButtonAction::HangUp:
		return bOnLine ? HangUp : Silent;
	case EIntercomButtonAction::AnswerOrHangUp:
		return bOnLine ? HangUp : (bRinging ? Answer : Silent);
	case EIntercomButtonAction::Ask:
	{
		FIntercomQuestion Entry;
		Entry.Question = Question;
		for (const FIntercomQuestion& Known : GetDefault<UIntercomSettings>()->GetQuestions())
		{
			if (Known.Question == Question)
			{
				Entry = Known;
			}
		}
		const FText Label = UIntercomSettings::GetQuestionLabel(Entry);
		return bOnLine ? FText::Format(GameText::Get(TEXT("Intercom.Button.Ask"), LOCTEXT("Ask", "Ask: {0}")), Label) : Label;
	}
	}
	return FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
