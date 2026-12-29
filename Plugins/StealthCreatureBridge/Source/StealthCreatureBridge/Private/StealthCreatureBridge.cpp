#include "StealthCreatureBridge.h"

#include "Behaviors/CreatureBehaviors_Core.h"
#include "CreatureArchetype.h"
#include "CreatureBehavior_SearchHidingSpot.h"
#include "CreatureBrainComponent.h"
#include "Director/CreatureDirectorSubsystem.h"
#include "HidingSpotComponent.h"
#include "StealthComponent.h"
#include "StealthSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace StealthCreatureBridgePrivate
{
	/** A panel in a wall makes its noise from inside the wall: a hit this close to it does not count. */
	constexpr float NoiseInWall = 60.f;
	/** Seconds after losing the player during which it still thinks they are around. */
	constexpr float FreshSeconds = 8.f;
}

bool UStealthCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStealthCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(&InWorld))
	{
		BrainHandle = Director->OnBrainStarted.AddUObject(this, &UStealthCreatureBridge::EquipBrain);
		NoiseHandle = Director->OnFilterNoise.AddUObject(this, &UStealthCreatureBridge::FilterNoise);
		ViewHandle = Director->OnFilterTargetView.AddUObject(this, &UStealthCreatureBridge::FilterView);
		for (UCreatureBrainComponent* Brain : Director->GetBrains())
		{
			if (Brain)
			{
				EquipBrain(*Brain);
			}
		}
	}
	if (UStealthSubsystem* Stealth = UStealthSubsystem::Get(&InWorld))
	{
		SpotHandle = Stealth->OnSpotUsed.AddUObject(this, &UStealthCreatureBridge::HandleSpotUsed);
	}
}

void UStealthCreatureBridge::Deinitialize()
{
	if (const UWorld* World = GetWorld())
	{
		if (UCreatureDirectorSubsystem* Director = World->GetSubsystem<UCreatureDirectorSubsystem>())
		{
			Director->OnBrainStarted.Remove(BrainHandle);
			Director->OnFilterNoise.Remove(NoiseHandle);
			Director->OnFilterTargetView.Remove(ViewHandle);
		}
		if (UStealthSubsystem* Stealth = World->GetSubsystem<UStealthSubsystem>())
		{
			Stealth->OnSpotUsed.Remove(SpotHandle);
		}
	}
	Super::Deinitialize();
}

void UStealthCreatureBridge::EquipBrain(UCreatureBrainComponent& Brain)
{
	const UCreatureArchetype* Archetype = Brain.GetArchetype();
	if (Archetype && Archetype->Senses.bUseHearing)
	{
		Brain.FindOrAddBehavior(UCreatureBehavior_InvestigateNoise::StaticClass());
		Brain.FindOrAddBehavior(UCreatureBehavior_SearchHidingSpot::StaticClass());
	}
}

void UStealthCreatureBridge::FilterNoise(const UCreatureBrainComponent& Listener, FCreatureHeardNoise& Noise)
{
	const UStealthCreatureSettings* Settings = GetDefault<UStealthCreatureSettings>();
	const APawn* Pawn = Listener.GetPawn();
	const UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		return;
	}
	const FVector Ears = Pawn->GetPawnViewLocation();
	const FVector Place = Noise.Location + FVector(0.f, 0.f, 20.f);
	if (FVector::Dist(Ears, Place) <= Settings->CloseDistance)
	{
		return;
	}
	if (FMath::Abs(Ears.Z - Place.Z) > Settings->DeckHeight)
	{
		Noise.Loudness *= Settings->DeckScale;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(StealthHearing), false, Pawn);
	if (const AActor* Source = Noise.Source.Get())
	{
		Params.AddIgnoredActor(Source);
	}
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Ears, Place, ECC_Visibility, Params)
		&& FVector::Dist(Hit.ImpactPoint, Place) > StealthCreatureBridgePrivate::NoiseInWall)
	{
		Noise.Loudness *= Settings->WallScale;
	}
}

void UStealthCreatureBridge::FilterView(const UCreatureBrainComponent& /*Creature*/, const APawn& Target, FCreatureTargetView& View)
{
	const UStealthComponent* Stealth = UStealthComponent::Find(&Target);
	if (!Stealth)
	{
		return;
	}
	const UStealthCreatureSettings* Settings = GetDefault<UStealthCreatureSettings>();
	const float Exposure = Stealth->GetExposure01();
	View.FeelScale *= FMath::Lerp(Settings->DarkFeelScale, 1.f, Exposure);
	View.SightScale *= FMath::Lerp(Settings->DarkSightScale, 1.f, Exposure);
	View.GlowScale *= Stealth->GetGlow();
	View.bConcealed |= Stealth->IsConcealed();
}

void UStealthCreatureBridge::HandleSpotUsed(UHidingSpotComponent& Spot, bool bEntered)
{
	const UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this);
	const UStealthSubsystem* Stealth = UStealthSubsystem::Get(this);
	if (!bEntered || !Director || !Stealth)
	{
		return;
	}
	const UStealthCreatureSettings* Settings = GetDefault<UStealthCreatureSettings>();
	for (UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		UCreatureBehavior_SearchHidingSpot* Search = Brain
			? Cast<UCreatureBehavior_SearchHidingSpot>(Brain->FindBehavior(UCreatureBehavior_SearchHidingSpot::StaticClass())) : nullptr;
		if (!Search)
		{
			continue;
		}
		// What it knew just before: the next think will find the player gone.
		const FCreatureKnowledge& Knowledge = Brain->GetKnowledge();
		if (Knowledge.Target != Spot.GetOccupant())
		{
			continue;
		}
		if (Knowledge.bCanSeeTarget || (Knowledge.bTargetKnown && Knowledge.DistanceToTarget <= Settings->WitnessDistance))
		{
			Search->Suspect(&Spot, /*bCertain*/ true);
		}
		else if ((Knowledge.bTargetKnown || Knowledge.TimeSinceTargetPerceived <= StealthCreatureBridgePrivate::FreshSeconds)
			&& FMath::FRand() < Settings->SearchChance)
		{
			// It only knows about where: any of the spots there, perhaps the wrong one.
			const TArray<UHidingSpotComponent*> Near = Stealth->GetSpotsNear(Knowledge.TargetLocation, Settings->SearchRadius);
			if (Near.Num() > 0)
			{
				Search->Suspect(Near[FMath::RandRange(0, Near.Num() - 1)], /*bCertain*/ false);
			}
		}
	}
}
