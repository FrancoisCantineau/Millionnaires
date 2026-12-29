#include "IntercomSubsystem.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "IntercomLog.h"
#include "IntercomSettings.h"
#include "IntercomStation.h"
#include "IntercomTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Intercom"

namespace IntercomPrivate
{
	/** Seconds an ended call stays in the list (listeners may still look it up). */
	static constexpr double EndedCallLinger = 30.0;
}

UIntercomSubsystem* UIntercomSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UIntercomSubsystem>() : nullptr;
}

void UIntercomSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Intercom"), this);
	}
	LoadProfiles();
	bInitialized = true;
}

void UIntercomSubsystem::Deinitialize()
{
	bInitialized = false;
	Calls.Reset();
	PendingLines.Reset();
	Stations.Reset();
	Super::Deinitialize();
}

TStatId UIntercomSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UIntercomSubsystem, STATGROUP_Tickables);
}

ETickableTickType UIntercomSubsystem::GetTickableTickType() const
{
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UIntercomSubsystem::IsTickable() const
{
	// Always (cheap): the clock also spaces impostor calls out.
	return bInitialized;
}

UWorld* UIntercomSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

void UIntercomSubsystem::Tick(float DeltaTime)
{
	Now += FMath::Max(0.f, DeltaTime);

	// Lines due (answers after their delay). Copy: speaking may queue more.
	TArray<FPendingLine> Due;
	for (int32 i = PendingLines.Num() - 1; i >= 0; --i)
	{
		if (PendingLines[i].At <= Now)
		{
			Due.Insert(PendingLines[i], 0);
			PendingLines.RemoveAt(i);
		}
	}
	for (const FPendingLine& Pending : Due)
	{
		if (const FIntercomCall* Call = FindCall(Pending.CallId))
		{
			if (Call->State == EIntercomCallState::Connected)
			{
				SpeakNow(*Call, Pending.Line);
			}
		}
	}

	TickCalls();
}

// --- Stations ---------------------------------------------------------------------------------

void UIntercomSubsystem::RegisterStation(AIntercomStation* Station)
{
	if (Station)
	{
		Stations.AddUnique(Station);
		RefreshConsoles();
	}
}

void UIntercomSubsystem::UnregisterStation(AIntercomStation* Station)
{
	Stations.RemoveAll([Station](const TWeakObjectPtr<AIntercomStation>& S) { return !S.IsValid() || S.Get() == Station; });
	NotifyStationChanged(Station);
}

void UIntercomSubsystem::NotifyStationChanged(AIntercomStation* Station)
{
	// A call whose origin box went dead is cut. Ids first: ending publishes, listeners may place calls.
	TArray<int32> Cut;
	for (const FIntercomCall& Call : Calls)
	{
		const AIntercomStation* Origin = Call.Request.OriginStation;
		const bool bRegistered = Stations.ContainsByPredicate([Origin](const TWeakObjectPtr<AIntercomStation>& S) { return S.Get() == Origin; });
		if (Call.IsLive() && (!IsValid(Origin) || !Origin->bWorking || !bRegistered))
		{
			Cut.Add(Call.CallId);
		}
	}
	for (const int32 Id : Cut)
	{
		if (FIntercomCall* Call = FindCallMutable(Id))
		{
			EndCall(*Call, EIntercomCallState::Ended);
		}
	}
	RefreshConsoles();
}

AIntercomStation* UIntercomSubsystem::FindNearestStation(FVector Location, bool bConsoles) const
{
	AIntercomStation* Best = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<AIntercomStation>& Weak : Stations)
	{
		AIntercomStation* Station = Weak.Get();
		if (!Station || !Station->bWorking || Station->bIsConsole != bConsoles)
		{
			continue;
		}
		const double DistSq = FVector::DistSquared(Station->GetActorLocation(), Location);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Station;
		}
	}
	return Best;
}

TArray<AIntercomStation*> UIntercomSubsystem::GetConsoles() const
{
	TArray<AIntercomStation*> Result;
	for (const TWeakObjectPtr<AIntercomStation>& Weak : Stations)
	{
		if (AIntercomStation* Station = Weak.Get())
		{
			if (Station->bIsConsole)
			{
				Result.Add(Station);
			}
		}
	}
	return Result;
}

bool UIntercomSubsystem::HasWorkingConsole() const
{
	for (const AIntercomStation* Console : GetConsoles())
	{
		if (Console->bWorking)
		{
			return true;
		}
	}
	return false;
}

// --- Calls ------------------------------------------------------------------------------------

int32 UIntercomSubsystem::PlaceCall(const FIntercomCallRequest& Request)
{
	if (Request.CallerId.IsNone() || !HasWorkingConsole())
	{
		return 0;
	}
	for (const FIntercomCall& Existing : Calls)
	{
		if (Existing.IsLive() && Existing.Request.CallerId == Request.CallerId)
		{
			return Existing.CallId;
		}
	}

	FIntercomCall& Call = Calls.AddDefaulted_GetRef();
	Call.CallId = NextCallId++;
	Call.Request = Request;
	if (!IsValid(Call.Request.OriginStation) || !Call.Request.OriginStation->bWorking || Call.Request.OriginStation->bIsConsole)
	{
		Call.Request.OriginStation = FindNearestStation(Request.OriginLocation, /*bConsoles*/ false);
	}
	if (!Call.Request.OriginStation)
	{
		Calls.Pop();
		return 0;
	}
	if (Call.Request.Attempts <= 0)
	{
		Call.Request.Attempts = GetDefault<UIntercomSettings>()->Attempts;
	}

	++Data.CallsPlaced;
	if (Call.IsImpostor())
	{
		++Data.ImpostorCallsPlaced;
		LastImpostorAt = Now;
	}
	UE_LOG(LogIntercom, Log, TEXT("Call %d from %s at %s%s"), Call.CallId, *Request.CallerId.ToString(),
		*Call.Request.OriginStation->GetStationNameOrDefault().ToString(), Call.IsImpostor() ? TEXT(" (impostor)") : TEXT(""));

	const int32 Id = Call.CallId;
	const float Wait = Request.bRingsNow ? 0.f : UGameplayBeatSubsystem::GetWait(GetTickableGameObjectWorld(), TEXT("Call"), Request.CallerId);
	if (Wait > 0.f)
	{
		// Rings a little later: no attempt used up.
		Call.Attempt = 0;
		SetCallState(Call, EIntercomCallState::Waiting);
		if (FIntercomCall* Waiting = FindCallMutable(Id))
		{
			Waiting->StateEndsAt = Now + Wait;
		}
		return Id;
	}
	UGameplayBeatSubsystem::Report(GetTickableGameObjectWorld(), TEXT("Call"), Request.CallerId);
	SetCallState(Call, EIntercomCallState::Ringing);
	if (const FIntercomCall* Placed = FindCall(Id))
	{
		Publish(IntercomTags::Event_Intercom_Call_Incoming, *Placed);
	}
	return Id;
}

bool UIntercomSubsystem::AnswerCall()
{
	if (GetConnectedCallId() != 0)
	{
		return false;
	}
	FIntercomCall* Oldest = nullptr;
	for (FIntercomCall& Call : Calls)
	{
		if (Call.State == EIntercomCallState::Ringing && (!Oldest || Call.CallId < Oldest->CallId))
		{
			Oldest = &Call;
		}
	}
	if (!Oldest)
	{
		return false;
	}
	if (!Oldest->IsImpostor())
	{
		++Data.RealCallsAnswered;
	}
	const int32 Id = Oldest->CallId;
	Oldest->bAnswered = true;
	SetCallState(*Oldest, EIntercomCallState::Connected);
	for (AIntercomStation* Console : GetConsoles())
	{
		Console->PlayCue(GetDefault<UIntercomSettings>()->PickUpSound.LoadSynchronous());
	}
	if (const FIntercomCall* Answered = FindCall(Id))
	{
		QueueLine(*Answered, BuildOpening(*Answered), 0.6f);
		Publish(IntercomTags::Event_Intercom_Call_Answered, *Answered);
	}
	return true;
}

bool UIntercomSubsystem::AskQuestion(FGameplayTag Question)
{
	FIntercomCall* Call = FindCallMutable(GetConnectedCallId());
	if (!Call || !Question.IsValid())
	{
		return false;
	}
	Call->Asked.AddTag(Question);
	Call->StateEndsAt = Now + GetDefault<UIntercomSettings>()->IdleHangUpSeconds;
	QueueLine(*Call, BuildAnswer(*Call, Question), GetDefault<UIntercomSettings>()->AnswerDelay);
	Publish(IntercomTags::Event_Intercom_Call_Question, *Call, Question);
	return true;
}

bool UIntercomSubsystem::HangUp()
{
	FIntercomCall* Call = FindCallMutable(GetConnectedCallId());
	if (!Call)
	{
		return false;
	}
	EndCall(*Call, EIntercomCallState::Ended);
	return true;
}

void UIntercomSubsystem::EndCallsFrom(FName CallerId)
{
	TArray<int32> Ids;
	for (const FIntercomCall& Call : Calls)
	{
		if (Call.IsLive() && Call.Request.CallerId == CallerId)
		{
			Ids.Add(Call.CallId);
		}
	}
	for (const int32 Id : Ids)
	{
		if (FIntercomCall* Call = FindCallMutable(Id))
		{
			EndCall(*Call, EIntercomCallState::Ended);
		}
	}
}

const FIntercomCall* UIntercomSubsystem::FindCall(int32 CallId) const
{
	return CallId != 0 ? Calls.FindByPredicate([CallId](const FIntercomCall& C) { return C.CallId == CallId; }) : nullptr;
}

FIntercomCall* UIntercomSubsystem::FindCallMutable(int32 CallId)
{
	return const_cast<FIntercomCall*>(FindCall(CallId));
}

bool UIntercomSubsystem::GetCall(int32 CallId, FIntercomCall& OutCall) const
{
	if (const FIntercomCall* Call = FindCall(CallId))
	{
		OutCall = *Call;
		return true;
	}
	OutCall = FIntercomCall();
	return false;
}

int32 UIntercomSubsystem::GetConnectedCallId() const
{
	const FIntercomCall* Call = Calls.FindByPredicate([](const FIntercomCall& C) { return C.State == EIntercomCallState::Connected; });
	return Call ? Call->CallId : 0;
}

int32 UIntercomSubsystem::GetRingingCallCount() const
{
	return Calls.FilterByPredicate([](const FIntercomCall& C) { return C.State == EIntercomCallState::Ringing; }).Num();
}

bool UIntercomSubsystem::HasLiveCallFrom(FName CallerId) const
{
	return Calls.ContainsByPredicate([CallerId](const FIntercomCall& C) { return C.IsLive() && C.Request.CallerId == CallerId; });
}

void UIntercomSubsystem::SetCallState(FIntercomCall& Call, EIntercomCallState NewState)
{
	const UIntercomSettings* Settings = GetDefault<UIntercomSettings>();
	Call.State = NewState;
	switch (NewState)
	{
	case EIntercomCallState::Ringing:
		Call.StateEndsAt = Now + Settings->RingSeconds;
		break;
	case EIntercomCallState::Waiting:
		Call.StateEndsAt = Now + FMath::FRandRange(FMath::Min(Settings->RetryDelay.X, Settings->RetryDelay.Y), FMath::Max(Settings->RetryDelay.X, Settings->RetryDelay.Y));
		break;
	case EIntercomCallState::Connected:
		Call.StateEndsAt = Now + Settings->IdleHangUpSeconds;
		break;
	default:
		Call.EndedAt = Now;
		break;
	}
	const int32 Id = Call.CallId;
	RefreshConsoles();
	OnCallChanged.Broadcast(Id);
}

void UIntercomSubsystem::EndCall(FIntercomCall& Call, EIntercomCallState FinalState)
{
	if (!Call.IsLive())
	{
		return;
	}
	const bool bWasConnected = Call.State == EIntercomCallState::Connected;
	const int32 Id = Call.CallId;
	PendingLines.RemoveAll([Id](const FPendingLine& P) { return P.CallId == Id; });
	if (bWasConnected)
	{
		for (AIntercomStation* Console : GetConsoles())
		{
			Console->PlayCue(GetDefault<UIntercomSettings>()->HangUpSound.LoadSynchronous());
		}
	}
	SetCallState(Call, FinalState);
	if (const FIntercomCall* Ended = FindCall(Id))
	{
		Publish(FinalState == EIntercomCallState::Missed ? IntercomTags::Event_Intercom_Call_Missed : IntercomTags::Event_Intercom_Call_Ended, *Ended);
	}
}

void UIntercomSubsystem::TickCalls()
{
	const UIntercomSettings* Settings = GetDefault<UIntercomSettings>();
	// Ids first: ending a call publishes, and listeners may place new calls.
	TArray<int32> Ids;
	for (const FIntercomCall& Call : Calls)
	{
		Ids.Add(Call.CallId);
	}
	for (const int32 Id : Ids)
	{
		FIntercomCall* Call = FindCallMutable(Id);
		if (!Call || !Call->IsLive() || Now < Call->StateEndsAt)
		{
			continue;
		}
		switch (Call->State)
		{
		case EIntercomCallState::Ringing:
			if (Call->Attempt >= Call->Request.Attempts)
			{
				EndCall(*Call, EIntercomCallState::Missed);
			}
			else
			{
				SetCallState(*Call, EIntercomCallState::Waiting);
			}
			break;
		case EIntercomCallState::Waiting:
		{
			const FName Caller = Call->Request.CallerId;
			const float Wait = Call->Request.bRingsNow ? 0.f : UGameplayBeatSubsystem::GetWait(GetTickableGameObjectWorld(), TEXT("Call"), Caller);
			if (Wait > 0.f)
			{
				Call->StateEndsAt = Now + Wait;
				break;
			}
			UGameplayBeatSubsystem::Report(GetTickableGameObjectWorld(), TEXT("Call"), Caller);
			++Call->Attempt;
			SetCallState(*Call, EIntercomCallState::Ringing);
			if (const FIntercomCall* Again = FindCall(Id))
			{
				Publish(IntercomTags::Event_Intercom_Call_Incoming, *Again);
			}
			break;
		}
		case EIntercomCallState::Connected:
			if (Settings->IdleHangUpSeconds > 0.f)
			{
				EndCall(*Call, EIntercomCallState::Ended);
			}
			break;
		default:
			break;
		}
	}
	Calls.RemoveAll([this](const FIntercomCall& C) { return !C.IsLive() && Now - C.EndedAt > IntercomPrivate::EndedCallLinger; });
}

void UIntercomSubsystem::RefreshConsoles()
{
	const FIntercomCall* Connected = FindCall(GetConnectedCallId());
	const FIntercomCall* Ringing = nullptr;
	for (const FIntercomCall& Call : Calls)
	{
		if (Call.State == EIntercomCallState::Ringing && (!Ringing || Call.CallId < Ringing->CallId))
		{
			Ringing = &Call;
		}
	}

	// The console shows where a call comes from, never who it claims to be.
	FText Text;
	if (Connected && Connected->Request.OriginStation)
	{
		Text = FText::Format(GameText::Get(TEXT("Intercom.Display.Connected"), LOCTEXT("DisplayConnected", "On line: {0}")),
			Connected->Request.OriginStation->GetStationNameOrDefault());
	}
	else if (Ringing && Ringing->Request.OriginStation)
	{
		Text = FText::Format(GameText::Get(TEXT("Intercom.Display.Ringing"), LOCTEXT("DisplayRinging", "Call from: {0}")),
			Ringing->Request.OriginStation->GetStationNameOrDefault());
	}
	const int32 Waiting = GetRingingCallCount() - (Ringing && !Connected ? 1 : 0);
	if (Waiting > 0)
	{
		Text = FText::Format(GameText::Get(TEXT("Intercom.Display.More"), LOCTEXT("DisplayMore", "{0}\n+{1} waiting")), Text, Waiting);
	}

	for (AIntercomStation* Console : GetConsoles())
	{
		Console->SetRinging(Ringing != nullptr && !Connected);
		Console->SetLineBed(Connected && !Connected->IsImpostor());
		Console->SetDisplayText(Text);
	}
}

void UIntercomSubsystem::Publish(const FGameplayTag& EventTag, const FIntercomCall& Call, const FGameplayTag& Extra) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	AIntercomStation* Origin = Call.Request.OriginStation;
	FEventContext Context = FEventContext::Make(EventTag, Origin);
	Context.Name = Call.Request.CallerId;
	Context.Magnitude = static_cast<float>(Call.CallId);
	Context.Payload = Call.Request.Payload.Get();
	if (Extra.IsValid())
	{
		Context.AdditionalTags.AddTag(Extra);
	}
	if (Origin && Origin->LocationTag.IsValid())
	{
		Context.AdditionalTags.AddTag(Origin->LocationTag);
	}
	Bus->Broadcast(EventTag, Context);
}

#undef LOCTEXT_NAMESPACE
