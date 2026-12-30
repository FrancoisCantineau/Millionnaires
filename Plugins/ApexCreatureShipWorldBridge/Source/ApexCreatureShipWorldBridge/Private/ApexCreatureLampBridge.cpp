#include "ApexCreatureLampBridge.h"

#include "ApexCreatureSubsystem.h"
#include "Map/Light/LightBase.h"

#include "Components/LightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace ApexCreatureLampBridgePrivate
{
	const FName Source(TEXT("ShipWorld.Lamps"));
	/** Zone volumes answer first. */
	constexpr int32 ResolverPriority = 0;
	constexpr float UpdateInterval = 0.1f;
	/** Lamps come and go with streamed levels. */
	constexpr float CollectInterval = 3.f;
}

bool UApexCreatureLampBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UApexCreatureLampBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UApexCreatureSubsystem* Subsystem = UApexCreatureSubsystem::Get(&InWorld);
	if (!Subsystem)
	{
		return;
	}
	Apex = Subsystem;
	CollectLamps();
	DrankHandle = Subsystem->OnDrankNative.AddUObject(this, &UApexCreatureLampBridge::HandleDrank);

	TWeakObjectPtr<UApexCreatureLampBridge> WeakThis(this);
	Subsystem->AddZoneResolver(ApexCreatureLampBridgePrivate::Source, ApexCreatureLampBridgePrivate::ResolverPriority,
		[WeakThis](const FVector& Location)
		{
			const UApexCreatureLampBridge* Self = WeakThis.Get();
			return Self ? Self->FindZoneFromLamps(Location) : FGameplayTag();
		});

	FTimerManager& Timers = InWorld.GetTimerManager();
	Timers.SetTimer(CollectTimer, FTimerDelegate::CreateUObject(this, &UApexCreatureLampBridge::CollectLamps),
		ApexCreatureLampBridgePrivate::CollectInterval, true);
	Timers.SetTimer(UpdateTimer, FTimerDelegate::CreateUObject(this, &UApexCreatureLampBridge::Update),
		ApexCreatureLampBridgePrivate::UpdateInterval, true);
}

void UApexCreatureLampBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CollectTimer);
		World->GetTimerManager().ClearTimer(UpdateTimer);
	}
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnDrankNative.Remove(DrankHandle);
		Subsystem->AddZoneResolver(ApexCreatureLampBridgePrivate::Source, ApexCreatureLampBridgePrivate::ResolverPriority, nullptr);
	}
	Lamps.Reset();
	Surges.Reset();
	Apex.Reset();
	Super::Deinitialize();
}

void UApexCreatureLampBridge::CollectLamps()
{
	Lamps.Reset();
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ALightBase> It(World); It; ++It)
		{
			Lamps.Add(*It);
		}
	}
}

FGameplayTag UApexCreatureLampBridge::FindZoneFromLamps(const FVector& Location) const
{
	FGameplayTag Zone;
	double BestSquared = FMath::Square(static_cast<double>(ZoneFromLampRadius));
	for (const TWeakObjectPtr<ALightBase>& Weak : Lamps)
	{
		const ALightBase* Lamp = Weak.Get();
		if (!Lamp || !Lamp->ZoneType.IsValid())
		{
			continue;
		}
		const double Squared = FVector::DistSquared(Lamp->GetActorLocation(), Location);
		if (Squared < BestSquared)
		{
			BestSquared = Squared;
			Zone = Lamp->ZoneType;
		}
	}
	return Zone;
}

void UApexCreatureLampBridge::Update()
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	UWorld* World = GetWorld();
	const float Presence = Subsystem ? Subsystem->GetPresence01() : 0.f;
	if (!World || Presence <= 0.f || SurgeBoost <= 0.f)
	{
		RestoreAll();
		return;
	}
	const APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
	const APawn* Creature = Subsystem->GetApexPawn();
	const float RadiusSquared = FMath::Square(SurgeRadius);
	const float Time = World->GetTimeSeconds();

	for (const TWeakObjectPtr<ALightBase>& Weak : Lamps)
	{
		ALightBase* Lamp = Weak.Get();
		if (!Lamp)
		{
			Surges.Remove(Weak);
			continue;
		}
		const FVector Place = Lamp->GetActorLocation();
		const bool bNear = (Player && FVector::DistSquared(Place, Player->GetActorLocation()) <= RadiusSquared)
			|| (Creature && FVector::DistSquared(Place, Creature->GetActorLocation()) <= RadiusSquared);
		FSurge* Surge = Surges.Find(Weak);

		if (!Lamp->IsLit())
		{
			// Dead, sputtering or in emergency: the lamp sets its own intensity when it comes back.
			Surges.Remove(Weak);
			continue;
		}
		if (!bNear)
		{
			if (Surge)
			{
				if (ULightComponent* Light = Surge->Light.Get())
				{
					Light->SetIntensity(Surge->Base);
				}
				Surges.Remove(Weak);
			}
			continue;
		}
		if (!Surge)
		{
			ULightComponent* Light = Lamp->FindComponentByClass<ULightComponent>();
			if (!Light || !Lamp->bAllowAmbientEffects || Lamp->GetActiveConfig().Flicker.bShouldFlicker)
			{
				continue;
			}
			FSurge New;
			New.Light = Light;
			New.Base = Light->Intensity;
			Surge = &Surges.Add(Weak, New);
		}
		if (ULightComponent* Light = Surge->Light.Get())
		{
			// Out of step with its neighbours: a wave runs along the corridor.
			const float Phase = Time / FMath::Max(SurgePeriod, 0.1f) + static_cast<float>(Place.X + Place.Y) / 3000.f;
			const float Wave = 0.6f + 0.4f * FMath::Sin(Phase * UE_TWO_PI);
			Light->SetIntensity(Surge->Base * (1.f + SurgeBoost * Presence * Wave));
		}
	}
}

void UApexCreatureLampBridge::RestoreAll()
{
	for (const TPair<TWeakObjectPtr<ALightBase>, FSurge>& Pair : Surges)
	{
		const ALightBase* Lamp = Pair.Key.Get();
		ULightComponent* Light = Pair.Value.Light.Get();
		if (Lamp && Light && Lamp->IsLit())
		{
			Light->SetIntensity(Pair.Value.Base);
		}
	}
	Surges.Reset();
}

void UApexCreatureLampBridge::HandleDrank(const FVector& Location, float Amount)
{
	for (const TWeakObjectPtr<ALightBase>& Weak : Lamps)
	{
		ALightBase* Lamp = Weak.Get();
		const ULightComponent* Light = Lamp ? Lamp->FindComponentByClass<ULightComponent>() : nullptr;
		if (Light && FVector::Dist(Light->GetComponentLocation(), Location) <= DrunkRadius)
		{
			Lamp->BlinkOut(FMath::FRandRange(static_cast<float>(FMath::Min(DrunkSeconds.X, DrunkSeconds.Y)),
				static_cast<float>(FMath::Max(DrunkSeconds.X, DrunkSeconds.Y))));
		}
	}
}
