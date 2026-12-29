#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "TensionProfile.h"
#include "TensionSubsystem.generated.h"

struct FEventContext;

UENUM(BlueprintType)
enum class EAtmosphereTensionBand : uint8
{
	Calm,
	Uneasy,
	Tense,
	Panic
};

UENUM(BlueprintType)
enum class EAtmospherePacingPhase : uint8
{
	/** Tension may rise; ambient scares allowed. */
	BuildUp,
	/** The scene peaked. */
	Peak,
	/** Forced calm after a peak: no ambient scares, creatures back off. */
	Relax
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTensionBandChanged, EAtmosphereTensionBand, NewBand, EAtmosphereTensionBand, OldBand);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPacingPhaseChanged, EAtmospherePacingPhase, NewPhase);

/**
 * The fear level of the local player, 0 (calm) to 1 (panic). See UTensionProfile for how it is
 * computed. Everything else (ambience beds, scares, screen feedback, creatures through
 * Event.Atmosphere.*) reads it; nothing needs to be placed in the level.
 *
 * Feed it from anywhere:
 *  - AddImpulse(0.3)            a one-off fright (a door slams, a body found)
 *  - SetSustained("Fog", 0.2)   a lasting source until cleared
 *  - an event on the GameplayEventBus matching a rule of the profile
 *
 * Console: atmo.tension.add <v>, atmo.tension.debug 0/1.
 */
UCLASS()
class ATMOSPHERE_API UTensionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** The subsystem of WorldContext's world (null in editor worlds). */
	static UTensionSubsystem* Get(const UObject* WorldContext);

	// --- Feeding -----------------------------------------------------------------------------

	/** A one-off fright. Negative values calm down. */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Tension")
	void AddImpulse(float Amount);

	/** A lasting source of tension, replaced by the next call with the same Key. */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Tension")
	void SetSustained(FName Key, float Value);

	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Tension")
	void ClearSustained(FName Key);

	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Tension")
	void SetProfile(UTensionProfile* NewProfile);

	/** Ends a peak or a relax now (scripted beats). */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Tension")
	void ForcePhase(EAtmospherePacingPhase Phase);

	/** True: the phases only change through ForcePhase (something else paces the whole game). */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Tension")
	void SetExternalPacing(bool bExternal) { bExternalPacing = bExternal; }

	// --- Reading -----------------------------------------------------------------------------

	/** Raw tension, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	float GetTension() const { return Tension; }

	/** Tension smoothed over time (use it for sound and screen). */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	float GetSmoothedTension() const { return SmoothedTension; }

	/** What a lasting source adds now (0 if none). */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	float GetSustained(FName Key) const { return Sustained.FindRef(Key); }

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	EAtmosphereTensionBand GetBand() const { return Band; }

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	FGameplayTag GetBandTag() const;

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	EAtmospherePacingPhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	bool IsRelaxing() const { return Phase == EAtmospherePacingPhase::Relax; }

	/** Closest threat seen at the last sample (cm), or a huge value. */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	float GetClosestThreatDistance() const { return ClosestThreatDistance; }

	UFUNCTION(BlueprintPure, Category = "Atmosphere|Tension")
	const UTensionProfile* GetProfile() const { return Profile; }

	/** Listener viewpoint: the local player's camera. False if there is none. */
	bool GetListenerViewPoint(FVector& OutLocation, FRotator& OutRotation) const;

	UPROPERTY(BlueprintAssignable, Category = "Atmosphere|Tension")
	FOnTensionBandChanged OnTensionBandChanged;

	UPROPERTY(BlueprintAssignable, Category = "Atmosphere|Tension")
	FOnPacingPhaseChanged OnPacingPhaseChanged;

	static bool bDebugDraw;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTensionProfile> Profile;

	TArray<FTensionEventRule> ActiveRules;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;

	TMap<FName, float> Sustained;
	float Impulse = 0.f;
	float ImpulseHoldLeft = 0.f;
	float ThreatTension = 0.f;
	float ClosestThreatDistance = TNumericLimits<float>::Max();
	float ThreatSampleTimer = 0.f;

	float Tension = 0.f;
	float SmoothedTension = 0.f;
	EAtmosphereTensionBand Band = EAtmosphereTensionBand::Calm;
	EAtmospherePacingPhase Phase = EAtmospherePacingPhase::BuildUp;
	float PhaseTime = 0.f;
	float RelaxDuration = 0.f;
	bool bExternalPacing = false;

	void SubscribeToBus();
	void UnsubscribeFromBus();
	void HandleBusEvent(const FEventContext& Context, int32 RuleIndex);
	void SampleThreats();
	void UpdateBand();
	void UpdatePacing(float DeltaTime);
	void SetPhase(EAtmospherePacingPhase NewPhase);
	void Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag = FGameplayTag()) const;
	void DrawDebug() const;
};
