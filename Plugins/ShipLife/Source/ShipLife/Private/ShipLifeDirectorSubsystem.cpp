#include "ShipLifeDirectorSubsystem.h"

#include "Beat/GameplayBeatSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ShipLifeActions.h"
#include "ShipLifeEventDefinition.h"
#include "ShipLifeLog.h"
#include "ShipLifeMarker.h"
#include "ShipLifeSettings.h"
#include "ShipLifeSubsystem.h"
#include "ShipLifeTags.h"
#include "TimerManager.h"

namespace ShipLifeDirectorPrivate
{
	FGameplayTag RuntimeTag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), /*ErrorIfNotFound*/ false);
	}
}

UShipLifeDirectorSubsystem* UShipLifeDirectorSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UShipLifeDirectorSubsystem>() : nullptr;
}

bool UShipLifeDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UShipLifeDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UShipLifeDirectorSubsystem, STATGROUP_Tickables);
}

UShipLifeSubsystem* UShipLifeDirectorSubsystem::GetMemory() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UShipLifeSubsystem>() : nullptr;
}

// --- Lifetime ---------------------------------------------------------------------------------

void UShipLifeDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const UShipLifeSettings* Settings = GetDefault<UShipLifeSettings>();
	for (const TSoftObjectPtr<UShipLifeEventDefinition>& Soft : Settings->Events)
	{
		if (UShipLifeEventDefinition* Event = Soft.LoadSynchronous())
		{
			Events.AddUnique(Event);
		}
	}
	NextEventIn = Settings->FirstEventDelay;
	SubscribeBus();
	bStarted = true;
}

void UShipLifeDirectorSubsystem::Deinitialize()
{
	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();
	Markers.Reset();
	Super::Deinitialize();
}

void UShipLifeDirectorSubsystem::SubscribeBus()
{
	using namespace ShipLifeDirectorPrivate;

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	TWeakObjectPtr<UShipLifeDirectorSubsystem> WeakThis(this);

	// Tension band (Atmosphere): one value at a time.
	const FGameplayTag TensionChanged = RuntimeTag(TEXT("Event.Atmosphere.TensionChanged"));
	const FGameplayTag BandGroup = RuntimeTag(TEXT("Atmosphere.Tension"));
	if (TensionChanged.IsValid() && BandGroup.IsValid())
	{
		BusHandles.Emplace(TensionChanged, Bus->SubscribeNative(TensionChanged, this, [WeakThis, BandGroup](const FEventContext& Context)
		{
			if (UShipLifeDirectorSubsystem* Self = WeakThis.Get())
			{
				for (const FGameplayTag& Tag : Context.AdditionalTags)
				{
					if (Tag.MatchesTag(BandGroup))
					{
						Self->SetExclusiveState(BandGroup, Tag);
					}
				}
			}
		}));
	}

	// Pacing phase (Atmosphere): the event tag itself is the state value.
	const FGameplayTag PhaseGroup = RuntimeTag(TEXT("Event.Atmosphere"));
	for (const TCHAR* PhaseName : { TEXT("Event.Atmosphere.Peak"), TEXT("Event.Atmosphere.BuildUp"), TEXT("Event.Atmosphere.Lull") })
	{
		const FGameplayTag Phase = RuntimeTag(PhaseName);
		if (Phase.IsValid() && PhaseGroup.IsValid())
		{
			BusHandles.Emplace(Phase, Bus->SubscribeNative(Phase, this, [WeakThis, PhaseGroup, Phase](const FEventContext&)
			{
				if (UShipLifeDirectorSubsystem* Self = WeakThis.Get())
				{
					Self->SetExclusiveState(PhaseGroup, Phase);
				}
			}));
		}
	}

	// Incidents (ShipWorld): their tags (incident, zone, severity, systems) while active.
	// Escalated changes them; Active says what was already running (level start, save restored).
	for (const TCHAR* EventName : { TEXT("Event.Incident.Triggered"), TEXT("Event.Incident.Escalated"), TEXT("Event.Incident.Active") })
	{
		const FGameplayTag Changed = RuntimeTag(EventName);
		if (Changed.IsValid())
		{
			BusHandles.Emplace(Changed, Bus->SubscribeNative(Changed, this, [WeakThis](const FEventContext& Context)
			{
				if (UShipLifeDirectorSubsystem* Self = WeakThis.Get())
				{
					Self->SetIncidentTags(Context.Name, Context.AdditionalTags);
				}
			}));
		}
	}
	const FGameplayTag IncidentEnded = RuntimeTag(TEXT("Event.Incident.Resolved"));
	if (IncidentEnded.IsValid())
	{
		BusHandles.Emplace(IncidentEnded, Bus->SubscribeNative(IncidentEnded, this, [WeakThis](const FEventContext& Context)
		{
			if (UShipLifeDirectorSubsystem* Self = WeakThis.Get())
			{
				Self->SetIncidentTags(Context.Name, FGameplayTagContainer());
			}
		}));
	}
	const FGameplayTag IncidentQuery = RuntimeTag(TEXT("Event.Incident.Query"));
	if (IncidentQuery.IsValid())
	{
		Bus->Broadcast(IncidentQuery, FEventContext::Make(IncidentQuery, nullptr));
	}
}

void UShipLifeDirectorSubsystem::SetIncidentTags(FName IncidentId, const FGameplayTagContainer& Tags)
{
	// Exactly what this incident had added goes away: its severity and systems change as it gets worse.
	FGameplayTagContainer Old;
	IncidentTags.RemoveAndCopyValue(IncidentId, Old);
	for (const FGameplayTag& Tag : Old)
	{
		RemoveStateTag(Tag);
	}
	if (!Tags.IsEmpty())
	{
		for (const FGameplayTag& Tag : Tags)
		{
			AddStateTag(Tag);
		}
		IncidentTags.Add(IncidentId, Tags);
	}
}

// --- State tags -------------------------------------------------------------------------------

void UShipLifeDirectorSubsystem::AddStateTag(FGameplayTag Tag)
{
	if (Tag.IsValid())
	{
		++StateCounts.FindOrAdd(Tag);
		StateTags.AddTag(Tag);
	}
}

void UShipLifeDirectorSubsystem::RemoveStateTag(FGameplayTag Tag)
{
	int32* Count = StateCounts.Find(Tag);
	if (!Count)
	{
		return;
	}
	if (--(*Count) <= 0)
	{
		StateCounts.Remove(Tag);
		StateTags.RemoveTag(Tag);
	}
}

void UShipLifeDirectorSubsystem::SetExclusiveState(const FGameplayTag& Group, const FGameplayTag& Value)
{
	if (const FGameplayTag* Old = ExclusiveState.Find(Group))
	{
		if (*Old == Value)
		{
			return;
		}
		if (!StateCounts.Contains(*Old))
		{
			StateTags.RemoveTag(*Old);
		}
	}
	ExclusiveState.Add(Group, Value);
	StateTags.AddTag(Value);
}

// --- Markers ----------------------------------------------------------------------------------

void UShipLifeDirectorSubsystem::RegisterMarker(AShipLifeMarker* Marker)
{
	if (Marker)
	{
		Markers.AddUnique(Marker);
	}
}

void UShipLifeDirectorSubsystem::UnregisterMarker(AShipLifeMarker* Marker)
{
	Markers.Remove(Marker);
}

APawn* UShipLifeDirectorSubsystem::GetListener(FVector& OutViewLocation, FRotator& OutViewRotation) const
{
	const UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return nullptr;
	}
	PC->GetPlayerViewPoint(OutViewLocation, OutViewRotation);
	return PC->GetPawn();
}

bool UShipLifeDirectorSubsystem::IsVisibleFrom(const FVector& Point, const FVector& ViewLocation, const FRotator& ViewRotation, const AActor* Ignore, const AActor* Ignore2) const
{
	const FVector ToPoint = (Point - ViewLocation).GetSafeNormal();
	const float HalfCone = FMath::DegreesToRadians(GetDefault<UShipLifeSettings>()->VisibleConeAngle * 0.5f);
	if (FVector::DotProduct(ToPoint, ViewRotation.Vector()) < FMath::Cos(HalfCone))
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShipLifeVisibility), false);
	Params.AddIgnoredActor(Ignore);
	Params.AddIgnoredActor(Ignore2);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, Point, ECC_Visibility, Params);
}

AShipLifeMarker* UShipLifeDirectorSubsystem::FindMarker(const UShipLifeEventDefinition& Event, const FVector& ViewLocation, const FRotator& ViewRotation, APawn* Listener) const
{
	TArray<AShipLifeMarker*> Valid;
	AShipLifeMarker* Closest = nullptr;
	float ClosestDistSq = TNumericLimits<float>::Max();
	const float MinSq = FMath::Square(Event.MinDistance);
	const float MaxSq = FMath::Square(FMath::Max(Event.MinDistance, Event.MaxDistance));

	for (const TWeakObjectPtr<AShipLifeMarker>& Weak : Markers)
	{
		AShipLifeMarker* Marker = Weak.Get();
		if (!Marker || !Marker->IsAvailable() || !Marker->MarkerTags.HasAny(Event.MarkerTags))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Marker->GetActorLocation(), ViewLocation);
		if (DistSq < MinSq || DistSq > MaxSq)
		{
			continue;
		}
		if (Event.Visibility != EShipLifeVisibility::Any)
		{
			const bool bVisible = IsVisibleFrom(Marker->GetActorLocation(), ViewLocation, ViewRotation, Listener, Marker);
			if (bVisible != (Event.Visibility == EShipLifeVisibility::Visible))
			{
				continue;
			}
		}
		Valid.Add(Marker);
		if (DistSq < ClosestDistSq)
		{
			ClosestDistSq = DistSq;
			Closest = Marker;
		}
	}
	if (Valid.Num() == 0)
	{
		return nullptr;
	}
	return Event.bPreferClosest ? Closest : Valid[FMath::RandRange(0, Valid.Num() - 1)];
}

// --- Selection --------------------------------------------------------------------------------

bool UShipLifeDirectorSubsystem::CanPlay(const UShipLifeEventDefinition& Event, FString* OutReason) const
{
	if (Event.MaxOccurrences > 0)
	{
		const UShipLifeSubsystem* Memory = GetMemory();
		if (Memory && Memory->GetOccurrences(Event.GetEventId()) >= Event.MaxOccurrences)
		{
			if (OutReason) { *OutReason = TEXT("max occurrences reached"); }
			return false;
		}
	}
	if (const double* Last = LastPlayed.Find(Event.GetEventId()))
	{
		const double Elapsed = GetWorld()->GetTimeSeconds() - *Last;
		if (Elapsed < Event.Cooldown)
		{
			if (OutReason) { *OutReason = FString::Printf(TEXT("cooldown (%.0f s left)"), Event.Cooldown - Elapsed); }
			return false;
		}
	}
	if (!Event.StateQuery.IsEmpty() && !Event.StateQuery.Matches(StateTags))
	{
		if (OutReason) { *OutReason = TEXT("ship state does not match"); }
		return false;
	}
	return true;
}

FString UShipLifeDirectorSubsystem::ExplainBlocked(const UShipLifeEventDefinition* Event) const
{
	FString Reason;
	if (Event && !CanPlay(*Event, &Reason))
	{
		return Reason;
	}
	return FString();
}

void UShipLifeDirectorSubsystem::AddEvents(const TArray<UShipLifeEventDefinition*>& InEvents)
{
	for (UShipLifeEventDefinition* Event : InEvents)
	{
		if (Event)
		{
			Events.AddUnique(Event);
		}
	}
}

void UShipLifeDirectorSubsystem::ScheduleNext()
{
	const FVector2D Interval = GetDefault<UShipLifeSettings>()->Interval;
	NextEventIn = FMath::Max(5.f, FMath::FRandRange(FMath::Min(Interval.X, Interval.Y), FMath::Max(Interval.X, Interval.Y)));
}

void UShipLifeDirectorSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bStarted || bPaused || !GetDefault<UShipLifeSettings>()->bEnabled)
	{
		return;
	}
	NextEventIn -= DeltaTime;
	if (NextEventIn <= 0.f)
	{
		const float Wait = UGameplayBeatSubsystem::GetWait(this, TEXT("Life"), TEXT("ShipLife"));
		if (Wait > 0.f)
		{
			NextEventIn = Wait;
			return;
		}
		TriggerRandomEvent();
		ScheduleNext();
	}
}

bool UShipLifeDirectorSubsystem::TriggerRandomEvent()
{
	const UShipLifeSettings* Settings = GetDefault<UShipLifeSettings>();
	if (Settings->bQuietDuringPeak)
	{
		const FGameplayTag Peak = ShipLifeDirectorPrivate::RuntimeTag(TEXT("Event.Atmosphere.Peak"));
		if (Peak.IsValid() && StateTags.HasTagExact(Peak))
		{
			return false;
		}
	}
	if (StateTags.HasAny(Settings->BlockingStateTags))
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	APawn* Listener = GetListener(ViewLocation, ViewRotation);
	if (!Listener)
	{
		return false;
	}

	TArray<UShipLifeEventDefinition*> Candidates;
	for (UShipLifeEventDefinition* Event : Events)
	{
		if (Event && !Event->bManualOnly && Event->Weight > 0.f && CanPlay(*Event, nullptr))
		{
			Candidates.Add(Event);
		}
	}

	while (Candidates.Num() > 0)
	{
		float Total = 0.f;
		for (const UShipLifeEventDefinition* Event : Candidates)
		{
			Total += Event->Weight;
		}
		float Roll = FMath::FRandRange(0.f, Total);
		int32 Index = Candidates.Num() - 1;
		for (int32 i = 0; i < Candidates.Num(); ++i)
		{
			Roll -= Candidates[i]->Weight;
			if (Roll <= 0.f)
			{
				Index = i;
				break;
			}
		}
		UShipLifeEventDefinition* Event = Candidates[Index];
		AShipLifeMarker* Marker = nullptr;
		if (!Event->MarkerTags.IsEmpty())
		{
			Marker = FindMarker(*Event, ViewLocation, ViewRotation, Listener);
			if (!Marker)
			{
				Candidates.RemoveAt(Index);
				continue;
			}
		}
		Play(*Event, Marker, Listener, ViewLocation);
		UGameplayBeatSubsystem::Report(this, TEXT("Life"), TEXT("ShipLife"));
		return true;
	}
	return false;
}

bool UShipLifeDirectorSubsystem::TriggerEvent(UShipLifeEventDefinition* Event, AShipLifeMarker* AtMarker, bool bForce)
{
	if (!Event || (!bForce && !CanPlay(*Event, nullptr)))
	{
		return false;
	}
	FVector ViewLocation;
	FRotator ViewRotation;
	APawn* Listener = GetListener(ViewLocation, ViewRotation);
	AShipLifeMarker* Marker = AtMarker;
	if (!Marker && !Event->MarkerTags.IsEmpty())
	{
		Marker = FindMarker(*Event, ViewLocation, ViewRotation, Listener);
		if (!Marker)
		{
			UE_LOG(LogShipLife, Verbose, TEXT("%s: no free marker."), *Event->GetName());
			return false;
		}
	}
	Play(*Event, Marker, Listener, ViewLocation);
	return true;
}

// --- Playing ----------------------------------------------------------------------------------

void UShipLifeDirectorSubsystem::Play(const UShipLifeEventDefinition& Event, AShipLifeMarker* Marker, APawn* Listener, const FVector& ViewLocation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (UShipLifeSubsystem* Memory = GetMemory())
	{
		Memory->AddOccurrence(Event.GetEventId());
	}
	LastPlayed.Add(Event.GetEventId(), World->GetTimeSeconds());
	if (Marker)
	{
		Marker->MarkUsed();
	}

	const FVector Location = Marker ? Marker->GetActorLocation() : (Listener ? Listener->GetActorLocation() : ViewLocation);
	UE_LOG(LogShipLife, Log, TEXT("Ship life: %s at %s"), *Event.GetName(), Marker ? *Marker->GetName() : TEXT("listener"));

	TWeakObjectPtr<AShipLifeMarker> WeakMarker(Marker);
	TWeakObjectPtr<APawn> WeakListener(Listener);
	TWeakObjectPtr<const UShipLifeEventDefinition> WeakEvent(&Event);
	TWeakObjectPtr<UWorld> WeakWorld(World);

	for (UShipLifeAction* Action : Event.Actions)
	{
		if (!Action)
		{
			continue;
		}
		TWeakObjectPtr<UShipLifeAction> WeakAction(Action);
		auto RunAction = [WeakAction, WeakMarker, WeakListener, WeakEvent, WeakWorld, Location]()
		{
			UShipLifeAction* ToRun = WeakAction.Get();
			UWorld* RunWorld = WeakWorld.Get();
			if (!ToRun || !RunWorld)
			{
				return;
			}
			FShipLifeContext Context;
			Context.Definition = const_cast<UShipLifeEventDefinition*>(WeakEvent.Get());
			Context.Marker = WeakMarker.Get();
			Context.Listener = WeakListener.Get();
			Context.Location = Context.Marker ? Context.Marker->GetActorLocation() : Location;
			ToRun->Run(RunWorld, Context);
		};
		if (Action->Delay <= 0.f)
		{
			RunAction();
		}
		else
		{
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda(RunAction), Action->Delay, false);
		}
	}

	if (UGameplayEventBus* Bus = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		FEventContext Context = FEventContext::Make(ShipLifeTags::Event_ShipLife_Triggered, Marker, Listener);
		Context.Location = Location;
		Context.Payload = const_cast<UShipLifeEventDefinition*>(&Event);
		Bus->Broadcast(ShipLifeTags::Event_ShipLife_Triggered, Context);
	}
	OnEventPlayed.Broadcast(const_cast<UShipLifeEventDefinition*>(&Event), Marker);
}

// --- Console ----------------------------------------------------------------------------------

static FAutoConsoleCommandWithWorldAndArgs GShipLifeListCommand(
	TEXT("shiplife.list"),
	TEXT("Lists the ship life events and why each cannot play now, plus the ship state tags."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const UShipLifeDirectorSubsystem* Director = World ? World->GetSubsystem<UShipLifeDirectorSubsystem>() : nullptr;
		if (!Director)
		{
			return;
		}
		UE_LOG(LogShipLife, Display, TEXT("State: %s"), *Director->GetStateTags().ToStringSimple());
		for (const UShipLifeEventDefinition* Event : Director->GetEvents())
		{
			if (Event)
			{
				const FString Blocked = Director->ExplainBlocked(Event);
				UE_LOG(LogShipLife, Display, TEXT("  %s%s: %s"), *Event->GetName(), Event->bManualOnly ? TEXT(" (manual)") : TEXT(""),
					Blocked.IsEmpty() ? TEXT("ready") : *Blocked);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipLifeTriggerCommand(
	TEXT("shiplife.trigger"),
	TEXT("shiplife.trigger <EventAssetName> [force]: plays an event now. No name = a random one."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UShipLifeDirectorSubsystem* Director = World ? World->GetSubsystem<UShipLifeDirectorSubsystem>() : nullptr;
		if (!Director)
		{
			return;
		}
		if (Args.Num() == 0)
		{
			UE_LOG(LogShipLife, Display, TEXT("Random event: %s"), Director->TriggerRandomEvent() ? TEXT("played") : TEXT("none possible"));
			return;
		}
		const bool bForce = Args.Num() > 1 && Args[1].Equals(TEXT("force"), ESearchCase::IgnoreCase);
		for (UShipLifeEventDefinition* Event : Director->GetEvents())
		{
			if (Event && Event->GetName().Equals(Args[0], ESearchCase::IgnoreCase))
			{
				const bool bPlayed = Director->TriggerEvent(Event, nullptr, bForce);
				UE_LOG(LogShipLife, Display, TEXT("%s: %s"), *Event->GetName(), bPlayed ? TEXT("played") : *FString::Printf(TEXT("not played (%s)"), *Director->ExplainBlocked(Event)));
				return;
			}
		}
		UE_LOG(LogShipLife, Warning, TEXT("No ship life event named %s (see shiplife.list)."), *Args[0]);
	}));

static FAutoConsoleCommandWithWorldAndArgs GShipLifeStateCommand(
	TEXT("shiplife.state"),
	TEXT("shiplife.state <+Tag|-Tag>: adds or removes a ship state tag (test state queries)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UShipLifeDirectorSubsystem* Director = World ? World->GetSubsystem<UShipLifeDirectorSubsystem>() : nullptr;
		if (!Director || Args.Num() == 0 || Args[0].Len() < 2)
		{
			return;
		}
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Args[0].Mid(1)), false);
		if (!Tag.IsValid())
		{
			UE_LOG(LogShipLife, Warning, TEXT("Unknown tag %s."), *Args[0].Mid(1));
			return;
		}
		if (Args[0][0] == TEXT('-'))
		{
			Director->RemoveStateTag(Tag);
		}
		else
		{
			Director->AddStateTag(Tag);
		}
		UE_LOG(LogShipLife, Display, TEXT("State: %s"), *Director->GetStateTags().ToStringSimple());
	}));
