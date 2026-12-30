#include "AtmosphereZoneBridge.h"

#include "AmbienceProfile.h"
#include "AmbienceZoneVolume.h"
#include "ZoneVolume.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

bool UAtmosphereZoneBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAtmosphereZoneBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (Ambiences.Num() == 0 || InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// On the timer from the first time too: the actors have begun play by then.
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UAtmosphereZoneBridge::Refresh),
		FMath::Max(0.25f, RefreshSeconds), true, 0.05f);
}

void UAtmosphereZoneBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	Mirrors.Reset();
	Super::Deinitialize();
}

void UAtmosphereZoneBridge::Refresh()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (auto It = Mirrors.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			if (AAmbienceZoneVolume* Orphan = It.Value().Get())
			{
				Orphan->Destroy();
			}
			It.RemoveCurrent();
		}
	}
	for (TActorIterator<AZoneVolume> It(World); It; ++It)
	{
		AZoneVolume* Zone = *It;
		if (!Mirrors.Contains(Zone))
		{
			const FAtmosphereZoneAmbience* Ambience = FindAmbience(Zone->ZoneTag);
			Mirrors.Add(Zone, Ambience ? SpawnFor(*Zone, *Ambience) : nullptr);
		}
	}
}

const FAtmosphereZoneAmbience* UAtmosphereZoneBridge::FindAmbience(const FGameplayTag& Zone) const
{
	const FAtmosphereZoneAmbience* Best = nullptr;
	for (const FAtmosphereZoneAmbience& Candidate : Ambiences)
	{
		if (Candidate.Zone.IsValid() && Zone.MatchesTag(Candidate.Zone) && (!Best || Candidate.Zone.MatchesTag(Best->Zone)))
		{
			Best = &Candidate;
		}
	}
	return Best;
}

AAmbienceZoneVolume* UAtmosphereZoneBridge::SpawnFor(const AZoneVolume& Zone, const FAtmosphereZoneAmbience& Ambience) const
{
	UWorld* World = GetWorld();
	const UBoxComponent* Box = Zone.GetBox();
	UAmbienceProfile* Profile = Ambience.Profile.LoadSynchronous();
	if (!World || !Box || !Profile)
	{
		return nullptr;
	}
	const FTransform Shape = Box->GetComponentTransform();
	AAmbienceZoneVolume* Volume = World->SpawnActorDeferred<AAmbienceZoneVolume>(AAmbienceZoneVolume::StaticClass(), Shape,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Volume)
	{
		return nullptr;
	}
	Volume->SetFlags(RF_Transient);
	Volume->Bounds->SetBoxExtent(Box->GetUnscaledBoxExtent());
	Volume->Profile = Profile;
	Volume->UnpoweredProfile = Ambience.UnpoweredProfile.LoadSynchronous();
	Volume->ZoneTag = Zone.ZoneTag;
	Volume->Priority = Zone.Priority + PriorityOffset;
	Volume->FinishSpawning(Shape);
	return Volume;
}
