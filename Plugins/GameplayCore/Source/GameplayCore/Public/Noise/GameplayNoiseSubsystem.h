#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayNoiseSubsystem.generated.h"

class AActor;

/** One noise made in the world: a step, a door, a shot, a thrown can. */
USTRUCT(BlueprintType)
struct GAMEPLAYCORE_API FGameplayNoise
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Noise")
	FVector Location = FVector::ZeroVector;

	/** 1 = heard at the full hearing range of whoever listens, 0.5 = at half of it. */
	UPROPERTY(BlueprintReadWrite, Category = "Noise")
	float Loudness = 0.f;

	/** Who made it: a pawn, a machine, a door. Never null once reported. */
	UPROPERTY(BlueprintReadWrite, Category = "Noise")
	TObjectPtr<AActor> Source;

	/** Never heard beyond this (cm). 0 = no limit but the listener's own range. */
	UPROPERTY(BlueprintReadWrite, Category = "Noise")
	float MaxRange = 0.f;

	/** What kind of noise (Footstep, Landing, Door, Gunshot...). */
	UPROPERTY(BlueprintReadWrite, Category = "Noise")
	FName Tag;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnFilterGameplayNoise, FGameplayNoise& /*Noise*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnGameplayNoise, const FGameplayNoise& /*Noise*/);

/**
 * The one way to make a noise the AI can hear. Everything that is loud calls Report instead of the
 * engine's hearing sense, so that one place can muffle it (machines humming, a noisy floor) and one
 * place can listen to it (how loud was the player just now?), whoever made it.
 *
 *   UGameplayNoiseSubsystem::Report(this, Location, 0.6f, Door, 0.f, TEXT("Door"));
 *
 * This is about what the AI perceives; it plays no sound.
 */
UCLASS()
class GAMEPLAYCORE_API UGameplayNoiseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGameplayNoiseSubsystem* Get(const UObject* WorldContext);

	/** Without a Source, the noise belongs to the actor WorldContext is, or is part of. */
	UFUNCTION(BlueprintCallable, Category = "Noise", meta = (WorldContext = "WorldContext", AdvancedDisplay = "MaxRange,Tag"))
	static void Report(const UObject* WorldContext, FVector Location, float Loudness, AActor* Source, float MaxRange = 0.f, FName Tag = NAME_None);

	/** Before anything hears it: change the loudness, 0 or less silences it. */
	FOnFilterGameplayNoise OnFilterNoise;

	/** Once filtered, as the AI is about to hear it. */
	FOnGameplayNoise OnNoise;
};
