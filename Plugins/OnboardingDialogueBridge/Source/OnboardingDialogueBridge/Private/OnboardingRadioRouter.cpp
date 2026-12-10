#include "OnboardingRadioRouter.h"

#include "Comms/CommsSubsystem.h"
#include "DialogueSpeaker.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameplayTagContainer.h"
#include "OnboardingSubsystem.h"
#include "OnboardingTypes.h"
#include "OnboardingVoicesSettings.h"
#include "Sound/SoundBase.h"

void UOnboardingRadioRouter::Initialize(FSubsystemCollectionBase& Collection)
{
	UOnboardingSubsystem* Onboarding = Collection.InitializeDependency<UOnboardingSubsystem>();
	Super::Initialize(Collection);
	if (Onboarding)
	{
		TWeakObjectPtr<UOnboardingRadioRouter> WeakThis(this);
		Onboarding->RegisterLineRouter(this, [WeakThis](const FOnboardingLine& Line)
		{
			const UOnboardingRadioRouter* Self = WeakThis.Get();
			return Self && Self->Route(Line);
		});
	}
}

void UOnboardingRadioRouter::Deinitialize()
{
	if (UOnboardingSubsystem* Onboarding = GetGameInstance() ? GetGameInstance()->GetSubsystem<UOnboardingSubsystem>() : nullptr)
	{
		Onboarding->UnregisterLineRouter(this);
	}
	Super::Deinitialize();
}

bool UOnboardingRadioRouter::Route(const FOnboardingLine& Line) const
{
	const UGameInstance* GI = GetGameInstance();
	UCommsSubsystem* Radio = GI ? UCommsSubsystem::Get(GI->GetWorld()) : nullptr;
	if (!Radio)
	{
		return false;
	}
	const UOnboardingVoicesSettings* Settings = GetDefault<UOnboardingVoicesSettings>();
	const FOnboardingRadioVoice* Voice = Settings->Voices.Find(Line.SpeakerId);
	if (!Voice && !Settings->bRouteUnknownSpeakers)
	{
		return false;
	}

	FCommsMessage Message;
	Message.Text = Line.Text;
	Message.Voice = Line.Voice.LoadSynchronous();
	Message.Priority = Voice && Voice->Priority >= 0 ? Voice->Priority : Line.Priority;
	Message.bInterruptLower = Voice && Voice->bInterruptLower;
	Message.MaxWaitSeconds = Settings->MaxWaitSeconds;
	// The same hint is never queued twice.
	Message.MessageId = FName(*FString::Printf(TEXT("Onboarding_%08x"), GetTypeHash(Line.Text.ToString())));
	if (Voice)
	{
		Message.Speaker = Voice->Speaker.LoadSynchronous();
		if (!Voice->Channel.IsNone())
		{
			Message.Channel = FGameplayTag::RequestGameplayTag(Voice->Channel, /*ErrorIfNotFound*/ false);
		}
	}
	Radio->QueueMessage(Message);
	// Taken even if the radio already had it queued: saying it twice is what we avoid.
	return true;
}
