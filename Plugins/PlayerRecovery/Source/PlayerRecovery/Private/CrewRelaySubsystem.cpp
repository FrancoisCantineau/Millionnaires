#include "CrewRelaySubsystem.h"

#include "BodyCarrierComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CrewMemberComponent.h"
#include "CrewRelayStart.h"
#include "CrewRosterProvider.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "NativeGameplayTags.h"
#include "PlayerRecoveryModule.h"
#include "PlayerRecoverySettings.h"
#include "RecoveryPoint.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_MemberDown, "Event.Crew.MemberDown", "A controlled crew member went down; the body stays (Name = CrewId, Sender = body).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_Relay, "Event.Crew.Relay", "The player took over another crew member (Name = new CrewId, Sender = new pawn).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_MemberRecovered, "Event.Crew.MemberRecovered", "A downed crew member was brought to a recovery point (Name = CrewId, Sender = body).");

UCrewRelaySubsystem* UCrewRelaySubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCrewRelaySubsystem>() : nullptr;
}

bool UCrewRelaySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UCrewRelaySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
	UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld);
	if (!Bus || !Settings->bCrewRelayEnabled || !Settings->bRelayOnlyWhenAllowed)
	{
		return;
	}
	TWeakObjectPtr<UCrewRelaySubsystem> WeakThis(this);
	auto Subscribe = [this, Bus, WeakThis](const FGameplayTagContainer& Tags, bool bAllow)
	{
		for (const FGameplayTag& Tag : Tags)
		{
			EventSubscriptions.Emplace(Tag, Bus->SubscribeNative(Tag, this, [WeakThis, bAllow](const FEventContext&)
			{
				if (UCrewRelaySubsystem* Self = WeakThis.Get())
				{
					Self->SetRelayAllowed(TEXT("Events"), bAllow);
				}
			}));
		}
	};
	Subscribe(Settings->RelayStartEvents, true);
	Subscribe(Settings->RelayEndEvents, false);
}

void UCrewRelaySubsystem::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : EventSubscriptions)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	EventSubscriptions.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RelayTimer);
	}
	Super::Deinitialize();
}

void UCrewRelaySubsystem::SetRosterProvider(UObject* Provider)
{
	if (Provider && !Provider->Implements<UCrewRosterProvider>())
	{
		UE_LOG(LogPlayerRecovery, Warning, TEXT("%s does not implement ICrewRosterProvider."), *Provider->GetName());
		return;
	}
	RosterProvider = Provider;
}

void UCrewRelaySubsystem::SetRelayAllowed(FName Reason, bool bAllowed)
{
	if (bAllowed)
	{
		AllowReasons.Add(Reason);
	}
	else
	{
		AllowReasons.Remove(Reason);
	}
}

bool UCrewRelaySubsystem::PickNextMember(FName ExcludedCrewId, FName& OutCrewId, TSubclassOf<APawn>& OutPawnClass, FText& OutDisplayName) const
{
	if (RosterProvider)
	{
		return ICrewRosterProvider::Execute_GetNextRelayMember(RosterProvider, ExcludedCrewId, OutCrewId, OutPawnClass, OutDisplayName)
			&& OutPawnClass != nullptr;
	}
	for (const FCrewRelayFallbackMember& Entry : GetDefault<UPlayerRecoverySettings>()->FallbackRoster)
	{
		if (Entry.CrewId.IsNone() || Entry.CrewId == ExcludedCrewId || DownCrewIds.Contains(Entry.CrewId))
		{
			continue;
		}
		UClass* PawnClass = Entry.PawnClass.LoadSynchronous();
		if (!PawnClass)
		{
			continue;
		}
		OutCrewId = Entry.CrewId;
		OutPawnClass = PawnClass;
		OutDisplayName = Entry.DisplayName;
		return true;
	}
	return false;
}

bool UCrewRelaySubsystem::CanRelay(APawn* DownPawn) const
{
	const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
	if (!Settings->bCrewRelayEnabled || bRelayInProgress || !DownPawn)
	{
		return false;
	}
	if (Settings->bRelayOnlyWhenAllowed && AllowReasons.IsEmpty())
	{
		return false;
	}
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(DownPawn);
	FName CrewId;
	TSubclassOf<APawn> PawnClass;
	FText DisplayName;
	return PickNextMember(Crew ? Crew->CrewId : NAME_None, CrewId, PawnClass, DisplayName);
}

bool UCrewRelaySubsystem::HandlePlayerDown(APawn* DownPawn)
{
	UWorld* World = GetWorld();
	APlayerController* PC = DownPawn ? Cast<APlayerController>(DownPawn->GetController()) : nullptr;
	if (!World || !PC || !CanRelay(DownPawn))
	{
		return false;
	}

	UCrewMemberComponent* DownCrew = UCrewMemberComponent::Find(DownPawn);
	RelayDownCrewId = DownCrew ? DownCrew->CrewId : NAME_None;
	if (!PickNextMember(RelayDownCrewId, RelayCrewId, RelayPawnClass, RelayDisplayName))
	{
		return false;
	}

	// A body being carried falls where its carrier fell.
	if (UBodyCarrierComponent* Carrier = DownPawn->FindComponentByClass<UBodyCarrierComponent>())
	{
		Carrier->DropBody();
	}

	bRelayInProgress = true;
	RelayController = PC;
	if (DownCrew)
	{
		DownCrew->MarkDown();
	}
	if (!RelayDownCrewId.IsNone())
	{
		DownCrewIds.Add(RelayDownCrewId);
	}
	DownedBodies.Add(DownPawn);
	if (RosterProvider && !RelayDownCrewId.IsNone())
	{
		ICrewRosterProvider::Execute_NotifyMemberDown(RosterProvider, RelayDownCrewId, DownPawn->GetActorLocation());
	}
	Publish(TAG_Event_Crew_MemberDown, DownPawn, RelayDownCrewId);
	UE_LOG(LogPlayerRecovery, Log, TEXT("Crew relay: %s down, %s takes over."), *RelayDownCrewId.ToString(), *RelayCrewId.ToString());

	const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
	SetInputBlocked(PC, true);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, Settings->RelayFadeOutTime, FLinearColor::Black, false, true);
	}
	World->GetTimerManager().SetTimer(RelayTimer, FTimerDelegate::CreateUObject(this, &UCrewRelaySubsystem::FinishRelay),
		FMath::Max(0.01f, Settings->RelayFadeOutTime + Settings->RelayBlackScreenTime), false);
	return true;
}

void UCrewRelaySubsystem::FinishRelay()
{
	UWorld* World = GetWorld();
	APlayerController* PC = RelayController.Get();
	bRelayInProgress = false;
	if (!World || !PC || !RelayPawnClass)
	{
		return;
	}

	// Start point: relay start, else a player start.
	FTransform SpawnTransform = FTransform::Identity;
	if (const ACrewRelayStart* Start = ACrewRelayStart::FindBest(this))
	{
		SpawnTransform = Start->GetActorTransform();
	}
	else if (AGameModeBase* GameMode = World->GetAuthGameMode())
	{
		if (const AActor* PlayerStart = GameMode->FindPlayerStart(PC))
		{
			SpawnTransform = PlayerStart->GetActorTransform();
		}
	}
	FRotator Rotation = SpawnTransform.Rotator();
	Rotation.Pitch = 0.f;
	Rotation.Roll = 0.f;
	SpawnTransform.SetRotation(Rotation.Quaternion());
	SpawnTransform.SetScale3D(FVector::OneVector);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	APawn* NewPawn = World->SpawnActor<APawn>(RelayPawnClass, SpawnTransform, Params);
	if (!NewPawn)
	{
		UE_LOG(LogPlayerRecovery, Error, TEXT("Crew relay: could not spawn %s."), *GetNameSafe(RelayPawnClass));
		SetInputBlocked(PC, false);
		return;
	}

	UCrewMemberComponent* Crew = UCrewMemberComponent::Find(NewPawn);
	if (!Crew)
	{
		Crew = NewObject<UCrewMemberComponent>(NewPawn, TEXT("CrewMember"));
		Crew->RegisterComponent();
	}
	Crew->CrewId = RelayCrewId;
	Crew->DisplayName = RelayDisplayName;

	SetInputBlocked(PC, false);
	PC->UnPossess();
	PC->Possess(NewPawn);
	PC->SetControlRotation(Rotation);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, GetDefault<UPlayerRecoverySettings>()->RelayFadeInTime, FLinearColor::Black, false, false);
	}

	if (RosterProvider)
	{
		ICrewRosterProvider::Execute_NotifyMemberTookOver(RosterProvider, RelayCrewId);
	}
	OnCrewRelay.Broadcast(RelayDownCrewId, RelayCrewId);
	Publish(TAG_Event_Crew_Relay, NewPawn, RelayCrewId);
}

bool UCrewRelaySubsystem::RecoverBody(AActor* Body, ARecoveryPoint* Point)
{
	UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
	if (!Crew || !Crew->IsDown())
	{
		return false;
	}
	const FName CrewId = Crew->CrewId;
	Crew->MarkRecovered();
	DownCrewIds.Remove(CrewId);
	DownedBodies.RemoveAll([Body](const TWeakObjectPtr<AActor>& Weak) { return !Weak.IsValid() || Weak.Get() == Body; });

	if (RosterProvider && !CrewId.IsNone())
	{
		ICrewRosterProvider::Execute_NotifyMemberRecovered(RosterProvider, CrewId);
	}
	UE_LOG(LogPlayerRecovery, Log, TEXT("Crew relay: %s brought back to %s."), *CrewId.ToString(), *GetNameSafe(Point));
	OnBodyRecovered.Broadcast(CrewId, Point);
	if (Point)
	{
		Point->OnSomeoneRecovered(Body);
	}
	Publish(TAG_Event_Crew_MemberRecovered, Body, CrewId);

	if (GetDefault<UPlayerRecoverySettings>()->bDestroyRecoveredBodies)
	{
		Body->Destroy();
	}
	return true;
}

TArray<AActor*> UCrewRelaySubsystem::GetDownedBodies() const
{
	TArray<AActor*> Result;
	for (const TWeakObjectPtr<AActor>& Weak : DownedBodies)
	{
		if (AActor* Body = Weak.Get())
		{
			Result.Add(Body);
		}
	}
	return Result;
}

void UCrewRelaySubsystem::Publish(const FGameplayTag& Tag, AActor* Sender, FName Name) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->PublishEventWithDetails(Tag, Sender, FGameplayTagContainer(), 0.f, Name, Sender);
	}
}

void UCrewRelaySubsystem::SetInputBlocked(APlayerController* PC, bool bBlocked) const
{
	if (!PC)
	{
		return;
	}
	PC->SetIgnoreMoveInput(bBlocked);
	PC->SetIgnoreLookInput(bBlocked);
}
