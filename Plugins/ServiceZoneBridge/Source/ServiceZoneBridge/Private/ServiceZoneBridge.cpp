#include "ServiceZoneBridge.h"

#include "Engine/World.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceSubsystem.h"
#include "ZoneResourceSubsystem.h"

bool UServiceZoneBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UServiceZoneBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UServiceSubsystem* Service = InWorld.GetSubsystem<UServiceSubsystem>())
	{
		TWeakObjectPtr<UWorld> WeakWorld(&InWorld);
		Service->SetZoneResolver([WeakWorld](const FVector& Location)
		{
			const UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(WeakWorld.Get());
			return Zones ? Zones->FindZoneAtLocation(Location) : FGameplayTag();
		});
	}
}

void UServiceZoneBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (UServiceSubsystem* Service = World->GetSubsystem<UServiceSubsystem>())
		{
			Service->ClearZoneResolver();
		}
	}
	Super::Deinitialize();
}

EServiceTaskStatus UServiceTask_TakeZoneResource::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	UZoneResourceSubsystem* Zones = UZoneResourceSubsystem::Get(Automaton);
	if (!Zones || !Resource.IsValid())
	{
		return EServiceTaskStatus::Failed;
	}
	FGameplayTag Where = Zone;
	if (!Where.IsValid())
	{
		Where = Automaton->PowerZone.IsValid() ? Automaton->PowerZone : Zones->FindZoneAtLocation(Automaton->GetAutomatonLocation());
	}
	if (!Where.IsValid() || Zones->GetStock(Where, Resource, bIncludeChildZones) + KINDA_SMALL_NUMBER < Amount)
	{
		Automaton->SayRandom(EmptyLines);
		return EServiceTaskStatus::Failed;
	}
	Zones->TakeResource(Where, Resource, Amount, bIncludeChildZones);
	return EServiceTaskStatus::Succeeded;
}

FString UServiceTask_TakeZoneResource::Describe() const
{
	return FString::Printf(TEXT("TakeZoneResource %s x%.1f"), *Resource.ToString(), Amount);
}
