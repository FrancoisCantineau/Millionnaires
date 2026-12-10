#include "Behaviors/CreatureBehaviors_Stalker.h"
#include "CreatureAIModule.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"
#include "CreatureSpotFinder.h"
#include "CreatureTerritoryVolume.h"
#include "FunctionLibrary/VisibilityLibrary.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Sound/SoundBase.h"

namespace CreatureStalker
{
	static FCreatureSpotQuery MakeQuery(const UCreatureBrainComponent& Brain, const FCreatureKnowledge& Knowledge)
	{
		FCreatureSpotQuery Query;
		Query.Viewer = Knowledge.Target;
		Query.Querier = Brain.GetPawn();
		if (const UCreatureArchetype* Archetype = Brain.GetArchetype())
		{
			Query.NoticeIlluminance = Archetype->Senses.NoticeIlluminance;
			Query.NoticeDistanceInDark = Archetype->Senses.NoticeDistanceInDark;
			Query.MaxIlluminance = Archetype->Senses.NoticeIlluminance;
			if (Archetype->bTerritorial)
			{
				Query.Territory = Brain.GetTerritory();
			}
		}
		return Query;
	}

	static float ThinkStep(const UCreatureBrainComponent* Brain)
	{
		const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
		return Archetype ? Archetype->ThinkInterval : 0.1f;
	}
}

// --- Retreat when seen -----------------------------------------------------------------------

UCreatureBehavior_RetreatWhenSeen::UCreatureBehavior_RetreatWhenSeen()
{
	MinActiveTime = 0.0f;
}

float UCreatureBehavior_RetreatWhenSeen::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (!Knowledge.Target)
	{
		return 0.0f;
	}
	return (Knowledge.bSeenByTarget || IsActive()) ? Score : 0.0f;
}

void UCreatureBehavior_RetreatWhenSeen::OnEnter_Implementation()
{
	Phase = EPhase::Stare;
	StareTime = FMath::FRandRange(StareTimeRange.X, StareTimeRange.Y);
	HiddenTime = 0.0f;
	Attempts = 0;

	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->RemoveStateTag(CreatureAITags::State_Hidden);
		Brain->StopMoving();
		if (APawn* Target = GetKnowledge().Target)
		{
			Brain->FaceActor(Target);
		}
	}
}

void UCreatureBehavior_RetreatWhenSeen::OnExit_Implementation()
{
}

bool UCreatureBehavior_RetreatWhenSeen::StartRetreat(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	if (!Brain || !Pawn)
	{
		return false;
	}
	++Attempts;

	FCreatureSpotQuery Query = CreatureStalker::MakeQuery(*Brain, Knowledge);
	Query.Center = Pawn->GetActorLocation();
	Query.MinDistance = 150.0f;
	Query.MaxDistance = SearchRadius;
	Query.Rings = 3;
	Query.bMustBeHidden = true;
	Query.bMustBeDark = false;
	Query.WeightDarkness = 1.0f;
	Query.WeightCover = 0.5f;
	Query.WeightNearQuerier = 1.5f;
	Query.MaxPathLength = SearchRadius * 1.5f;

	FCreatureSpot Spot;
	if (!UCreatureSpotFinder::FindSpot(Pawn, Query, Spot))
	{
		return false;
	}
	EscapeSpot = Spot.Location;

	Brain->SetFaceFocusWhileMoving(bBackAway);
	if (bBackAway && Knowledge.Target)
	{
		Brain->FaceActor(Knowledge.Target);
	}
	else
	{
		Brain->ClearFacing();
	}

	if (!Brain->MoveToLocation(EscapeSpot, Speed, 40.0f))
	{
		return false;
	}
	if (Attempts == 1)
	{
		if (const UCreatureArchetype* Archetype = Brain->GetArchetype())
		{
			Brain->PlayCreatureSound(Archetype->Sounds.Retreat);
		}
	}
	return true;
}

void UCreatureBehavior_RetreatWhenSeen::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}

	if (!Knowledge.bSeenByTarget)
	{
		HiddenTime += CreatureStalker::ThinkStep(Brain);
		if (HiddenTime >= HiddenConfirmTime)
		{
			Brain->AddStateTag(CreatureAITags::State_Hidden);
			Finish(0.5f);
		}
		return;
	}
	HiddenTime = 0.0f;

	switch (Phase)
	{
	case EPhase::Stare:
		if (GetActiveTime() >= StareTime)
		{
			Phase = StartRetreat(Knowledge) ? EPhase::Retreat : EPhase::Standoff;
		}
		break;

	case EPhase::Retreat:
		if (!Brain->IsMoving())
		{
			// Arrived (or blocked) and still seen: try once or twice more.
			if (Attempts >= 3 || !StartRetreat(Knowledge))
			{
				Phase = EPhase::Standoff;
				Brain->StopMoving();
				if (Knowledge.Target)
				{
					Brain->FaceActor(Knowledge.Target);
				}
			}
		}
		break;

	case EPhase::Standoff:
		if (CorneredDistance > 0.0f && Knowledge.DistanceToTarget <= CorneredDistance)
		{
			Brain->AddStateTag(CreatureAITags::State_Emboldened);
			Finish(0.0f);
		}
		break;
	}

	if (GetActiveTime() >= MaxDuration && Phase != EPhase::Standoff)
	{
		Phase = EPhase::Standoff;
		Brain->StopMoving();
	}
}

FString UCreatureBehavior_RetreatWhenSeen::GetDebugState() const
{
	switch (Phase)
	{
	case EPhase::Stare: return FString::Printf(TEXT("staring %.1f/%.1f"), GetActiveTime(), StareTime);
	case EPhase::Retreat: return TEXT("backing away");
	default: return TEXT("standoff");
	}
}

// --- Flank through shadows -------------------------------------------------------------------

UCreatureBehavior_Flank::UCreatureBehavior_Flank()
{
	MinActiveTime = 0.5f;
}

float UCreatureBehavior_Flank::ThinkStep() const
{
	return CreatureStalker::ThinkStep(GetBrain());
}

int32 UCreatureBehavior_Flank::GetEffectiveSightings(float Aggression) const
{
	if (SightingsBeforeEmboldened <= 0)
	{
		return 0;
	}
	return FMath::Max(1, FMath::RoundToInt(SightingsBeforeEmboldened * (1.0f - 0.75f * FMath::Clamp(Aggression, 0.0f, 1.0f))));
}

float UCreatureBehavior_Flank::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (!Knowledge.Target || !Knowledge.bTargetKnown || Knowledge.bSeenByTarget)
	{
		return 0.0f;
	}
	return Score;
}

void UCreatureBehavior_Flank::OnEnter_Implementation()
{
	Phase = EPhase::FindSpot;
	PhaseTime = 0.0f;
	Failures = 0;
	if (CurrentMaxDistance <= 0.0f || CurrentMaxDistance > SpotDistance.Y)
	{
		CurrentMaxDistance = SpotDistance.Y;
	}
	if (GetBrain() && GetBrain()->HasStateTag(CreatureAITags::State_Hidden))
	{
		// Just got away from the player's eyes: start the next approach from afar again.
		CurrentMaxDistance = SpotDistance.Y;
	}
}

void UCreatureBehavior_Flank::OnExit_Implementation()
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	if (bHasRevealToken)
	{
		Brain->ReleaseToken(CreatureAITags::Token_Reveal);
		bHasRevealToken = false;
	}
	Brain->RemoveStateTag(CreatureAITags::State_Ambush);
	Brain->RemoveStateTag(CreatureAITags::State_Revealed);
}

void UCreatureBehavior_Flank::FindSpot(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	UWorld* World = GetWorld();
	if (!Brain || !Pawn || !World)
	{
		return;
	}

	FCreatureSpotQuery Query = CreatureStalker::MakeQuery(*Brain, Knowledge);
	Query.Center = Knowledge.TargetLocation;
	Query.MinDistance = SpotDistance.X;
	Query.MaxDistance = FMath::Max(CurrentMaxDistance, SpotDistance.X + 100.0f);
	Query.bMustBeHidden = true;
	Query.bMustBeDark = true;
	Query.WeightBehind = 2.0f;
	Query.WeightCover = 1.0f;
	Query.WeightNearQuerier = 0.3f;

	FCreatureSpot Found;
	if (!UCreatureSpotFinder::FindSpot(Pawn, Query, Found))
	{
		if (++Failures >= 3)
		{
			Finish(3.0f);
		}
		return;
	}
	Spot = Found.Location;
	PhaseTime = 0.0f;

	const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, Pawn->GetActorLocation(), Spot, Pawn);
	const bool bPathOk = Path && Path->IsValid() && !Path->IsPartial();
	const bool bWalk = bPathOk && Path->GetPathLength() <= MaxWalkPath;

	if (!bWalk && bAllowShadowStep && Brain->TryShadowStep(Spot))
	{
		EnterAmbush();
		return;
	}
	if (bPathOk && Brain->MoveToLocation(Spot, Speed, 50.0f))
	{
		Phase = EPhase::Travel;
		Brain->RemoveStateTag(CreatureAITags::State_Hidden);
		return;
	}
	if (++Failures >= 3)
	{
		Finish(3.0f);
	}
}

void UCreatureBehavior_Flank::EnterAmbush()
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	Phase = EPhase::Ambush;
	PhaseTime = 0.0f;
	AmbushTime = FMath::FRandRange(AmbushTimeRange.X, AmbushTimeRange.Y);
	Brain->StopMoving();
	Brain->AddStateTag(CreatureAITags::State_Ambush);
	if (APawn* Target = GetKnowledge().Target)
	{
		Brain->FaceActor(Target);
	}
}

bool UCreatureBehavior_Flank::IsSpotStillGood(const FCreatureKnowledge& Knowledge) const
{
	const UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain || !Knowledge.Target)
	{
		return false;
	}
	if (Brain->CouldTargetSeeLocation(Spot))
	{
		return false;
	}
	if (FVector::Dist2D(Spot, Knowledge.TargetLocation) > SpotDistance.Y * 1.6f)
	{
		return false; // the player walked away
	}
	return true;
}

void UCreatureBehavior_Flank::Reveal(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	Phase = EPhase::Revealed;
	PhaseTime = 0.0f;
	Brain->RemoveStateTag(CreatureAITags::State_Ambush);
	Brain->AddStateTag(CreatureAITags::State_Revealed);

	if (const UCreatureArchetype* Archetype = Brain->GetArchetype())
	{
		Brain->PlayCreatureSound(Archetype->Sounds.Reveal);
	}
	if (RevealSounds.Num() > 0)
	{
		Brain->PlayCreatureSound(RevealSounds[FMath::RandRange(0, RevealSounds.Num() - 1)]);
	}
	Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Reappeared);
}

void UCreatureBehavior_Flank::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	const APawn* Pawn = GetPawn();
	if (!Brain || !Pawn)
	{
		return;
	}

	const int32 Needed = GetEffectiveSightings(Knowledge.Aggression);
	if (Needed > 0 && Knowledge.TimesSeenByTarget - SightingsBaseline >= Needed)
	{
		SightingsBaseline = Knowledge.TimesSeenByTarget;
		Brain->AddStateTag(CreatureAITags::State_Emboldened);
		Finish(0.0f);
		return;
	}

	PhaseTime += ThinkStep();

	switch (Phase)
	{
	case EPhase::FindSpot:
		FindSpot(Knowledge);
		break;

	case EPhase::Travel:
		if (FVector::Dist2D(Pawn->GetActorLocation(), Spot) < 100.0f || (!Brain->IsMoving() && PhaseTime > 0.5f))
		{
			EnterAmbush();
		}
		else if (FMath::Fmod(PhaseTime, 1.0f) < ThinkStep() && !IsSpotStillGood(Knowledge))
		{
			Phase = EPhase::FindSpot;
		}
		break;

	case EPhase::Ambush:
		if (FMath::Fmod(PhaseTime, 2.0f) < ThinkStep() && !IsSpotStillGood(Knowledge))
		{
			Brain->RemoveStateTag(CreatureAITags::State_Ambush);
			Phase = EPhase::FindSpot;
			break;
		}
		if (PhaseTime >= AmbushTime && Knowledge.DistanceToTarget <= RevealDistance)
		{
			bHasRevealToken = Brain->AcquireToken(CreatureAITags::Token_Reveal);
			if (bHasRevealToken)
			{
				Reveal(Knowledge);
			}
		}
		break;

	case EPhase::Revealed:
		if (PhaseTime >= RevealWaitTime)
		{
			// The player did not turn around: come closer next time.
			Brain->ReleaseToken(CreatureAITags::Token_Reveal);
			bHasRevealToken = false;
			Brain->RemoveStateTag(CreatureAITags::State_Revealed);
			CurrentMaxDistance = FMath::Max(SpotDistance.X + 50.0f, CurrentMaxDistance * CloserFactor);
			Phase = EPhase::FindSpot;
		}
		break;
	}
}

FString UCreatureBehavior_Flank::GetDebugState() const
{
	switch (Phase)
	{
	case EPhase::FindSpot: return TEXT("looking for a spot");
	case EPhase::Travel: return TEXT("moving in the dark");
	case EPhase::Ambush: return FString::Printf(TEXT("ambush %.1f/%.1f"), PhaseTime, AmbushTime);
	default: return TEXT("revealed, waiting");
	}
}

// --- Watch from the dark ---------------------------------------------------------------------

UCreatureBehavior_Watch::UCreatureBehavior_Watch()
{
	CooldownAfterFinish = 20.0f;
	MoodJitter = 0.5f;
}

float UCreatureBehavior_Watch::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (!Knowledge.Target || !Knowledge.bTargetKnown || Knowledge.bSeenByTarget)
	{
		return 0.0f;
	}
	return Score;
}

void UCreatureBehavior_Watch::OnEnter_Implementation()
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	const FCreatureKnowledge& Knowledge = GetKnowledge();
	bArrived = false;
	Watched = 0.0f;
	WatchTime = FMath::FRandRange(WatchTimeRange.X, WatchTimeRange.Y);
	if (!Brain || !Pawn)
	{
		Finish(5.0f);
		return;
	}

	FCreatureSpotQuery Query = CreatureStalker::MakeQuery(*Brain, Knowledge);
	Query.Center = Knowledge.TargetLocation;
	Query.MinDistance = SpotDistance.X;
	Query.MaxDistance = SpotDistance.Y;
	Query.bMustBeHidden = true; // in view is fine as long as it is too dark to make out
	Query.bMustBeDark = true;
	Query.bMustSeeCenter = true;
	Query.WeightInFront = 2.0f;
	Query.WeightCover = 0.5f;
	Query.WeightNearQuerier = 0.5f;

	FCreatureSpot Found;
	if (!UCreatureSpotFinder::FindSpot(Pawn, Query, Found))
	{
		Finish(5.0f);
		return;
	}
	Spot = Found.Location;

	if (FVector::Dist(Pawn->GetActorLocation(), Spot) > 2500.0f && Brain->TryShadowStep(Spot))
	{
		bArrived = true;
	}
	else if (!Brain->MoveToLocation(Spot, Speed, 50.0f))
	{
		Finish(5.0f);
	}
}

void UCreatureBehavior_Watch::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain)
	{
		return;
	}
	if (!bArrived)
	{
		bArrived = !Brain->IsMoving();
		if (bArrived && Knowledge.Target)
		{
			Brain->FaceActor(Knowledge.Target);
		}
		return;
	}

	Watched += CreatureStalker::ThinkStep(Brain);
	if (Watched >= WatchTime)
	{
		Finish();
	}
}

FString UCreatureBehavior_Watch::GetDebugState() const
{
	return bArrived ? FString::Printf(TEXT("watching %.1f/%.1f"), Watched, WatchTime) : TEXT("going to watch spot");
}

// --- Lure ------------------------------------------------------------------------------------

UCreatureBehavior_Lure::UCreatureBehavior_Lure()
{
	MinActiveTime = 0.0f;
}

float UCreatureBehavior_Lure::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (Sounds.Num() == 0 || !Knowledge.Target || !Knowledge.bTargetKnown || Knowledge.bSeenByTarget)
	{
		return 0.0f;
	}
	if (Knowledge.DistanceToTarget < DistanceRange.X || Knowledge.DistanceToTarget > DistanceRange.Y)
	{
		return 0.0f;
	}
	return Score;
}

void UCreatureBehavior_Lure::OnEnter_Implementation()
{
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		if (Sounds.Num() > 0)
		{
			Brain->PlayCreatureSound(Sounds[FMath::RandRange(0, Sounds.Num() - 1)]);
		}
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Lure);
	}
	Finish(FMath::FRandRange(CooldownRange.X, CooldownRange.Y));
}
