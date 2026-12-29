#include "CrewRelaySubsystem.h"

#include "BodyCarrierComponent.h"
#include "BodyRagdoll.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PostProcessComponent.h"
#include "CrewMemberComponent.h"
#include "CrewRelayStart.h"
#include "CrewRosterProvider.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NativeGameplayTags.h"
#include "PlayerRecoveryModule.h"
#include "PlayerRecoverySettings.h"
#include "RecoveryPoint.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_MemberDown, "Event.Crew.MemberDown", "A controlled crew member went down; the body stays (Name = CrewId, Sender = body).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_Relay, "Event.Crew.Relay", "The player took over another crew member (Name = new CrewId, Sender = new pawn).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_MemberRecovered, "Event.Crew.MemberRecovered", "A downed crew member was brought to a recovery point (Name = CrewId, Sender = body).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Crew_BodyRestored, "Event.Crew.BodyRestored", "The body of a downed crew member was put back by a loaded save (Name = CrewId, Sender = body).");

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
		World->GetTimerManager().ClearTimer(ForgetTimer);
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
		return ICrewRosterProvider::Execute_GetNextRelayMember(RosterProvider, ExcludedCrewId, OutCrewId, OutPawnClass, OutDisplayName);
	}
	for (const FCrewRelayFallbackMember& Entry : GetDefault<UPlayerRecoverySettings>()->FallbackRoster)
	{
		if (Entry.CrewId.IsNone() || Entry.CrewId == ExcludedCrewId || DownCrewIds.Contains(Entry.CrewId))
		{
			continue;
		}
		OutCrewId = Entry.CrewId;
		OutPawnClass = Entry.PawnClass.LoadSynchronous();
		OutDisplayName = Entry.DisplayName;
		return true;
	}
	return false;
}

bool UCrewRelaySubsystem::IsRelayAllowed() const
{
	const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
	return Settings->bCrewRelayEnabled && (!Settings->bRelayOnlyWhenAllowed || !AllowReasons.IsEmpty());
}

bool UCrewRelaySubsystem::CanRelay(APawn* DownPawn) const
{
	if (!IsRelayAllowed() || bRelayInProgress || !DownPawn)
	{
		return false;
	}
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(DownPawn);
	FName CrewId;
	TSubclassOf<APawn> PawnClass;
	FText DisplayName;
	return PickNextMember(Crew && !Crew->CrewId.IsNone() ? Crew->CrewId : GetControlledCrewId(), CrewId, PawnClass, DisplayName);
}

FName UCrewRelaySubsystem::GetControlledCrewId() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const UCrewMemberComponent* Crew = PC ? UCrewMemberComponent::Find(PC->GetPawn()) : nullptr;
	return Crew && !Crew->CrewId.IsNone() ? Crew->CrewId : GetDefault<UPlayerRecoverySettings>()->StartingCrewId;
}

UCrewMemberComponent* UCrewRelaySubsystem::EnsureCrewMember(APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Pawn);
	if (!Crew)
	{
		Crew = NewObject<UCrewMemberComponent>(Pawn, TEXT("CrewMemberAuto"));
		Crew->RegisterComponent();
	}
	if (Crew->CrewId.IsNone())
	{
		const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
		Crew->CrewId = Settings->StartingCrewId;
		if (Crew->DisplayName.IsEmpty())
		{
			Crew->DisplayName = Settings->StartingCrewName.IsEmpty() ? FText::FromName(Crew->CrewId) : Settings->StartingCrewName;
		}
	}
	return Crew;
}

bool UCrewRelaySubsystem::HandlePlayerDown(APawn* DownPawn)
{
	UWorld* World = GetWorld();
	if (!World || !DownPawn)
	{
		return false;
	}
	const UCrewMemberComponent* AlreadyDown = UCrewMemberComponent::Find(DownPawn);
	if (bRelayInProgress || (AlreadyDown && AlreadyDown->IsDown()))
	{
		return true; // a corpse hit again, or dying twice during the fade
	}
	APlayerController* PC = Cast<APlayerController>(DownPawn->GetController());
	if (!PC || !IsRelayAllowed())
	{
		return false;
	}

	UCrewMemberComponent* DownCrew = EnsureCrewMember(DownPawn);
	RelayDownCrewId = DownCrew->CrewId;
	RelayPawnClass = nullptr;
	if (!PickNextMember(RelayDownCrewId, RelayCrewId, RelayPawnClass, RelayDisplayName))
	{
		UE_LOG(LogPlayerRecovery, Log, TEXT("Crew relay: %s down, nobody left to take over."), *RelayDownCrewId.ToString());
		OnNobodyLeft.Broadcast(RelayDownCrewId, DownCrew->DisplayName);
		return false;
	}
	if (!RelayPawnClass)
	{
		RelayPawnClass = DownPawn->GetClass();
	}
	if (RelayDisplayName.IsEmpty())
	{
		RelayDisplayName = FText::FromName(RelayCrewId);
	}

	// A body being carried falls where its carrier fell.
	if (UBodyCarrierComponent* Carrier = DownPawn->FindComponentByClass<UBodyCarrierComponent>())
	{
		Carrier->ReleaseBody();
	}

	bRelayInProgress = true;
	RelayController = PC;
	DownCrew->MarkDown();
	StopBody(DownPawn);
	if (!RelayDownCrewId.IsNone())
	{
		DownCrewIds.Add(RelayDownCrewId);
	}
	DownedBodies.Add(DownPawn);
	OnBodyAdded.Broadcast(DownPawn, false);
	if (RosterProvider && !RelayDownCrewId.IsNone())
	{
		ICrewRosterProvider::Execute_NotifyMemberDown(RosterProvider, RelayDownCrewId, DownPawn->GetActorLocation());
	}
	Publish(TAG_Event_Crew_MemberDown, DownPawn, RelayDownCrewId);
	UE_LOG(LogPlayerRecovery, Log, TEXT("Crew relay: %s down, %s takes over."), *RelayDownCrewId.ToString(), *RelayCrewId.ToString());

	RelayDownName = DownCrew->DisplayName;
	const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
	SetInputBlocked(PC, true);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, Settings->RelayFadeOutTime, FLinearColor::Black, false, true);
	}
	if (ShowChoice.IsBound() && RosterProvider)
	{
		World->GetTimerManager().SetTimer(RelayTimer, FTimerDelegate::CreateUObject(this, &UCrewRelaySubsystem::OfferChoice), FMath::Max(0.01f, Settings->RelayFadeOutTime), false);
	}
	else
	{
		AnnounceRelay(Settings->RelayFadeOutTime + Settings->RelayBlackScreenTime);
	}
	return true;
}

void UCrewRelaySubsystem::AnnounceRelay(float Seconds)
{
	OnRelayStarted.Broadcast(RelayDownCrewId, RelayDownName, RelayCrewId, RelayDisplayName);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(RelayTimer, FTimerDelegate::CreateUObject(this, &UCrewRelaySubsystem::FinishRelay), FMath::Max(0.01f, Seconds), false);
	}
}

void UCrewRelaySubsystem::OfferChoice()
{
	const UPlayerRecoverySettings* Settings = GetDefault<UPlayerRecoverySettings>();
	TArray<FCrewRelayCandidate> Candidates;
	if (RosterProvider)
	{
		ICrewRosterProvider::Execute_GetRelayCandidates(RosterProvider, RelayDownCrewId, Candidates);
	}
	bChoosing = Candidates.Num() > 1 && ShowChoice.IsBound();
	if (bChoosing && ShowChoice.Execute(Candidates, Settings->RelayChoiceTime))
	{
		// Nobody answers: the one already picked goes.
		GetWorld()->GetTimerManager().SetTimer(RelayTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ChooseRelay(RelayCrewId); }), FMath::Max(1.f, Settings->RelayChoiceTime), false);
		return;
	}
	bChoosing = false;
	AnnounceRelay(Settings->RelayBlackScreenTime);
}

void UCrewRelaySubsystem::ChooseRelay(FName CrewId)
{
	if (!bChoosing || !bRelayInProgress)
	{
		return;
	}
	bChoosing = false;
	// Things go on while the player thinks: whoever was chosen may not be able to go any more.
	TArray<FCrewRelayCandidate> Candidates;
	if (RosterProvider)
	{
		ICrewRosterProvider::Execute_GetRelayCandidates(RosterProvider, RelayDownCrewId, Candidates);
	}
	const FCrewRelayCandidate* Chosen = Candidates.FindByPredicate([CrewId](const FCrewRelayCandidate& Candidate) { return Candidate.CrewId == CrewId; });
	if (!Chosen && Candidates.Num() > 0)
	{
		Chosen = &Candidates[0];
	}
	if (Chosen)
	{
		const APlayerController* PC = RelayController.Get();
		RelayCrewId = Chosen->CrewId;
		RelayDisplayName = Chosen->DisplayName.IsEmpty() ? FText::FromName(Chosen->CrewId) : Chosen->DisplayName;
		if (Chosen->PawnClass)
		{
			RelayPawnClass = Chosen->PawnClass;
		}
		else if (PC && PC->GetPawn())
		{
			RelayPawnClass = PC->GetPawn()->GetClass();
		}
	}
	AnnounceRelay(GetDefault<UPlayerRecoverySettings>()->RelayBlackScreenTime);
}

void UCrewRelaySubsystem::FinishRelay()
{
	UWorld* World = GetWorld();
	APlayerController* PC = RelayController.Get();
	bRelayInProgress = false;
	bChoosing = false;
	if (!World || !PC || !RelayPawnClass)
	{
		if (PC)
		{
			SetInputBlocked(PC, false);
		}
		return;
	}

	// Whatever the death animation did, what stays is a body on the floor.
	BodyCarry::LayDown(FindBody(RelayDownCrewId));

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
		Crew = NewObject<UCrewMemberComponent>(NewPawn, TEXT("CrewMemberAuto"));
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
	RemoveBody(Body);

	if (RosterProvider && !CrewId.IsNone())
	{
		ICrewRosterProvider::Execute_NotifyMemberRecovered(RosterProvider, CrewId);
	}
	UE_LOG(LogPlayerRecovery, Log, TEXT("Crew relay: %s brought back to %s."), *CrewId.ToString(), *GetNameSafe(Point));
	OnBodyRecovered.Broadcast(CrewId, Crew->DisplayName, Point);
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

void UCrewRelaySubsystem::StopBody(AActor* Body) const
{
	TInlineComponentArray<UActorComponent*> Components(Body);
	for (UActorComponent* Component : Components)
	{
		// The post process of the wounded would stay on the next one's screen.
		if (UPostProcessComponent* PostProcess = Cast<UPostProcessComponent>(Component))
		{
			PostProcess->bEnabled = false;
		}
		// Scene components go on: the mesh ragdolls, the flashlight stays lit (it shows where the body is).
		else if (Component && !Component->IsA<USceneComponent>())
		{
			Component->Deactivate();
			Component->SetComponentTickEnabled(false);
		}
	}
}

float UCrewRelaySubsystem::GetMemberHealth01(FName CrewId) const
{
	const float Health = RosterProvider ? ICrewRosterProvider::Execute_GetMemberHealth01(RosterProvider, CrewId) : 1.f;
	return Health > 0.f ? FMath::Min(Health, 1.f) : 1.f; // 0 = not implemented by a Blueprint roster
}

AActor* UCrewRelaySubsystem::FindBody(FName CrewId) const
{
	for (const TWeakObjectPtr<AActor>& Weak : DownedBodies)
	{
		const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Weak.Get());
		if (Crew && Crew->CrewId == CrewId)
		{
			return Weak.Get();
		}
	}
	return nullptr;
}

void UCrewRelaySubsystem::RemoveBody(AActor* Body)
{
	DownedBodies.RemoveAll([Body](const TWeakObjectPtr<AActor>& Weak) { return !Weak.IsValid() || Weak.Get() == Body; });
}

FName UCrewRelaySubsystem::GetLevelName() const
{
	return FName(*UGameplayStatics::GetCurrentLevelName(this, /*bRemovePrefixString*/ true));
}

void UCrewRelaySubsystem::ForgetBody(FName CrewId)
{
	if (CrewId.IsNone())
	{
		return;
	}
	DownCrewIds.Remove(CrewId);
	OtherLevelBodies.RemoveAll([CrewId](const FCrewBodySaveData& Body) { return Body.CrewId == CrewId; });
	if (FindBody(CrewId))
	{
		BodiesToForget.Add(CrewId);
		TryForgetBodies();
	}
}

void UCrewRelaySubsystem::TryForgetBodies()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (auto It = BodiesToForget.CreateIterator(); It; ++It)
	{
		AActor* Body = FindBody(*It);
		const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
		if (Crew && (Crew->IsBeingCarried() || Body->WasRecentlyRendered(1.f)))
		{
			continue; // later
		}
		if (Body)
		{
			RemoveBody(Body);
			Body->Destroy();
		}
		It.RemoveCurrent();
	}
	if (BodiesToForget.IsEmpty())
	{
		World->GetTimerManager().ClearTimer(ForgetTimer);
	}
	else if (!World->GetTimerManager().IsTimerActive(ForgetTimer))
	{
		World->GetTimerManager().SetTimer(ForgetTimer, FTimerDelegate::CreateUObject(this, &UCrewRelaySubsystem::TryForgetBodies), 5.f, true);
	}
}

FCrewRelaySaveData UCrewRelaySubsystem::GetSaveData() const
{
	FCrewRelaySaveData Data;
	Data.Bodies = OtherLevelBodies;

	// Mid-relay, the save already belongs to the one taking over.
	Data.ControlledCrewId = bRelayInProgress ? RelayCrewId : GetControlledCrewId();
	if (bRelayInProgress)
	{
		Data.ControlledName = RelayDisplayName;
	}
	else if (const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(PC->GetPawn()))
		{
			Data.ControlledName = Crew->DisplayName;
		}
	}

	const FName Level = GetLevelName();
	for (const TWeakObjectPtr<AActor>& Weak : DownedBodies)
	{
		const AActor* Body = Weak.Get();
		const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
		if (!Crew || !Crew->IsDown() || BodiesToForget.Contains(Crew->CrewId))
		{
			continue;
		}
		FCrewBodySaveData& Saved = Data.Bodies.AddDefaulted_GetRef();
		Saved.CrewId = Crew->CrewId;
		Saved.DisplayName = Crew->DisplayName;
		Saved.PawnClass = Body->GetClass();
		// On the floor: a ragdoll already is, an actor's root is at the middle of its capsule.
		FVector Location = Crew->GetBodyLocation();
		const AActor* Standing = Crew->GetCarrier() ? Crew->GetCarrier() : Body;
		if (Standing->GetActorLocation().Equals(Location))
		{
			Location.Z -= Standing->GetSimpleCollisionHalfHeight();
		}
		Saved.Transform = FTransform(FRotator(0.f, Body->GetActorRotation().Yaw, 0.f), Location);
		Saved.Level = Level;
	}
	return Data;
}

void UCrewRelaySubsystem::RestoreSaveData(const FCrewRelaySaveData& Data)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// A relay running when the save is loaded is called off: the save says who is controlled.
	APlayerController* PC = World->GetFirstPlayerController();
	if (bRelayInProgress)
	{
		World->GetTimerManager().ClearTimer(RelayTimer);
		FinishRelay();
	}
	APawn* Controlled = PC ? PC->GetPawn() : nullptr;
	if (UBodyCarrierComponent* Carrier = Controlled ? Controlled->FindComponentByClass<UBodyCarrierComponent>() : nullptr)
	{
		Carrier->ReleaseBody();
	}
	if (Controlled && !Data.ControlledCrewId.IsNone())
	{
		UCrewMemberComponent* Crew = EnsureCrewMember(Controlled);
		Crew->CrewId = Data.ControlledCrewId;
		Crew->DisplayName = Data.ControlledName.IsEmpty() ? FText::FromName(Data.ControlledCrewId) : Data.ControlledName;
		if (RosterProvider)
		{
			ICrewRosterProvider::Execute_NotifyMemberTookOver(RosterProvider, Data.ControlledCrewId);
		}
	}

	const FName Level = GetLevelName();
	BodiesToForget.Reset();
	DownCrewIds.Reset();
	OtherLevelBodies.Reset();

	// Bodies fallen since that save.
	for (AActor* Body : GetDownedBodies())
	{
		const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
		const bool bSaved = Crew && Data.Bodies.ContainsByPredicate([Crew, Level](const FCrewBodySaveData& Saved)
		{
			return Saved.CrewId == Crew->CrewId && Saved.Level == Level;
		});
		if (!bSaved && Body != Controlled)
		{
			RemoveBody(Body);
			Body->Destroy();
		}
	}

	for (const FCrewBodySaveData& Saved : Data.Bodies)
	{
		if (!Saved.CrewId.IsNone())
		{
			DownCrewIds.Add(Saved.CrewId);
		}
		if (Saved.Level != Level)
		{
			OtherLevelBodies.Add(Saved);
			continue;
		}
		AActor* Body = FindBody(Saved.CrewId);
		if (Body)
		{
			BodyCarry::FreezeRagdoll(Body);
			Body->TeleportTo(Saved.Transform.GetLocation() + FVector(0.f, 0.f, Body->GetSimpleCollisionHalfHeight()), Saved.Transform.Rotator(), false, true);
			BodyCarry::LayDown(Body);
		}
		else
		{
			Body = SpawnBody(Saved);
		}
		if (Body)
		{
			OnBodyAdded.Broadcast(Body, true);
			Publish(TAG_Event_Crew_BodyRestored, Body, Saved.CrewId);
		}
	}
}

AActor* UCrewRelaySubsystem::SpawnBody(const FCrewBodySaveData& Data)
{
	UWorld* World = GetWorld();
	UClass* PawnClass = Data.PawnClass.LoadSynchronous();
	if (!World || !PawnClass)
	{
		UE_LOG(LogPlayerRecovery, Warning, TEXT("Crew relay: no pawn class for the body of %s."), *Data.CrewId.ToString());
		return nullptr;
	}
	// The saved place is on the floor, the actor's root is at the middle of its capsule.
	FTransform Where = Data.Transform;
	if (const ACharacter* Defaults = Cast<ACharacter>(PawnClass->GetDefaultObject()))
	{
		Where.AddToTranslation(FVector(0.f, 0.f, Defaults->GetDefaultHalfHeight()));
	}
	APawn* Body = World->SpawnActorDeferred<APawn>(PawnClass, Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Body)
	{
		return nullptr;
	}
	// A body has no mind and takes no player.
	Body->AutoPossessPlayer = EAutoReceiveInput::Disabled;
	Body->AutoPossessAI = EAutoPossessAI::Disabled;
	Body->FinishSpawning(Where);

	UCrewMemberComponent* Crew = EnsureCrewMember(Body);
	Crew->CrewId = Data.CrewId;
	Crew->DisplayName = Data.DisplayName;
	Crew->MarkDown();
	StopBody(Body);
	BodyCarry::LayDown(Body);
	DownedBodies.Add(Body);
	return Body;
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
	// Everything else too (use, fire, inventory): the player controller reads the input itself.
	if (bBlocked)
	{
		PC->DisableInput(PC);
	}
	else
	{
		PC->EnableInput(PC);
	}
}
