// UCreatureBrainComponent: construction, lifecycle, thinking.
#include "CreatureBrainComponent.h"
#include "CreatureBrainPrivate.h"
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

TAutoConsoleVariable<int32> CVarCreatureDebug(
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

UCreatureBehavior* UCreatureBrainComponent::FindOrAddBehavior(TSubclassOf<UCreatureBehavior> BehaviorClass)
{
	if (!BehaviorClass || !Archetype)
	{
		return nullptr;
	}
	if (UCreatureBehavior* Existing = FindBehavior(BehaviorClass))
	{
		return Existing;
	}
	UCreatureBehavior* Added = NewObject<UCreatureBehavior>(this, BehaviorClass);
	Added->OwningBrain = this;
	Behaviors.Add(Added);
	return Added;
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
	SearchedPlaces.Reset();
	LastHeardEventTime = -1000.0f;

	Behaviors.Reset();
	for (const UCreatureBehavior* Template : Archetype->Behaviors)
	{
		if (!Template)
		{
			continue;
		}
		UCreatureBehavior* Copy = DuplicateObject<UCreatureBehavior>(Template, this);
		Copy->OwningBrain = this;
		Behaviors.Add(Copy);
	}
	RerollMoods();

	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->RegisterBrain(this);
		Director->OnBrainStarted.Broadcast(*this);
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

	FCreatureTargetView View;
	if (const UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->OnFilterTargetView.Broadcast(*this, *Target, View);
	}
	Knowledge.TargetGlow = View.GlowScale;
	Knowledge.bTargetConcealed = View.bConcealed;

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
				|| (Senses.bSeesCarriedLights && Knowledge.bTargetCarriesLight && Distance <= Senses.SightRadius * View.GlowScale)
				|| Distance <= Senses.DarkSightRange * View.SightScale;
		}
		bSight = bSight && !View.bConcealed && (View.SightScale >= 1.0f || Distance <= Senses.SightRadius * View.SightScale);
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
	const float FeelRadius = Senses.OmniscientRadius * (bAwakened ? 2.0f : 1.0f) * View.FeelScale;
	const bool bFelt = !View.bConcealed && (Senses.Tracking == ECreatureTracking::Omniscient
		|| ((Senses.Tracking == ECreatureTracking::Sense || bAwakened) && Distance <= FeelRadius));
	if (bFelt || bSight)
	{
		bKnown = true;
		BelievedLocation = TargetLocation;
	}
	else if (!View.bConcealed && bHasPerceivedTarget && Knowledge.TimeSinceTargetPerceived <= Senses.MemoryDuration)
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

void UCreatureBrainComponent::NotifyNoiseHeard(const FVector& Location, float Loudness, AActor* Source, FName Tag)
{
	const APawn* Self = GetPawn();
	if (!Archetype || !Self)
	{
		return;
	}
	FCreatureHeardNoise Noise;
	Noise.Location = Location;
	Noise.Loudness = Loudness;
	Noise.Source = Source;
	Noise.Tag = Tag;
	if (const UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->OnFilterNoise.Broadcast(*this, Noise);
	}
	if (WasFooledAt(Noise.Location))
	{
		Noise.Loudness *= Archetype->Senses.FooledNoiseScale;
	}
	if (Noise.Loudness <= 0.0f)
	{
		return;
	}
	// Hearing let it through at its full loudness: once muffled, does it still carry this far?
	if (Noise.Loudness < Loudness && FVector::Dist(Self->GetActorLocation(), Location) > Archetype->Senses.HearingRange * Noise.Loudness)
	{
		return;
	}
	SetLastNoise(Noise.Location, Noise.Loudness);

	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (Source && Source == Knowledge.Target && !Knowledge.bTargetKnown && Time - LastHeardEventTime > 6.0f)
	{
		// The player gets a warning: something out there raised its head.
		LastHeardEventTime = Time;
		PlayCreatureSound(Archetype->Sounds.Notice, 0.5f);
		PublishThreatEvent(CreatureAITags::Event_Threat_Heard);
	}
}

void UCreatureBrainComponent::RememberSearchedPlace(FVector Location)
{
	const UWorld* World = GetWorld();
	if (!World || !Archetype || Archetype->Senses.FooledSeconds <= 0.0f)
	{
		return;
	}
	const float Time = World->GetTimeSeconds();
	SearchedPlaces.RemoveAll([this, Time](const FSearchedPlace& Place) { return Time - Place.Time > Archetype->Senses.FooledSeconds; });
	FSearchedPlace& Place = SearchedPlaces.AddDefaulted_GetRef();
	Place.Location = Location;
	Place.Time = Time;
}

bool UCreatureBrainComponent::WasFooledAt(const FVector& Location) const
{
	const UWorld* World = GetWorld();
	if (!World || !Archetype)
	{
		return false;
	}
	const float Time = World->GetTimeSeconds();
	return SearchedPlaces.ContainsByPredicate([this, Time, &Location](const FSearchedPlace& Place)
	{
		return Time - Place.Time <= Archetype->Senses.FooledSeconds && FVector::DistSquared(Place.Location, Location) <= FMath::Square(350.0f);
	});
}

void UCreatureBrainComponent::SetLastNoise(const FVector& Location, float Loudness)
{
	// Keep the loudest of recent noises.
	if (Knowledge.TimeSinceNoise > 1.0f || Loudness >= Knowledge.NoiseLoudness)
	{
		Knowledge.NoiseLocation = Location;
		Knowledge.NoiseLoudness = Loudness;
		Knowledge.TimeSinceNoise = 0.0f;
	}
}

void UCreatureBrainComponent::NotifyAttackedFrom(FVector Location)
{
	LastPerceivedLocation = Location;
	bHasPerceivedTarget = true;
	Knowledge.TimeSinceTargetPerceived = 0.0f;
	SetLastNoise(Location, 1.0f);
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
