#include "StealthSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "HidingSpotComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "NoiseSurfaceVolume.h"
#include "StealthComponent.h"
#include "StealthSettings.h"
#include "StealthTags.h"
#include "TimerManager.h"

UStealthSubsystem* UStealthSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UStealthSubsystem>() : nullptr;
}

bool UStealthSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStealthSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayNoiseSubsystem* Noises = UGameplayNoiseSubsystem::Get(&InWorld))
	{
		FilterHandle = Noises->OnFilterNoise.AddUObject(this, &UStealthSubsystem::FilterNoise);
		NoiseHandle = Noises->OnNoise.AddUObject(this, &UStealthSubsystem::HandleNoise);
	}
	// On a timer: the player may change bodies (crew relay).
	InWorld.GetTimerManager().SetTimer(EnsureTimer, FTimerDelegate::CreateUObject(this, &UStealthSubsystem::EnsurePlayerComponent), 0.5f, true, 0.1f);
}

void UStealthSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EnsureTimer);
		if (UGameplayNoiseSubsystem* Noises = World->GetSubsystem<UGameplayNoiseSubsystem>())
		{
			Noises->OnFilterNoise.Remove(FilterHandle);
			Noises->OnNoise.Remove(NoiseHandle);
		}
	}
	Spots.Reset();
	Surfaces.Reset();
	Super::Deinitialize();
}

void UStealthSubsystem::EnsurePlayerComponent()
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player || UStealthComponent::Find(Player))
	{
		return;
	}
	UStealthComponent* Added = NewObject<UStealthComponent>(Player, UStealthComponent::DefaultName);
	Player->AddInstanceComponent(Added);
	Added->RegisterComponent();
}

UStealthComponent* UStealthSubsystem::GetPlayerStealth() const
{
	return UStealthComponent::Find(UGameplayStatics::GetPlayerPawn(this, 0));
}

void UStealthSubsystem::RegisterSpot(UHidingSpotComponent* Spot)
{
	Spots.AddUnique(Spot);
}

void UStealthSubsystem::UnregisterSpot(UHidingSpotComponent* Spot)
{
	Spots.Remove(Spot);
}

TArray<UHidingSpotComponent*> UStealthSubsystem::GetSpotsNear(FVector Location, float Radius) const
{
	TArray<UHidingSpotComponent*> Near;
	for (const TWeakObjectPtr<UHidingSpotComponent>& Weak : Spots)
	{
		UHidingSpotComponent* Spot = Weak.Get();
		if (Spot && FVector::DistSquared(Spot->GetComponentLocation(), Location) <= FMath::Square(Radius))
		{
			Near.Add(Spot);
		}
	}
	return Near;
}

void UStealthSubsystem::RegisterSurface(ANoiseSurfaceVolume* Surface)
{
	Surfaces.AddUnique(Surface);
}

void UStealthSubsystem::UnregisterSurface(ANoiseSurfaceVolume* Surface)
{
	Surfaces.Remove(Surface);
}

float UStealthSubsystem::GetMaskingAt(FVector Location) const
{
	float Masking = 0.f;
	OnGatherMasking.Broadcast(Location, Masking);
	return FMath::Clamp(Masking, 0.f, 1.f);
}

void UStealthSubsystem::FilterNoise(FGameplayNoise& Noise)
{
	if (UStealthSettings::Get()->StepNoises.Contains(Noise.Tag))
	{
		for (const TWeakObjectPtr<ANoiseSurfaceVolume>& Weak : Surfaces)
		{
			const ANoiseSurfaceVolume* Surface = Weak.Get();
			if (!Surface || !Surface->ContainsLocation(Noise.Location))
			{
				continue;
			}
			Noise.Loudness *= Surface->StepScale;
			// Louder than usual: heard from further than usual too.
			Noise.MaxRange *= FMath::Max(1.f, Surface->StepScale);
			const double Time = GetWorld()->GetTimeSeconds();
			if (Surface->StepScale > 1.f && Time - LastNoisyFloorEvent > 0.3)
			{
				LastNoisyFloorEvent = Time;
				if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
				{
					Bus->PublishEventWithDetails(StealthTags::Event_NoisyFloor, Noise.Source, FGameplayTagContainer(), Noise.Loudness, NAME_None, Noise.Source);
				}
			}
			break;
		}
	}
	// Taken away, not scaled: a whisper disappears under the hum, a shot does not.
	Noise.Loudness -= FMath::Min(GetMaskingAt(Noise.Location), Noise.Loudness);
}

void UStealthSubsystem::HandleNoise(const FGameplayNoise& Noise)
{
	if (UStealthComponent* Stealth = UStealthComponent::Find(Noise.Source))
	{
		Stealth->NoteNoise(Noise);
	}
}

// ---- Console -------------------------------------------------------------------------------------

static FAutoConsoleCommandWithWorldAndArgs GStealthStatusCmd(
	TEXT("stealth.status"),
	TEXT("Exposure, noise, breath and hiding spots around the player."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UStealthSubsystem* Subsystem = UStealthSubsystem::Get(World);
		const UStealthComponent* Stealth = Subsystem ? Subsystem->GetPlayerStealth() : nullptr;
		if (!Stealth)
		{
			UE_LOG(LogTemp, Display, TEXT("stealth.status: no player with a Stealth component."));
			return;
		}
		const FVector Here = Stealth->GetOwner()->GetActorLocation();
		UE_LOG(LogTemp, Display, TEXT("exposure %.2f, noise %.2f, lamp %s (glow %.2f), masking %.2f, breath %.2f%s, exertion %.2f, %s, carrying %d, %d spot(s) within 20 m"),
			Stealth->GetExposure01(), Stealth->GetNoise01(), Stealth->CarriesLight() ? TEXT("on") : TEXT("off"), Stealth->GetGlow(),
			Subsystem->GetMaskingAt(Here), Stealth->GetBreath01(), Stealth->IsHoldingBreath() ? TEXT(" (held)") : TEXT(""), Stealth->GetExertion01(),
			Stealth->IsHidden() ? (Stealth->IsConcealed() ? TEXT("hidden") : TEXT("hidden but showing light")) : TEXT("in the open"),
			Stealth->GetCarriedCount(), Subsystem->GetSpotsNear(Here, 2000.f).Num());
	}));

static FAutoConsoleCommandWithWorldAndArgs GStealthCarryCmd(
	TEXT("stealth.carry"),
	TEXT("Fills the player's hands with cans to throw."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		const UStealthSubsystem* Subsystem = UStealthSubsystem::Get(World);
		UStealthComponent* Stealth = Subsystem ? Subsystem->GetPlayerStealth() : nullptr;
		while (Stealth && Stealth->Carry(FThrowableKind()))
		{
		}
	}));
