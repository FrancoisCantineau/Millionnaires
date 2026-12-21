#include "MetroCreatureBridge.h"

#include "CreatureAITags.h"
#include "CreatureBrainComponent.h"
#include "CreatureTerritoryVolume.h"
#include "Core/GameplayEventContext.h"
#include "Director/CreatureDirectorSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "MetroTags.h"
#include "Modules/ModuleManager.h"
#include "SplineFollowerComponent.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, MetroCreatureBridge)

namespace MetroCreaturePrivate
{
	static const FName BoostKey(TEXT("Metro.StoppedInTunnel"));
}

bool UMetroCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMetroCreatureBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		TWeakObjectPtr<UMetroCreatureBridge> WeakThis(this);
		const TArray<FGameplayTag> Tags = { MetroTags::Event_Metro_Train_EmergencyStop, MetroTags::Event_Metro_Train_Resumed };
		for (const FGameplayTag& Tag : Tags)
		{
			const FDelegateHandle Handle = Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext& Context)
			{
				if (UMetroCreatureBridge* Self = WeakThis.Get())
				{
					Self->HandleTrainEvent(Context);
				}
			});
			BusHandles.Emplace(Tag, Handle);
		}
	}

	// Incidents can calm or wake territories in between: check again now and then.
	InWorld.GetTimerManager().SetTimer(CheckTimer, FTimerDelegate::CreateUObject(this, &UMetroCreatureBridge::Refresh), CheckInterval, true);
}

void UMetroCreatureBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(World))
		{
			for (const TPair<FGameplayTag, FDelegateHandle>& Entry : BusHandles)
			{
				Bus->Unsubscribe(Entry.Key, Entry.Value);
			}
		}
	}
	BusHandles.Reset();
	WokenBrains.Reset();
	DisturbedTrains.Reset();
	Super::Deinitialize();
}

void UMetroCreatureBridge::HandleTrainEvent(const FEventContext& Context)
{
	const AActor* Sender = Context.Sender.Get();
	if (Sender && Sender->GetWorld() == GetWorld())
	{
		Refresh();
	}
}

void UMetroCreatureBridge::Refresh()
{
	UWorld* World = GetWorld();
	UCreatureDirectorSubsystem* Director = World ? World->GetSubsystem<UCreatureDirectorSubsystem>() : nullptr;
	if (!World || !Director)
	{
		return;
	}

	// Trains stopped dead between two stations, in this world.
	TArray<AActor*> StoppedTrains;
	for (TObjectIterator<USplineFollowerComponent> It; It; ++It)
	{
		USplineFollowerComponent* Train = *It;
		if (IsValid(Train) && Train->GetWorld() == World && Train->HasBegunPlay()
			&& Train->GetState() == ESplineFollowerState::EmergencyStopped && Train->GetOwner())
		{
			StoppedTrains.Add(Train->GetOwner());
		}
	}

	// Territories they stand in.
	TSet<const ACreatureTerritoryVolume*> Territories;
	int32 TrainsInTerritory = 0;
	for (AActor* Train : StoppedTrains)
	{
		bool bInside = false;
		for (TActorIterator<ACreatureTerritoryVolume> It(World); It; ++It)
		{
			if (It->ContainsPoint(Train->GetActorLocation(), TerritoryMargin))
			{
				Territories.Add(*It);
				bInside = true;
			}
		}
		if (!bInside)
		{
			continue;
		}
		++TrainsInTerritory;
		if (!DisturbedTrains.Contains(Train))
		{
			// Once per stop: the lights around the train sputter, something is coming.
			DisturbedTrains.Add(Train);
			if (UGameplayEventBus* Bus = UGameplayEventBus::Get(World))
			{
				Bus->Broadcast(CreatureAITags::Event_Threat_Disturb, FEventContext::Make(CreatureAITags::Event_Threat_Disturb, Train));
			}
		}
	}
	for (auto It = DisturbedTrains.CreateIterator(); It; ++It)
	{
		if (!It->IsValid() || !StoppedTrains.Contains(It->Get()))
		{
			It.RemoveCurrent();
		}
	}

	Director->SetAggressionBoost(MetroCreaturePrivate::BoostKey, FMath::Min(MaxBoost, AggressionPerStoppedTrain * TrainsInTerritory));

	for (UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		if (!Brain)
		{
			continue;
		}
		const ACreatureTerritoryVolume* Territory = Brain->GetTerritory();
		const bool bShouldWake = Territory && Territories.Contains(Territory);
		const bool bAwake = Brain->GetStateTags().HasTag(CreatureAITags::State_Awakened);
		if (bShouldWake && !bAwake)
		{
			Brain->AddStateTag(CreatureAITags::State_Awakened);
			WokenBrains.Add(Brain);
		}
		else if (!bShouldWake && WokenBrains.Contains(TWeakObjectPtr<UCreatureBrainComponent>(Brain)))
		{
			// Only the ones we woke: a dark lair keeps its creatures awake (incident bridge).
			Brain->RemoveStateTag(CreatureAITags::State_Awakened);
			WokenBrains.Remove(Brain);
		}
	}
}
