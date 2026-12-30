#include "MissionDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "DialogueSpeaker.h"
#include "Engine/World.h"
#include "GameplayTagContainer.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "MissionVoicesSettings.h"
#include "Sound/SoundBase.h"

bool UMissionDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Missions->OnMissionCue.AddDynamic(this, &UMissionDialogueBridge::HandleMissionCue);
	}
}

void UMissionDialogueBridge::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr)
	{
		Missions->OnMissionCue.RemoveDynamic(this, &UMissionDialogueBridge::HandleMissionCue);
	}
	Super::Deinitialize();
}

void UMissionDialogueBridge::HandleMissionCue(UMissionDefinition* Mission, const FMissionCue& Cue)
{
	UCommsSubsystem* Radio = UCommsSubsystem::Get(this);
	if (!Radio || Cue.Subtitle.IsEmpty())
	{
		return;
	}
	const UMissionVoicesSettings* Settings = GetDefault<UMissionVoicesSettings>();
	FCommsMessage Message;
	Message.Text = Cue.Subtitle;
	Message.MaxWaitSeconds = Settings->MaxWaitSeconds;
	if (Settings->bPlayVoiceOnRadio)
	{
		Message.Voice = Cue.Voice;
	}
	else if (Cue.Voice)
	{
		// Looping sounds report a huge length: let the radio estimate from the text.
		const float Length = Cue.Voice->GetDuration();
		Message.Duration = Length < 600.f ? Length : 0.f;
	}
	if (const FMissionRadioVoice* Voice = Settings->Voices.Find(Cue.SpeakerId))
	{
		Message.Speaker = Voice->Speaker.LoadSynchronous();
		Message.Priority = Voice->Priority;
		if (!Voice->Channel.IsNone())
		{
			Message.Channel = FGameplayTag::RequestGameplayTag(Voice->Channel, /*ErrorIfNotFound*/ false);
		}
	}
	Radio->QueueMessage(Message);
}
