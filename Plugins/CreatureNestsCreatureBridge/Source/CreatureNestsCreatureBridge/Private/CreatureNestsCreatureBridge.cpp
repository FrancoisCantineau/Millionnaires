#include "CreatureNestsCreatureBridge.h"

#include "CreatureBrainComponent.h"
#include "CreatureComponent.h"
#include "CreatureNestActor.h"
#include "CreatureNestSubsystem.h"
#include "CreatureTerritoryVolume.h"
#include "Director/CreatureDirectorSubsystem.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace CreatureNestsCreatureBridgePrivate
{
	const FName AggressionKey(TEXT("CreatureNests"));
	/** A nest under fire screams at most this often (real seconds). */
	constexpr double AlertInterval = 3.0;
}

bool UCreatureNestsCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCreatureNestsCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(&InWorld);
	BoundNests = Nests;
	if (Nests)
	{
		SpawningHandle = Nests->OnCreatureSpawning.AddUObject(this, &UCreatureNestsCreatureBridge::HandleSpawning);
		HurtHandle = Nests->OnNestHurtNative.AddUObject(this, &UCreatureNestsCreatureBridge::HandleHurt);
	}
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UCreatureNestsCreatureBridge::RefreshAggression), 1.f, true);
}

void UCreatureNestsCreatureBridge::Deinitialize()
{
	if (UCreatureNestSubsystem* Nests = BoundNests.Get())
	{
		Nests->OnCreatureSpawning.Remove(SpawningHandle);
		Nests->OnNestHurtNative.Remove(HurtHandle);
	}
	BoundNests.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
		if (UCreatureDirectorSubsystem* Director = World->GetSubsystem<UCreatureDirectorSubsystem>())
		{
			Director->SetAggressionBoost(CreatureNestsCreatureBridgePrivate::AggressionKey, 0.f);
		}
	}
	Super::Deinitialize();
}

void UCreatureNestsCreatureBridge::HandleSpawning(ACreatureNestActor* Nest, APawn* Creature)
{
	UWorld* World = GetWorld();
	UCreatureComponent* CreatureComponent = UCreatureComponent::FindCreatureComponent(Creature);
	if (!World || !Nest || !CreatureComponent || CreatureComponent->Territory)
	{
		return;
	}
	// The smallest territory around the nest (a lair inside a section).
	ACreatureTerritoryVolume* Best = nullptr;
	double BestVolume = TNumericLimits<double>::Max();
	for (TActorIterator<ACreatureTerritoryVolume> It(World); It; ++It)
	{
		ACreatureTerritoryVolume* Territory = *It;
		if (Territory && Territory->ContainsPoint(Nest->GetActorLocation(), 50.f))
		{
			const double Volume = Territory->GetTerritoryBox().GetVolume();
			if (Volume < BestVolume)
			{
				Best = Territory;
				BestVolume = Volume;
			}
		}
	}
	CreatureComponent->Territory = Best;
}

void UCreatureNestsCreatureBridge::HandleHurt(const FCreatureNestState& Nest, const FCreatureNestHit& Hit)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (!Hit.bKilled && Now - LastAlertTime < CreatureNestsCreatureBridgePrivate::AlertInterval)
	{
		return;
	}
	LastAlertTime = Now;
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	const ACreatureNestActor* Actor = Nests ? Nests->FindNestActor(Nest.Id) : nullptr;
	// Only nests the player is near (a loaded actor): abstract damage elsewhere alerts nobody.
	if (Actor || Hit.bKilled)
	{
		Alert(Actor ? Actor->GetActorLocation() : Hit.Location);
	}
}

void UCreatureNestsCreatureBridge::Alert(const FVector& Location)
{
	UWorld* World = GetWorld();
	UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	if (!Director || Location.IsZero())
	{
		return;
	}
	const float RadiusSq = FMath::Square(AlertRadius);
	for (UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		const APawn* Pawn = Brain ? Brain->GetPawn() : nullptr;
		if (Pawn && FVector::DistSquared(Pawn->GetActorLocation(), Location) <= RadiusSq)
		{
			Brain->NotifyNoiseHeard(Location, AlertLoudness);
		}
	}
}

void UCreatureNestsCreatureBridge::RefreshAggression()
{
	UWorld* World = GetWorld();
	const UCreatureNestSubsystem* Nests = BoundNests.Get();
	UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	const APawn* Player = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
	if (!Nests || !Director)
	{
		return;
	}
	float Pressure = 0.f;
	if (Player)
	{
		TSet<FGameplayTag> Zones;
		for (TActorIterator<ACreatureTerritoryVolume> It(World); It; ++It)
		{
			const ACreatureTerritoryVolume* Territory = *It;
			if (Territory && Territory->ZoneTag.IsValid() && Territory->ContainsPoint(Player->GetActorLocation()))
			{
				Zones.Add(Territory->ZoneTag);
			}
		}
		for (const FGameplayTag& Zone : Zones)
		{
			Pressure += Nests->GetZonePressure(Zone);
		}
	}
	Director->SetAggressionBoost(CreatureNestsCreatureBridgePrivate::AggressionKey, FMath::Min(MaxAggressionBoost, Pressure * AggressionPerPressure));
}
