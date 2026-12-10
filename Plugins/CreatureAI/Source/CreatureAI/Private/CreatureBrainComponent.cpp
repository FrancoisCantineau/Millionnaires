#include "CreatureBrainComponent.h"
#include "CreatureAIModule.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBehavior.h"
#include "CreatureComponent.h"
#include "CreaturePerceptionLibrary.h"
#include "CreatureSpotFinder.h"
#include "CreatureTerritoryVolume.h"
#include "Director/CreatureDirectorSubsystem.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "LightSenseLibrary.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Sound/SoundBase.h"

static TAutoConsoleVariable<int32> CVarCreatureDebug(
	TEXT("creature.Debug"),
	0,
	TEXT("1: draws every creature's running behaviour and what it knows. 2: also the behaviour scores."),
	ECVF_Cheat);

UCreatureBrainComponent::UCreatureBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

AAIController* UCreatureBrainComponent::GetAIController() const
{
	return Cast<AAIController>(GetOwner());
}

APawn* UCreatureBrainComponent::GetPawn() const
{
	const AAIController* AI = GetAIController();
	return AI ? AI->GetPawn() : nullptr;
}

UCreatureComponent* UCreatureBrainComponent::GetCreatureComponent() const
{
	return UCreatureComponent::FindCreatureComponent(GetPawn());
}

ACreatureTerritoryVolume* UCreatureBrainComponent::GetTerritory() const
{
	const UCreatureComponent* Creature = GetCreatureComponent();
	return Creature ? Creature->Territory.Get() : nullptr;
}

UCreatureBehavior* UCreatureBrainComponent::FindBehavior(TSubclassOf<UCreatureBehavior> BehaviorClass) const
{
	for (UCreatureBehavior* Behavior : Behaviors)
	{
		if (Behavior && (!BehaviorClass || Behavior->IsA(BehaviorClass)))
		{
			return Behavior;
		}
	}
	return nullptr;
}

// --- Lifecycle -------------------------------------------------------------------------------

void UCreatureBrainComponent::StartBrain(UCreatureArchetype* InArchetype)
{
	StopBrain();
	if (!InArchetype)
	{
		return;
	}

	Archetype = InArchetype;
	Knowledge = FCreatureKnowledge();
	StateTags.Reset();
	ThinkAccumulator = 0.0f;
	MoodTimer = 0.0f;
	TargetLightTimer = 0.0f;
	bHasPerceivedTarget = false;

	Behaviors.Reset();
	for (const UCreatureBehavior* Template : Archetype->Behaviors)
	{
		if (!Template)
		{
			continue;
		}
		UCreatureBehavior* Copy = DuplicateObject<UCreatureBehavior>(Template, this);
		Copy->Brain = this;
		Behaviors.Add(Copy);
	}
	RerollMoods();

	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->RegisterBrain(this);
	}

	SetComponentTickEnabled(true);
	UE_LOG(LogCreatureAI, Log, TEXT("%s: brain started with %s (%d behaviours)."),
		*GetNameSafe(GetPawn()), *Archetype->GetName(), Behaviors.Num());
}

void UCreatureBrainComponent::StopBrain()
{
	if (!Archetype)
	{
		return;
	}

	SwitchTo(nullptr);
	SetPoseFrozen(false);
	SetFaceFocusWhileMoving(false);

	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->ReleaseAllTokens(this);
		Director->UnregisterBrain(this);
	}
	HeldTokens.Reset();

	Behaviors.Reset();
	Archetype = nullptr;
	SetComponentTickEnabled(false);
}

void UCreatureBrainComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopBrain();
	Super::EndPlay(EndPlayReason);
}

void UCreatureBrainComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!Archetype || !GetPawn())
	{
		return;
	}

	ThinkAccumulator += DeltaTime;
	if (ThinkAccumulator >= Archetype->ThinkInterval)
	{
		const float Elapsed = ThinkAccumulator;
		ThinkAccumulator = 0.0f;
		Think(Elapsed);
	}

	if (CurrentBehavior)
	{
		CurrentBehavior->ActiveTime += DeltaTime;
		CurrentBehavior->OnTick(DeltaTime);
	}
}

// --- Thinking --------------------------------------------------------------------------------

void UCreatureBrainComponent::Think(float DeltaSinceLastThink)
{
	UpdateKnowledge(DeltaSinceLastThink);

	MoodTimer += DeltaSinceLastThink;
	if (MoodTimer >= Archetype->MoodPeriod)
	{
		MoodTimer = 0.0f;
		RerollMoods();
	}

	for (UCreatureBehavior* Behavior : Behaviors)
	{
		if (Behavior && Behavior->bEnabled && Behavior->bPassive)
		{
			Behavior->OnThink(Knowledge);
		}
	}

	SelectBehavior();

	if (CurrentBehavior)
	{
		CurrentBehavior->OnThink(Knowledge);
	}

#if ENABLE_DRAW_DEBUG
	if (CVarCreatureDebug.GetValueOnGameThread() > 0)
	{
		DrawDebug();
	}
#endif
}

void UCreatureBrainComponent::RerollMoods()
{
	for (UCreatureBehavior* Behavior : Behaviors)
	{
		if (Behavior)
		{
			Behavior->Mood = 1.0f + Behavior->MoodJitter * FMath::FRandRange(-1.0f, 1.0f);
		}
	}
}

APawn* UCreatureBrainComponent::FindTarget() const
{
	const UWorld* World = GetWorld();
	const APawn* Self = GetPawn();
	if (!World || !Self)
	{
		return nullptr;
	}

	APawn* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Pawn->GetActorLocation(), Self->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Pawn;
		}
	}
	return Best;
}

void UCreatureBrainComponent::UpdateKnowledge(float DeltaTime)
{
	APawn* Self = GetPawn();
	AAIController* AI = GetAIController();
	if (!Self || !AI)
	{
		return;
	}

	const FCreatureSenses& Senses = Archetype->Senses;
	const bool bWasKnown = Knowledge.bTargetKnown;
	const bool bWasSeen = Knowledge.bSeenByTarget;

	Knowledge.TimeSinceTargetPerceived += DeltaTime;
	Knowledge.TimeSinceNoise += DeltaTime;
	Knowledge.TimeSinceSeenByTarget += DeltaTime;
	Knowledge.SelfIlluminance = ULightSenseLibrary::GetActorIlluminance(Self, Self);

	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Knowledge.Aggression = Director->GetAggression();
	}
	if (StateTags.HasTag(CreatureAITags::State_Emboldened))
	{
		Knowledge.Aggression = FMath::Min(1.0f, Knowledge.Aggression + 0.3f);
	}

	APawn* Target = FindTarget();
	Knowledge.Target = Target;
	if (!Target)
	{
		Knowledge.bTargetKnown = false;
		Knowledge.bCanSeeTarget = false;
		Knowledge.bSeenByTarget = false;
		Knowledge.SeenDuration = 0.0f;
		if (bWasKnown)
		{
			PublishThreatEvent(CreatureAITags::Event_Threat_Lost);
		}
		return;
	}

	const FVector TargetLocation = Target->GetActorLocation();
	const float Distance = FVector::Dist(Self->GetActorLocation(), TargetLocation);
	Knowledge.DistanceToTarget = Distance;

	TargetLightTimer -= DeltaTime;
	if (TargetLightTimer <= 0.0f)
	{
		TargetLightTimer = 0.25f;
		Knowledge.TargetIlluminance = ULightSenseLibrary::GetActorIlluminance(Target, Target);
		Knowledge.bTargetCarriesLight = UCreaturePerceptionLibrary::DoesActorCarryLight(Target);
	}

	// --- Does the creature see the player? ---
	bool bSight = false;
	if (Senses.bUseSight)
	{
		if (const UAIPerceptionComponent* Perception = AI->GetPerceptionComponent())
		{
			TArray<AActor*> Perceived;
			Perception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Perceived);
			bSight = Perceived.Contains(Target);
		}
		if (bSight && Senses.bSightNeedsLight)
		{
			bSight = Knowledge.TargetIlluminance >= Senses.NoticeIlluminance
				|| (Senses.bSeesCarriedLights && Knowledge.bTargetCarriesLight)
				|| Distance <= Senses.DarkSightRange;
		}
	}
	Knowledge.bCanSeeTarget = bSight;
	if (bSight)
	{
		Knowledge.TimeSinceTargetPerceived = 0.0f;
		LastPerceivedLocation = TargetLocation;
		bHasPerceivedTarget = true;
	}

	// --- Where does it believe the player is? ---
	bool bKnown = false;
	FVector BelievedLocation = LastPerceivedLocation;
	const bool bAwakened = StateTags.HasTag(CreatureAITags::State_Awakened);
	const float FeelRadius = Senses.OmniscientRadius * (bAwakened ? 2.0f : 1.0f);
	const bool bFelt = Senses.Tracking == ECreatureTracking::Omniscient
		|| ((Senses.Tracking == ECreatureTracking::Sense || bAwakened) && Distance <= FeelRadius);
	if (bFelt || bSight)
	{
		bKnown = true;
		BelievedLocation = TargetLocation;
	}
	else if (bHasPerceivedTarget && Knowledge.TimeSinceTargetPerceived <= Senses.MemoryDuration)
	{
		bKnown = true;
	}

	if (bKnown && Archetype->bTerritorial)
	{
		if (const ACreatureTerritoryVolume* Territory = GetTerritory())
		{
			if (!Territory->ContainsPoint(BelievedLocation, Archetype->TerritoryLeash))
			{
				bKnown = false;
			}
		}
	}

	Knowledge.bTargetKnown = bKnown;
	Knowledge.TargetLocation = BelievedLocation;

	// --- Does the player see the creature? ---
	Knowledge.ViewByTarget = UVisibilityLibrary::GetActorViewInfo(Target, Self, Senses.MaxNoticeDistance);
	const bool bSeen = UCreaturePerceptionLibrary::IsCreatureNoticeable(Knowledge.ViewByTarget, Knowledge.SelfIlluminance, Senses);
	Knowledge.bSeenByTarget = bSeen;
	if (bSeen)
	{
		Knowledge.SeenDuration += DeltaTime;
		Knowledge.TimeSinceSeenByTarget = 0.0f;
	}
	else
	{
		Knowledge.SeenDuration = 0.0f;
	}

	// --- Edges -> events ---
	if (bSeen && !bWasSeen)
	{
		++Knowledge.TimesSeenByTarget;
		PublishThreatEvent(CreatureAITags::Event_Threat_Seen);
	}
	if (bKnown && !bWasKnown)
	{
		PlayCreatureSound(Archetype->Sounds.Notice);
		PublishThreatEvent(CreatureAITags::Event_Threat_Noticed);
	}
	else if (!bKnown && bWasKnown)
	{
		PublishThreatEvent(CreatureAITags::Event_Threat_Lost);
	}
}

void UCreatureBrainComponent::NotifyNoiseHeard(const FVector& Location, float Loudness)
{
	// Keep the loudest of recent noises.
	if (Knowledge.TimeSinceNoise > 1.0f || Loudness >= Knowledge.NoiseLoudness)
	{
		Knowledge.NoiseLocation = Location;
		Knowledge.NoiseLoudness = Loudness;
		Knowledge.TimeSinceNoise = 0.0f;
	}
}

void UCreatureBrainComponent::SelectBehavior()
{
	UCreatureBehavior* Best = nullptr;
	float BestScore = 0.0f;
	float CurrentRawScore = 0.0f;

	for (UCreatureBehavior* Behavior : Behaviors)
	{
		if (!Behavior || !Behavior->bEnabled || Behavior->bPassive)
		{
			continue;
		}
		if (Behavior == CurrentBehavior && Behavior->bFinishRequested)
		{
			continue;
		}
		if (Behavior->IsOnCooldown())
		{
			continue;
		}
		if (!StateTags.HasAll(Behavior->RequiredStateTags) || StateTags.HasAny(Behavior->BlockedByStateTags))
		{
			continue;
		}

		float Score = Behavior->EvaluateScore(Knowledge) * Behavior->ScoreMultiplier * Behavior->Mood;
		if (Score <= 0.0f)
		{
			continue;
		}
		if (Behavior == CurrentBehavior)
		{
			CurrentRawScore = Score;
			Score *= Archetype->CurrentBehaviorStickiness;
		}
		if (Score > BestScore)
		{
			Best = Behavior;
			BestScore = Score;
		}
	}

	if (CurrentBehavior && !CurrentBehavior->bFinishRequested && Best != CurrentBehavior)
	{
		const bool bInterruptAnyway = BestScore >= CurrentBehavior->LockedInterruptScore;
		if (CurrentBehavior->bLocked && !bInterruptAnyway)
		{
			return;
		}
		if (CurrentRawScore > 0.0f && CurrentBehavior->ActiveTime < CurrentBehavior->MinActiveTime && !bInterruptAnyway)
		{
			return;
		}
		if (!CurrentBehavior->CanBeInterruptedBy(Best, BestScore))
		{
			return;
		}
	}

	if (Best != CurrentBehavior || (CurrentBehavior && CurrentBehavior->bFinishRequested))
	{
		SwitchTo(Best);
	}
	CurrentScore = BestScore;
}

void UCreatureBrainComponent::SwitchTo(UCreatureBehavior* NewBehavior)
{
	UCreatureBehavior* Old = CurrentBehavior;
	if (Old)
	{
		Old->bActive = false;
		Old->bLocked = false;
		Old->OnExit();
	}

	// Clean slate between behaviours: no leftover move, focus or strafing.
	StopMoving();
	ClearFacing();
	SetFaceFocusWhileMoving(false);

	CurrentBehavior = NewBehavior;
	if (NewBehavior)
	{
		NewBehavior->bActive = true;
		NewBehavior->bFinishRequested = false;
		NewBehavior->bLocked = false;
		NewBehavior->ActiveTime = 0.0f;
		NewBehavior->OnEnter();
	}

	if (Old != NewBehavior)
	{
		UE_LOG(LogCreatureAI, Verbose, TEXT("%s: %s -> %s"), *GetNameSafe(GetPawn()),
			Old ? *Old->GetDebugName() : TEXT("none"), NewBehavior ? *NewBehavior->GetDebugName() : TEXT("none"));
		OnBehaviorChanged.Broadcast(Old, NewBehavior);
	}
}

// --- Movement --------------------------------------------------------------------------------

void UCreatureBrainComponent::SetSpeed(ECreatureSpeed Speed)
{
	ACharacter* Character = Cast<ACharacter>(GetPawn());
	if (Character && Archetype && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = Archetype->Speeds.Get(Speed);
	}
}

bool UCreatureBrainComponent::MoveToLocation(FVector Location, ECreatureSpeed Speed, float AcceptanceRadius)
{
	AAIController* AI = GetAIController();
	if (!AI || bPoseFrozen)
	{
		return false;
	}
	SetSpeed(Speed);
	const EPathFollowingRequestResult::Type Result = AI->MoveToLocation(Location, AcceptanceRadius, /*bStopOnOverlap*/ true,
		/*bUsePathfinding*/ true, /*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ bFacingFocus, {}, /*bAllowPartialPath*/ true);
	return Result != EPathFollowingRequestResult::Failed;
}

bool UCreatureBrainComponent::MoveToActor(AActor* Goal, ECreatureSpeed Speed, float AcceptanceRadius)
{
	AAIController* AI = GetAIController();
	if (!AI || !Goal || bPoseFrozen)
	{
		return false;
	}
	SetSpeed(Speed);
	const EPathFollowingRequestResult::Type Result = AI->MoveToActor(Goal, AcceptanceRadius, /*bStopOnOverlap*/ true,
		/*bUsePathfinding*/ true, /*bCanStrafe*/ bFacingFocus, {}, /*bAllowPartialPath*/ true);
	return Result != EPathFollowingRequestResult::Failed;
}

void UCreatureBrainComponent::StopMoving()
{
	if (AAIController* AI = GetAIController())
	{
		AI->StopMovement();
	}
}

bool UCreatureBrainComponent::IsMoving() const
{
	const AAIController* AI = GetAIController();
	return AI && AI->GetMoveStatus() == EPathFollowingStatus::Moving;
}

void UCreatureBrainComponent::FaceLocation(FVector Location)
{
	if (AAIController* AI = GetAIController())
	{
		AI->SetFocalPoint(Location);
	}
}

void UCreatureBrainComponent::FaceActor(AActor* Goal)
{
	if (AAIController* AI = GetAIController())
	{
		AI->SetFocus(Goal);
	}
}

void UCreatureBrainComponent::ClearFacing()
{
	if (AAIController* AI = GetAIController())
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void UCreatureBrainComponent::SetFaceFocusWhileMoving(bool bEnable)
{
	if (bEnable == bFacingFocus)
	{
		return;
	}
	ACharacter* Character = Cast<ACharacter>(GetPawn());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		bFacingFocus = false;
		return;
	}

	if (bEnable)
	{
		bSavedOrientToMovement = Movement->bOrientRotationToMovement;
		bSavedUseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
	}
	else
	{
		Movement->bOrientRotationToMovement = bSavedOrientToMovement;
		Movement->bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}
	bFacingFocus = bEnable;
}

void UCreatureBrainComponent::SetPoseFrozen(bool bFrozen)
{
	if (bFrozen == bPoseFrozen)
	{
		return;
	}
	bPoseFrozen = bFrozen;

	ACharacter* Character = Cast<ACharacter>(GetPawn());
	if (!Character)
	{
		return;
	}
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();

	if (bFrozen)
	{
		StopMoving();
		ClearFacing();
		if (Mesh)
		{
			SavedAnimRate = Mesh->GlobalAnimRateScale;
			Mesh->GlobalAnimRateScale = 0.0f;
		}
		if (Movement)
		{
			Movement->StopMovementImmediately();
			Movement->DisableMovement();
		}
	}
	else
	{
		if (Mesh)
		{
			Mesh->GlobalAnimRateScale = SavedAnimRate > 0.0f ? SavedAnimRate : 1.0f;
		}
		if (Movement)
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
	}
}

bool UCreatureBrainComponent::CouldTargetSeeLocation(FVector Location) const
{
	if (!Archetype || !Knowledge.Target)
	{
		return false;
	}
	return UCreatureSpotFinder::CouldViewerNoticeAt(this, Knowledge.Target, Location, GetPawn(),
		Archetype->Senses.NoticeIlluminance, Archetype->Senses.NoticeDistanceInDark, false);
}

bool UCreatureBrainComponent::TryShadowStep(FVector Destination)
{
	APawn* Self = GetPawn();
	UWorld* World = GetWorld();
	if (!Self || !World || !Archetype || bPoseFrozen)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	FNavLocation NavLocation;
	if (!NavSys || !NavSys->ProjectPointToNavigation(Destination, NavLocation, FVector(100.0f, 100.0f, 250.0f)))
	{
		return false;
	}
	const FVector Feet = NavLocation.Location;

	if (Knowledge.Target && (Knowledge.bSeenByTarget || CouldTargetSeeLocation(Feet)))
	{
		return false;
	}
	if (!AcquireToken(CreatureAITags::Token_ShadowStep))
	{
		return false;
	}
	ReleaseToken(CreatureAITags::Token_ShadowStep);

	FVector CapsuleCentre = Feet;
	if (const ACharacter* Character = Cast<ACharacter>(Self))
	{
		CapsuleCentre.Z += Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	FRotator Rotation = Self->GetActorRotation();
	if (Knowledge.Target)
	{
		Rotation.Yaw = (Knowledge.Target->GetActorLocation() - CapsuleCentre).Rotation().Yaw;
	}

	StopMoving();
	if (!Self->TeleportTo(CapsuleCentre, Rotation))
	{
		return false;
	}

	PlayCreatureSound(Archetype->Sounds.ShadowStep);
	PublishThreatEvent(CreatureAITags::Event_Threat_Moved);
	return true;
}

// --- Feedback --------------------------------------------------------------------------------

void UCreatureBrainComponent::PlayCreatureSound(USoundBase* Sound, float VolumeMultiplier)
{
	const APawn* Self = GetPawn();
	if (Sound && Self)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Self->GetActorLocation(), VolumeMultiplier);
	}
}

void UCreatureBrainComponent::PublishThreatEvent(FGameplayTag EventTag)
{
	const APawn* Self = GetPawn();
	PublishThreatEventAt(EventTag, Self ? Self->GetActorLocation() : FVector::ZeroVector);
}

void UCreatureBrainComponent::PublishThreatEventAt(FGameplayTag EventTag, FVector Location)
{
	if (!EventTag.IsValid())
	{
		return;
	}

	OnThreatEvent.Broadcast(EventTag);

	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	APawn* Self = GetPawn();
	FEventContext Context = FEventContext::Make(EventTag, Self, Knowledge.Target);
	Context.Location = Location;
	if (Archetype && Archetype->ArchetypeTag.IsValid())
	{
		Context.AdditionalTags.AddTag(Archetype->ArchetypeTag);
	}
	Bus->Broadcast(EventTag, Context);
}

// --- Director --------------------------------------------------------------------------------

bool UCreatureBrainComponent::AcquireToken(FGameplayTag Token)
{
	UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this);
	if (!Director)
	{
		return true;
	}
	if (Director->TryAcquireToken(Token, this))
	{
		HeldTokens.AddTag(Token);
		return true;
	}
	return false;
}

void UCreatureBrainComponent::ReleaseToken(FGameplayTag Token)
{
	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->ReleaseToken(Token, this);
	}
	HeldTokens.RemoveTag(Token);
}

// --- Debug -----------------------------------------------------------------------------------

void UCreatureBrainComponent::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	const APawn* Self = GetPawn();
	UWorld* World = GetWorld();
	if (!Self || !World)
	{
		return;
	}

	FString Text = FString::Printf(TEXT("%s [%s]\n%s"),
		*GetNameSafe(Archetype),
		CurrentBehavior ? *CurrentBehavior->GetDebugName() : TEXT("idle"),
		CurrentBehavior ? *CurrentBehavior->GetDebugState() : TEXT(""));
	Text += FString::Printf(TEXT("\nknown %d  sees %d  seen %d (x%d)  lux %.2f  aggr %.2f  %s"),
		Knowledge.bTargetKnown, Knowledge.bCanSeeTarget, Knowledge.bSeenByTarget, Knowledge.TimesSeenByTarget,
		Knowledge.SelfIlluminance, Knowledge.Aggression, *StateTags.ToStringSimple());

	if (CVarCreatureDebug.GetValueOnGameThread() > 1)
	{
		for (UCreatureBehavior* Behavior : Behaviors)
		{
			if (Behavior && Behavior->bEnabled && !Behavior->bPassive)
			{
				// EvaluateScore may have side effects in Blueprint; only show the cooldown state here.
				Text += FString::Printf(TEXT("\n  %s%s"), *Behavior->GetDebugName(), Behavior->IsOnCooldown() ? TEXT(" (cooldown)") : TEXT(""));
			}
		}
	}

	const FColor Color = Knowledge.bSeenByTarget ? FColor::Red : (Knowledge.bTargetKnown ? FColor::Orange : FColor::White);
	DrawDebugString(World, Self->GetActorLocation() + FVector(0.0f, 0.0f, 140.0f), Text, nullptr, Color, Archetype->ThinkInterval * 1.1f, false, 1.0f);
	if (Knowledge.bTargetKnown)
	{
		DrawDebugLine(World, Self->GetActorLocation(), Knowledge.TargetLocation, Color, false, Archetype->ThinkInterval * 1.1f);
	}
#endif
}
