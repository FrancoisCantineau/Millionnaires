#include "CreatureBehavior_SearchHidingSpot.h"

#include "CreatureAITags.h"
#include "CreatureBrainComponent.h"
#include "HidingSpotComponent.h"
#include "StealthComponent.h"
#include "StealthSubsystem.h"

#include "GameFramework/Character.h"

namespace SearchHidingSpotPrivate
{
	/** A noise this close to a spot came from it (cm). */
	constexpr float NoiseFromSpot = 220.f;
	/** Stopped further than this from the spot, it could not reach it (cm). */
	constexpr float TooFar = 280.f;
	/** A suspicion older than this is forgotten (s). */
	constexpr float Forget = 12.f;
}

UCreatureBehavior_SearchHidingSpot::UCreatureBehavior_SearchHidingSpot()
{
	CooldownAfterFinish = 1.f;
}

void UCreatureBehavior_SearchHidingSpot::Suspect(UHidingSpotComponent* Spot, bool bInCertain)
{
	if (!Spot || (!bInCertain && (bCertain || IsActive() || IsIgnored(Spot))))
	{
		return;
	}
	const bool bOther = Suspected.Get() != Spot;
	Suspected = Spot;
	bCertain = bInCertain;
	SuspectedAt = Now();
	if (IsActive() && bOther)
	{
		OnEnter(); // on its way to another one
	}
}

bool UCreatureBehavior_SearchHidingSpot::IsIgnored(const UHidingSpotComponent* Spot) const
{
	const float* Until = IgnoredUntil.Find(TWeakObjectPtr<UHidingSpotComponent>(const_cast<UHidingSpotComponent*>(Spot)));
	return Until && Now() < *Until;
}

void UCreatureBehavior_SearchHidingSpot::ListenForSuspects(const FCreatureKnowledge& Knowledge)
{
	const UStealthSubsystem* Stealth = Knowledge.TimeSinceNoise <= 1.f ? UStealthSubsystem::Get(GetPawn()) : nullptr;
	if (!Stealth || !Knowledge.bTargetConcealed)
	{
		return;
	}
	UHidingSpotComponent* Nearest = nullptr;
	float Best = SearchHidingSpotPrivate::NoiseFromSpot;
	for (UHidingSpotComponent* Spot : Stealth->GetSpotsNear(Knowledge.NoiseLocation, Best))
	{
		const float Distance = static_cast<float>(FVector::Dist(Spot->GetComponentLocation(), Knowledge.NoiseLocation));
		if (Distance <= Best)
		{
			Best = Distance;
			Nearest = Spot;
		}
	}
	// Even one it just left: it did not breathe then.
	if (Nearest)
	{
		IgnoredUntil.Remove(Nearest);
		Suspect(Nearest, /*bInCertain*/ false);
	}
}

float UCreatureBehavior_SearchHidingSpot::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (!IsActive())
	{
		ListenForSuspects(Knowledge);
		if (Now() - SuspectedAt > SearchHidingSpotPrivate::Forget)
		{
			Suspected.Reset();
			bCertain = false;
		}
	}
	// The player shows up: no locker matters any more.
	if (!Suspected.IsValid() || Knowledge.bTargetKnown)
	{
		return 0.f;
	}
	return bCertain ? CertainScore : Score;
}

void UCreatureBehavior_SearchHidingSpot::OnEnter_Implementation()
{
	bThere = false;
	UCreatureBrainComponent* Brain = GetBrain();
	const UHidingSpotComponent* Spot = Suspected.Get();
	if (!Brain || !Spot || !Brain->MoveToLocation(Spot->GetFrontLocation(), bCertain ? ECreatureSpeed::Run : ECreatureSpeed::Sneak, 50.f))
	{
		GiveUp();
	}
}

void UCreatureBehavior_SearchHidingSpot::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	const UHidingSpotComponent* Spot = Suspected.Get();
	const APawn* Pawn = GetPawn();
	if (!Brain || !Spot || !Pawn)
	{
		Finish();
		return;
	}
	if (!bThere)
	{
		if (Brain->IsMoving() && GetActiveTime() < MaxWalkSeconds)
		{
			return;
		}
		if (FVector::Dist2D(Pawn->GetActorLocation(), Spot->GetComponentLocation()) > SearchHidingSpotPrivate::TooFar)
		{
			GiveUp();
			return;
		}
		bThere = true;
		ThereSince = Now();
		Brain->StopMoving();
		Brain->FaceLocation(Spot->GetComponentLocation());
		return;
	}

	const float Waited = Now() - ThereSince;
	if (bCertain)
	{
		if (Waited >= CertainSeconds)
		{
			Find();
		}
		return;
	}
	// Its own ears decide: the hum of a machine may cover the breath.
	const bool bHeard = Knowledge.TimeSinceNoise < Waited
		&& FVector::Dist(Knowledge.NoiseLocation, Spot->GetComponentLocation()) <= SearchHidingSpotPrivate::NoiseFromSpot;
	if (bHeard && !Spot->IsFree())
	{
		Find();
	}
	else if (Waited >= ListenSeconds)
	{
		GiveUp();
	}
}

void UCreatureBehavior_SearchHidingSpot::Find()
{
	UCreatureBrainComponent* Brain = GetBrain();
	const UHidingSpotComponent* Spot = Suspected.Get();
	ACharacter* Hidden = Spot ? Spot->GetOccupant() : nullptr;
	UStealthComponent* Stealth = UStealthComponent::Find(Hidden);
	if (!Brain || !Stealth)
	{
		GiveUp(); // they slipped out in time
		return;
	}
	Suspected.Reset();
	bCertain = false;
	Stealth->PullOut(GetPawn());
	// Shy ones too: caught this close, they strike.
	Brain->AddStateTag(CreatureAITags::State_Emboldened);
	Brain->NotifyAttackedFrom(Hidden->GetActorLocation());
	Finish();
}

void UCreatureBehavior_SearchHidingSpot::GiveUp()
{
	if (UHidingSpotComponent* Spot = Suspected.Get())
	{
		const float Time = Now();
		for (auto It = IgnoredUntil.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value() <= Time)
			{
				It.RemoveCurrent();
			}
		}
		IgnoredUntil.Add(Spot, Time + IgnoreSeconds);
		if (UCreatureBrainComponent* Brain = GetBrain(); Brain && bThere)
		{
			Brain->RememberSearchedPlace(Spot->GetComponentLocation());
		}
	}
	Suspected.Reset();
	bCertain = false;
	Finish();
}

FString UCreatureBehavior_SearchHidingSpot::GetDebugState() const
{
	return FString::Printf(TEXT("%s %s"), bThere ? TEXT("listening at") : TEXT("going to"),
		Suspected.IsValid() ? *GetNameSafe(Suspected->GetOwner()) : TEXT("nothing"));
}
