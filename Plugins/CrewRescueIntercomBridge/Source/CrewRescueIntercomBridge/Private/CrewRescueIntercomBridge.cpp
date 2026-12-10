#include "CrewRescueIntercomBridge.h"

#include "CrewRescueTags.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "IntercomSubsystem.h"
#include "IntercomTags.h"
#include "RecruitableCrewComponent.h"

namespace CrewIntercomBridge
{
	/** After talking to the player, a crewmate waits this long before calling again. */
	static constexpr double QuietAfterAnswerSeconds = 240.0;

	static URecruitableCrewComponent* CrewOf(const UObject* Object)
	{
		const AActor* Actor = Cast<AActor>(Object);
		return Actor ? Actor->FindComponentByClass<URecruitableCrewComponent>() : nullptr;
	}
}

bool UCrewRescueIntercomBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewRescueIntercomBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld);
	if (!Bus)
	{
		return;
	}
	TWeakObjectPtr<UCrewRescueIntercomBridge> WeakThis(this);
	auto Listen = [this, Bus](const FGameplayTag& Tag, TFunction<void(const FEventContext&)> Callback)
	{
		Handles.Emplace(Tag, Bus->SubscribeNative(Tag, this, MoveTemp(Callback)));
	};
	Listen(CrewRescueTags::Event_Crew_Distress, [WeakThis](const FEventContext& C) { if (WeakThis.IsValid()) { WeakThis->HandleDistress(C); } });
	Listen(IntercomTags::Event_Intercom_Call_Missed, [WeakThis](const FEventContext& C) { if (WeakThis.IsValid()) { WeakThis->HandleCallOutcome(C, false); } });
	Listen(IntercomTags::Event_Intercom_Call_Answered, [WeakThis](const FEventContext& C) { if (WeakThis.IsValid()) { WeakThis->HandleCallOutcome(C, true); } });
	for (const FGameplayTag& Gone : { CrewRescueTags::Event_Crew_Found.GetTag(), CrewRescueTags::Event_Crew_Recruited.GetTag(), CrewRescueTags::Event_Crew_Taken.GetTag() })
	{
		Listen(Gone, [WeakThis](const FEventContext& C) { if (WeakThis.IsValid()) { WeakThis->HandleCrewGone(C); } });
	}
}

void UCrewRescueIntercomBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Handle : Handles)
		{
			Bus->Unsubscribe(Handle.Key, Handle.Value);
		}
	}
	Handles.Reset();
	Super::Deinitialize();
}

void UCrewRescueIntercomBridge::HandleDistress(const FEventContext& Context)
{
	AActor* Crewmate = Context.Sender.Get();
	const URecruitableCrewComponent* Crew = CrewIntercomBridge::CrewOf(Crewmate);
	UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this);
	if (!Crew || !Intercom || Crew->GetRescueState() != ECrewRescueState::Lost || Crew->CrewId.IsNone())
	{
		return;
	}
	const double* Answered = LastAnswered.Find(Crew->CrewId);
	if (Answered && GetWorld()->GetTimeSeconds() - *Answered < CrewIntercomBridge::QuietAfterAnswerSeconds)
	{
		return;
	}
	FIntercomCallRequest Request;
	Request.CallerId = Crew->CrewId;
	Request.CallerName = Crew->DisplayName;
	Request.OriginLocation = Crewmate->GetActorLocation();
	const FCrewLine Distress = Crew->GetLastSpokenLine();
	Request.Opening.Voice = Distress.Voice;
	Request.Opening.Subtitle = Distress.Subtitle;
	Request.Payload = Crewmate;
	Intercom->PlaceCall(Request);
}

void UCrewRescueIntercomBridge::HandleCallOutcome(const FEventContext& Context, bool bAnswered)
{
	const UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this);
	const FIntercomCall* Call = Intercom ? Intercom->FindCall(FMath::RoundToInt(Context.Magnitude)) : nullptr;
	URecruitableCrewComponent* Crew = CrewIntercomBridge::CrewOf(Context.Payload.Get());
	if (!Call || Call->IsImpostor() || !Crew)
	{
		return;
	}
	if (bAnswered)
	{
		Crew->ResetUnansweredCalls();
		LastAnswered.Add(Crew->CrewId, GetWorld()->GetTimeSeconds());
	}
	else
	{
		Crew->RegisterUnansweredCall();
	}
}

void UCrewRescueIntercomBridge::HandleCrewGone(const FEventContext& Context)
{
	const URecruitableCrewComponent* Crew = CrewIntercomBridge::CrewOf(Context.Sender.Get());
	UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this);
	if (Crew && Intercom)
	{
		Intercom->EndCallsFrom(Crew->CrewId);
	}
}
