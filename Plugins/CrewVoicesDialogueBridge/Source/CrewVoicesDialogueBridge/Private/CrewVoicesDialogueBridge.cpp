#include "CrewVoicesDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "CrewVoicesRadioSettings.h"
#include "CrewVoicesSubsystem.h"
#include "DialogueSpeaker.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundBase.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CrewVoicesDialogueBridge)

bool UCrewVoicesDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewVoicesDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(&InWorld);
	UCommsSubsystem* Radio = InWorld.GetSubsystem<UCommsSubsystem>();
	if (Voices && Radio)
	{
		TalkHandle = Voices->OnTalk.AddUObject(this, &UCrewVoicesDialogueBridge::HandleTalk);
		Radio->OnMessageEnded.AddDynamic(this, &UCrewVoicesDialogueBridge::HandleMessageEnded);
	}
}

void UCrewVoicesDialogueBridge::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(World))
	{
		Voices->OnTalk.Remove(TalkHandle);
	}
	if (UCommsSubsystem* Radio = World ? World->GetSubsystem<UCommsSubsystem>() : nullptr)
	{
		Radio->OnMessageEnded.RemoveDynamic(this, &UCrewVoicesDialogueBridge::HandleMessageEnded);
	}
	Super::Deinitialize();
}

void UCrewVoicesDialogueBridge::HandleTalk(const TArray<FCrewSpokenLine>& Lines)
{
	const UWorld* World = GetWorld();
	if (!World || Lines.Num() == 0)
	{
		return;
	}
	// The radio drops a stale message without a word: forget the exchanges it can no longer be saying.
	constexpr double LongestLineSeconds = 60.0;
	const double Now = World->GetTimeSeconds();
	Talks.RemoveAll([Now](const FTalk& Talk) { return Now - Talk.QueuedAt > LongestLineSeconds; });

	FTalk& Talk = Talks.AddDefaulted_GetRef();
	Talk.Lines = Lines;
	QueueLine(Talk);
}

void UCrewVoicesDialogueBridge::QueueLine(FTalk& Talk)
{
	UCommsSubsystem* Radio = UCommsSubsystem::Get(this);
	if (!Radio)
	{
		return;
	}
	const UCrewVoicesRadioSettings* Settings = GetDefault<UCrewVoicesRadioSettings>();
	const FCrewSpokenLine& Line = Talk.Lines[Talk.Current];
	Talk.MessageId = FName(TEXT("CrewVoices"), ++NextMessage);
	Talk.QueuedAt = GetWorld()->GetTimeSeconds();

	FCommsMessage Message;
	Message.Speaker = FindSpeaker(Line);
	Message.Text = Line.Text;
	Message.Voice = Line.Voice.LoadSynchronous();
	// An answer comes before whatever else was waiting at the same level.
	Message.Priority = Line.Priority + (Talk.Current > 0 ? 1 : 0);
	Message.MaxWaitSeconds = Settings->MaxWaitSeconds;
	Message.MessageId = Talk.MessageId;
	if (!Settings->Channel.IsNone())
	{
		Message.Channel = FGameplayTag::RequestGameplayTag(Settings->Channel, /*ErrorIfNotFound*/ false);
	}
	Radio->QueueMessage(Message);
}

void UCrewVoicesDialogueBridge::HandleMessageEnded(const FCommsMessage& Message, bool bInterrupted)
{
	const int32 Index = Message.MessageId.IsNone() ? INDEX_NONE
		: Talks.IndexOfByPredicate([&Message](const FTalk& Talk) { return Talk.MessageId == Message.MessageId; });
	if (Index == INDEX_NONE)
	{
		return;
	}
	if (bInterrupted || ++Talks[Index].Current >= Talks[Index].Lines.Num())
	{
		Talks.RemoveAt(Index);
		return;
	}
	// A copy: the radio may start the line at once, and what it publishes may start another exchange.
	FTalk Talk = Talks[Index];
	Talks.RemoveAt(Index);
	Talks.Add(Talk);
	QueueLine(Talks.Last());
}

UDialogueSpeaker* UCrewVoicesDialogueBridge::FindSpeaker(const FCrewSpokenLine& Line)
{
	const UCrewVoicesRadioSettings* Settings = GetDefault<UCrewVoicesRadioSettings>();
	if (const TSoftObjectPtr<UDialogueSpeaker>* Asset = Settings->Speakers.Find(Line.Speaker))
	{
		if (UDialogueSpeaker* Speaker = Asset->LoadSynchronous())
		{
			return Speaker;
		}
	}
	if (const TObjectPtr<UDialogueSpeaker>* Made = MadeSpeakers.Find(Line.Speaker))
	{
		return *Made;
	}
	UDialogueSpeaker* Speaker = NewObject<UDialogueSpeaker>(this);
	Speaker->DisplayName = Line.SpeakerName;
	Speaker->NameColor = Settings->CrewColor;
	MadeSpeakers.Add(Line.Speaker, Speaker);
	return Speaker;
}
