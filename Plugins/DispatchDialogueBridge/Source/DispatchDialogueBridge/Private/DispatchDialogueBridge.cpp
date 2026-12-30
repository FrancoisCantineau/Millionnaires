#include "DispatchDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "DialogueSpeaker.h"
#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "DispatchVoicesSettings.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"

bool UDispatchDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UDispatchDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		Dispatch->OnLogEntry.AddDynamic(this, &UDispatchDialogueBridge::HandleLogEntry);
	}
}

void UDispatchDialogueBridge::Deinitialize()
{
	if (UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this))
	{
		Dispatch->OnLogEntry.RemoveDynamic(this, &UDispatchDialogueBridge::HandleLogEntry);
	}
	Super::Deinitialize();
}

FText UDispatchDialogueBridge::WithoutSpeakerName(const FText& Line, const FText& SpeakerName)
{
	const FString Text = Line.ToString();
	const FString Name = SpeakerName.ToString();
	if (Name.IsEmpty() || !Text.StartsWith(Name))
	{
		return Line;
	}
	// Only a "Name :" in front: "Mara does not answer" keeps its subject. French puts a space (often a
	// no-break one) before the colon.
	int32 Index = Name.Len();
	while (Index < Text.Len() && FChar::IsWhitespace(Text[Index]))
	{
		++Index;
	}
	if (Index >= Text.Len() || Text[Index] != TEXT(':'))
	{
		return Line;
	}
	const FString Rest = Text.RightChop(Index + 1).TrimStartAndEnd();
	return Rest.IsEmpty() ? Line : FText::FromString(Rest);
}

UDialogueSpeaker* UDispatchDialogueBridge::FindSpeaker(const UDispatchSubsystem& Dispatch, FName AgentId)
{
	const UDispatchVoicesSettings* Settings = GetDefault<UDispatchVoicesSettings>();
	if (AgentId.IsNone())
	{
		return Settings->ControlRoomSpeaker.LoadSynchronous();
	}
	if (const TSoftObjectPtr<UDialogueSpeaker>* Asset = Settings->Speakers.Find(AgentId))
	{
		if (UDialogueSpeaker* Speaker = Asset->LoadSynchronous())
		{
			return Speaker;
		}
	}
	if (const TObjectPtr<UDialogueSpeaker>* Made = MadeSpeakers.Find(AgentId))
	{
		return *Made;
	}
	UDialogueSpeaker* Speaker = NewObject<UDialogueSpeaker>(this);
	Speaker->DisplayName = Dispatch.GetAgentDisplayName(AgentId);
	Speaker->NameColor = Settings->CrewColor;
	MadeSpeakers.Add(AgentId, Speaker);
	return Speaker;
}

void UDispatchDialogueBridge::HandleLogEntry(const FDispatchLogEntry& Entry)
{
	UCommsSubsystem* Radio = UCommsSubsystem::Get(this);
	const UDispatchSubsystem* Dispatch = UDispatchSubsystem::Get(this);
	const UWorld* World = GetWorld();
	if (!Radio || !Dispatch || !World || Entry.Text.IsEmpty())
	{
		return;
	}
	const UDispatchVoicesSettings* Settings = GetDefault<UDispatchVoicesSettings>();

	FCommsMessage Message;
	if (Entry.Kind.MatchesTag(DispatchTags::Log_Alert))
	{
		Message.Priority = Settings->AlertPriority;
	}
	else if (Entry.Kind.MatchesTag(DispatchTags::Log_Report))
	{
		Message.Priority = Settings->ReportPriority;
	}
	else if (Entry.Kind.MatchesTag(DispatchTags::Log_Radio))
	{
		const double Now = World->GetTimeSeconds();
		if (Now - LastChatterTime < Settings->ChatterGapSeconds)
		{
			return;
		}
		LastChatterTime = Now;
		Message.Priority = Settings->ChatterPriority;
	}
	else
	{
		return; // a system line: for the log
	}

	Message.Speaker = FindSpeaker(*Dispatch, Entry.AgentId);
	Message.Text = WithoutSpeakerName(Entry.Text, Dispatch->GetAgentDisplayName(Entry.AgentId));
	Message.Voice = Entry.Voice.LoadSynchronous();
	Message.MaxWaitSeconds = Settings->MaxWaitSeconds;
	if (!Settings->Channel.IsNone())
	{
		Message.Channel = FGameplayTag::RequestGameplayTag(Settings->Channel, /*ErrorIfNotFound*/ false);
	}
	Radio->QueueMessage(Message);
}
