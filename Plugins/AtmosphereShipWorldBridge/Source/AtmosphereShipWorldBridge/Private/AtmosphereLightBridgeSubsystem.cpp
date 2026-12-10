#include "AtmosphereLightBridgeSubsystem.h"

#include "AtmosphereTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "Map/Light/LightBase.h"
#include "Map/Music/MusicBroadcastSubsystem.h"
#include "Map/Music/MusicSpeaker.h"
#include "Sound/SoundBase.h"
#include "TensionSubsystem.h"
#include "TimerManager.h"

namespace
{
	const FName DarknessKey(TEXT("Darkness"));
	constexpr float DarknessInterval = 0.5f;
}

bool UAtmosphereLightBridgeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UAtmosphereLightBridgeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAtmosphereLightBridgeSubsystem, STATGROUP_Tickables);
}

void UAtmosphereLightBridgeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GI = InWorld.GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	const FGameplayTag Commands[] = {
		AtmosphereTags::Atmosphere_Scare_LightSputter,
		AtmosphereTags::Atmosphere_Scare_LightBlackout,
		AtmosphereTags::Atmosphere_Scare_LightCascade,
		AtmosphereTags::Atmosphere_Scare_SpeakerGlitch };

	TWeakObjectPtr<UAtmosphereLightBridgeSubsystem> WeakThis(this);
	for (const FGameplayTag& Command : Commands)
	{
		const FDelegateHandle Handle = Bus->SubscribeNative(Command, this, [WeakThis, Command](const FEventContext& Context)
		{
			if (UAtmosphereLightBridgeSubsystem* Self = WeakThis.Get())
			{
				Self->HandleScare(Context, Command);
			}
		});
		BusHandles.Emplace(Command, Handle);
	}

	// A creature disturbing the lights (CreatureAI): a sputter around the player it targets.
	const FGameplayTag Disturb = FGameplayTag::RequestGameplayTag(TEXT("Event.Threat.Disturb"), /*ErrorIfNotFound*/ false);
	if (Disturb.IsValid())
	{
		const FDelegateHandle Handle = Bus->SubscribeNative(Disturb, this, [WeakThis](const FEventContext& Context)
		{
			if (UAtmosphereLightBridgeSubsystem* Self = WeakThis.Get())
			{
				FEventContext Centered = Context;
				if (const AActor* Target = Context.Instigator.Get())
				{
					Centered.Location = Target->GetActorLocation();
				}
				Self->HandleScare(Centered, AtmosphereTags::Atmosphere_Scare_LightSputter);
			}
		});
		BusHandles.Emplace(Disturb, Handle);
	}

	// A voice for the ship's intercom (e.g. a lost crewmate calling for help, CrewRescue):
	// every powered speaker plays it once (Payload = sound).
	const FGameplayTag Intercom = FGameplayTag::RequestGameplayTag(TEXT("Event.Intercom.Broadcast"), /*ErrorIfNotFound*/ false);
	if (Intercom.IsValid())
	{
		const FDelegateHandle Handle = Bus->SubscribeNative(Intercom, this, [WeakThis](const FEventContext& Context)
		{
			UAtmosphereLightBridgeSubsystem* Self = WeakThis.Get();
			USoundBase* Voice = Cast<USoundBase>(Context.Payload.Get());
			UWorld* World = Self ? Self->GetWorld() : nullptr;
			UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
			if (UMusicBroadcastSubsystem* Broadcast = (Voice && Instance) ? Instance->GetSubsystem<UMusicBroadcastSubsystem>() : nullptr)
			{
				Broadcast->PlayOneShot(Voice, FGameplayTag());
			}
		});
		BusHandles.Emplace(Intercom, Handle);
	}
}

void UAtmosphereLightBridgeSubsystem::Deinitialize()
{
	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();
	if (UTensionSubsystem* Tension = UTensionSubsystem::Get(this))
	{
		Tension->ClearSustained(DarknessKey);
	}
	Super::Deinitialize();
}

void UAtmosphereLightBridgeSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DarknessTimer -= DeltaTime;
	if (DarknessTimer <= 0.f)
	{
		DarknessTimer = DarknessInterval;
		UpdateDarkness();
	}
}

void UAtmosphereLightBridgeSubsystem::GatherLitLamps(const FVector& Center, float Radius, TArray<ALightBase*>& OutLamps) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float RadiusSq = FMath::Square(Radius);
	for (TActorIterator<ALightBase> It(World); It; ++It)
	{
		ALightBase* Lamp = *It;
		if (IsValid(Lamp) && Lamp->bAllowAmbientEffects && Lamp->IsLit()
			&& FVector::DistSquared(Lamp->GetActorLocation(), Center) <= RadiusSq)
		{
			OutLamps.Add(Lamp);
		}
	}
	OutLamps.Sort([Center](const ALightBase& A, const ALightBase& B)
	{
		return FVector::DistSquared(A.GetActorLocation(), Center) < FVector::DistSquared(B.GetActorLocation(), Center);
	});
}

void UAtmosphereLightBridgeSubsystem::HandleScare(const FEventContext& Context, FGameplayTag Command)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (Command == AtmosphereTags::Atmosphere_Scare_SpeakerGlitch)
	{
		USoundBase* Sound = Cast<USoundBase>(Context.Payload.Get());
		AMusicSpeaker* Closest = nullptr;
		float ClosestSq = FMath::Square(3000.f);
		for (TActorIterator<AMusicSpeaker> It(World); It; ++It)
		{
			const float DistSq = FVector::DistSquared(It->GetActorLocation(), Context.Location);
			if (DistSq < ClosestSq)
			{
				ClosestSq = DistSq;
				Closest = *It;
			}
		}
		if (Closest && Sound)
		{
			Closest->PlayOneShot(Sound);
		}
		return;
	}

	const bool bCascade = Command == AtmosphereTags::Atmosphere_Scare_LightCascade;
	TArray<ALightBase*> Lamps;
	GatherLitLamps(Context.Location, bCascade ? CascadeRadius : ScareRadius, Lamps);
	if (Lamps.Num() == 0)
	{
		return;
	}

	if (Command == AtmosphereTags::Atmosphere_Scare_LightSputter)
	{
		for (int32 Index = 0; Index < FMath::Min(SputterCount, Lamps.Num()); ++Index)
		{
			Lamps[Index]->Sputter(FMath::FRandRange(0.35f, 1.2f));
		}
	}
	else if (Command == AtmosphereTags::Atmosphere_Scare_LightBlackout)
	{
		const float OffSeconds = FMath::FRandRange(1.5f, 4.f); // same for all: one breaker tripping
		for (ALightBase* Lamp : Lamps)
		{
			Lamp->BlinkOut(OffSeconds);
		}
	}
	else if (bCascade)
	{
		const float OffSeconds = FMath::FRandRange(3.f, 5.f);
		for (int32 Index = 0; Index < Lamps.Num(); ++Index)
		{
			TWeakObjectPtr<ALightBase> WeakLamp(Lamps[Index]);
			// Later lamps stay dark a little less, so the light comes back from the far end.
			const float LampOff = FMath::Max(0.5f, OffSeconds - Index * CascadeStepSeconds * 0.5f);
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [WeakLamp, LampOff]()
			{
				if (ALightBase* Lamp = WeakLamp.Get())
				{
					Lamp->BlinkOut(LampOff);
				}
			}), FMath::Max(0.01f, Index * CascadeStepSeconds), false);
		}
	}
}

void UAtmosphereLightBridgeSubsystem::UpdateDarkness()
{
	UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	UWorld* World = GetWorld();
	FVector Listener;
	FRotator View;
	if (!Tension || !World || !Tension->GetListenerViewPoint(Listener, View))
	{
		return;
	}

	float Light = 0.f;
	const float ReachSq = FMath::Square(LightReach);
	for (TActorIterator<ALightBase> It(World); It; ++It)
	{
		ALightBase* Lamp = *It;
		if (!IsValid(Lamp) || !Lamp->IsLit())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(Lamp->GetActorLocation(), Listener);
		if (DistSq < ReachSq)
		{
			Light += 1.f - FMath::Sqrt(DistSq) / LightReach;
		}
	}

	const UTensionProfile* Profile = Tension->GetProfile();
	const float DarknessTension = Profile ? Profile->DarknessTension : 0.15f;
	// Gradual: half dark gives half the darkness tension.
	const float Darkness = 1.f - FMath::Clamp(Light / FMath::Max(0.01f, DarknessThreshold), 0.f, 1.f);
	Tension->SetSustained(DarknessKey, Darkness * DarknessTension);
}
