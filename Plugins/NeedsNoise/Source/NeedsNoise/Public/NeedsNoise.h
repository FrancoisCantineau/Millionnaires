#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeedsNoise.generated.h"

/** The stomach of somebody hungry is heard. Sender = who, Magnitude = loudness. */
NEEDSNOISE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Need_Growl);

/** While a need is in this stage, its owner makes a noise now and then. */
USTRUCT(BlueprintType)
struct NEEDSNOISE_API FNeedNoise
{
	GENERATED_BODY()

	/** Stage (or parent of stages): Need.Hunger.Famished. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs")
	FGameplayTag StageTag;

	/** Seconds between two noises, picked in this range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs")
	FVector2D Interval = FVector2D(50.f, 110.f);

	/** For the AI (footsteps are around 0.3 to 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Needs", meta = (ClampMin = "0.0"))
	float Loudness = 0.35f;
};

/** Project Settings > Game > Needs: Noise. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Needs: Noise"))
class NEEDSNOISE_API UNeedsNoiseSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeedsNoiseSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Needs", meta = (TitleProperty = "StageTag"))
	TArray<FNeedNoise> Noises;
};

/**
 * Hunger gives the player away: famished, the stomach growls now and then, loud enough for a creature
 * nearby. Follows whoever the player controls, no component to add. The sound is played by whoever
 * listens to Event.Need.Growl. Disable this plugin: hunger is silent.
 */
UCLASS()
class NEEDSNOISE_API UNeedsNoiseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Check();

	FTimerHandle CheckTimer;
	/** Seconds before the next noise; below 0 = nobody is hungry enough. */
	float SecondsLeft = -1.f;
	FGameplayTag CurrentStage;
};
