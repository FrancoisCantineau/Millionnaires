#include "ZeroGravitySubsystem.h"

#include "ZeroGravityModule.h"
#include "ZeroGravityPropComponent.h"
#include "ZeroGravityTags.h"
#include "ZeroGravityVolume.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"

UZeroGravitySubsystem* UZeroGravitySubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UZeroGravitySubsystem>() : nullptr;
}

bool UZeroGravitySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ---- Requests ----

void UZeroGravitySubsystem::SetAreaState(const FGameplayTag& Area, EZeroGravityState State, FName Source)
{
	FZeroGravityAreaRequest* Existing = Requests.FindByPredicate([&](const FZeroGravityAreaRequest& Request)
	{
		return Request.Source == Source && Request.Area == Area;
	});
	if (Existing)
	{
		if (Existing->State == State)
		{
			return;
		}
		Existing->State = State;
	}
	else
	{
		FZeroGravityAreaRequest& Request = Requests.AddDefaulted_GetRef();
		Request.Area = Area;
		Request.Source = Source;
		Request.State = State;
	}
	RefreshVolumes();
}

void UZeroGravitySubsystem::ClearAreaState(const FGameplayTag& Area, FName Source)
{
	const int32 Removed = Requests.RemoveAll([&](const FZeroGravityAreaRequest& Request)
	{
		return Request.Source == Source && Request.Area == Area;
	});
	if (Removed > 0)
	{
		RefreshVolumes();
	}
}

void UZeroGravitySubsystem::ClearSource(FName Source)
{
	const int32 Removed = Requests.RemoveAll([&](const FZeroGravityAreaRequest& Request)
	{
		return Request.Source == Source;
	});
	if (Removed > 0)
	{
		RefreshVolumes();
	}
}

void UZeroGravitySubsystem::ClearAll()
{
	if (Requests.Num() > 0)
	{
		Requests.Reset();
		RefreshVolumes();
	}
}

EZeroGravityState UZeroGravitySubsystem::ComputeStateFor(const AZeroGravityVolume* Volume) const
{
	if (!Volume)
	{
		return EZeroGravityState::Normal;
	}
	EZeroGravityState Worst = Volume->DefaultState;
	for (const FZeroGravityAreaRequest& Request : Requests)
	{
		const bool bReaches = !Request.Area.IsValid()
			|| (Volume->AreaTag.IsValid() && Volume->AreaTag.MatchesTag(Request.Area));
		if (bReaches && static_cast<uint8>(Request.State) > static_cast<uint8>(Worst))
		{
			Worst = Request.State;
		}
	}
	return Worst;
}

void UZeroGravitySubsystem::RefreshVolumes()
{
	// Copy: applying a state may broadcast, and a listener may add or remove volumes.
	const TArray<TWeakObjectPtr<AZeroGravityVolume>> Snapshot = Volumes;
	for (const TWeakObjectPtr<AZeroGravityVolume>& Weak : Snapshot)
	{
		AZeroGravityVolume* Volume = Weak.Get();
		if (!Volume)
		{
			continue;
		}
		const EZeroGravityState NewState = ComputeStateFor(Volume);
		if (NewState != Volume->GetState())
		{
			Volume->ApplyState(NewState, false);
			NotifyStateChanged(Volume, NewState);
		}
	}
}

// ---- Reading ----

AZeroGravityVolume* UZeroGravitySubsystem::FindVolumeAt(FVector Location) const
{
	AZeroGravityVolume* Best = nullptr;
	for (const TWeakObjectPtr<AZeroGravityVolume>& Weak : Volumes)
	{
		AZeroGravityVolume* Volume = Weak.Get();
		if (Volume && Volume->ContainsLocation(Location)
			&& (!Best || Volume->GetGravityScale() < Best->GetGravityScale()))
		{
			Best = Volume;
		}
	}
	return Best;
}

float UZeroGravitySubsystem::GetGravityScaleAt(FVector Location) const
{
	const AZeroGravityVolume* Volume = FindVolumeAt(Location);
	return Volume ? Volume->GetGravityScale() : 1.0f;
}

bool UZeroGravitySubsystem::IsWeightlessAt(FVector Location) const
{
	const AZeroGravityVolume* Volume = FindVolumeAt(Location);
	return Volume && Volume->IsWeightless();
}

TArray<AZeroGravityVolume*> UZeroGravitySubsystem::GetVolumes(const FGameplayTag& Area) const
{
	TArray<AZeroGravityVolume*> Result;
	for (const TWeakObjectPtr<AZeroGravityVolume>& Weak : Volumes)
	{
		AZeroGravityVolume* Volume = Weak.Get();
		if (Volume && (!Area.IsValid() || (Volume->AreaTag.IsValid() && Volume->AreaTag.MatchesTag(Area))))
		{
			Result.Add(Volume);
		}
	}
	return Result;
}

// ---- Registration ----

void UZeroGravitySubsystem::RegisterVolume(AZeroGravityVolume* Volume)
{
	if (!Volume)
	{
		return;
	}
	Volumes.AddUnique(Volume);
	const EZeroGravityState InitialState = ComputeStateFor(Volume);
	Volume->ApplyState(InitialState, true);
	if (InitialState != EZeroGravityState::Normal)
	{
		NotifyStateChanged(Volume, InitialState);
	}
}

void UZeroGravitySubsystem::UnregisterVolume(AZeroGravityVolume* Volume)
{
	Volumes.RemoveAll([Volume](const TWeakObjectPtr<AZeroGravityVolume>& Weak)
	{
		return !Weak.IsValid() || Weak.Get() == Volume;
	});
}

void UZeroGravitySubsystem::RegisterProp(UZeroGravityPropComponent* Prop)
{
	if (Prop)
	{
		Props.AddUnique(Prop);
	}
}

void UZeroGravitySubsystem::UnregisterProp(UZeroGravityPropComponent* Prop)
{
	Props.RemoveAll([Prop](const TWeakObjectPtr<UZeroGravityPropComponent>& Weak)
	{
		return !Weak.IsValid() || Weak.Get() == Prop;
	});
}

void UZeroGravitySubsystem::GetPropsInside(const AZeroGravityVolume* Volume, TArray<UZeroGravityPropComponent*>& OutProps) const
{
	if (!Volume)
	{
		return;
	}
	for (const TWeakObjectPtr<UZeroGravityPropComponent>& Weak : Props)
	{
		UZeroGravityPropComponent* Prop = Weak.Get();
		const UPrimitiveComponent* Mesh = Prop ? Prop->GetPropMesh() : nullptr;
		if (Mesh && !Prop->IsReleased() && Volume->ContainsLocation(Mesh->GetComponentLocation()))
		{
			OutProps.Add(Prop);
		}
	}
}

// ---- Notifications ----

void UZeroGravitySubsystem::NotifyStateChanged(AZeroGravityVolume* Volume, EZeroGravityState NewState)
{
	OnAreaStateChanged.Broadcast(Volume, NewState);
	PublishAreaEvent(ZeroGravityTags::Event_Gravity_StateChanged, Volume, static_cast<float>(static_cast<uint8>(NewState)));
}

void UZeroGravitySubsystem::NotifyWeightlessChanged(AZeroGravityVolume* Volume, bool bWeightless)
{
	OnWeightlessChanged.Broadcast(Volume, bWeightless);
	PublishAreaEvent(bWeightless ? ZeroGravityTags::Event_Gravity_Lost : ZeroGravityTags::Event_Gravity_Restored,
		Volume, Volume ? Volume->GetGravityScale() : 1.0f);
}

void UZeroGravitySubsystem::NotifyWarning(AZeroGravityVolume* Volume)
{
	PublishAreaEvent(ZeroGravityTags::Event_Gravity_Warning, Volume, Volume ? Volume->GetGravityScale() : 0.0f);
}

void UZeroGravitySubsystem::PublishAreaEvent(const FGameplayTag& EventTag, AZeroGravityVolume* Volume, float Magnitude) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus || !Volume)
	{
		return;
	}
	FGameplayTagContainer Tags;
	if (Volume->AreaTag.IsValid())
	{
		Tags.AddTag(Volume->AreaTag);
	}
	const FName AreaName = Volume->AreaTag.IsValid() ? Volume->AreaTag.GetTagName() : NAME_None;
	Bus->PublishEventWithDetails(EventTag, Volume, Tags, Magnitude, AreaName, Volume);
}
