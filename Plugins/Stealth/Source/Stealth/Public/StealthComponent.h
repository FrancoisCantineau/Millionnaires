#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ISaveable.h"
#include "GameplayTagContainer.h"
#include "Interfaces/ActionGateInterface.h"
#include "Interfaces/InputReceiverInterface.h"
#include "ThrowableProp.h"
#include "StealthComponent.generated.h"

class ACharacter;
class APlayerController;
class UHidingSpotComponent;
struct FGameplayNoise;

USTRUCT()
struct STEALTH_API FStealthSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FThrowableKind> Carried;
};

/**
 * How well a character hides, and what it can do about it.
 *  - Exposure: light on it, its lamp, its stance, its speed. Noise: what it just made.
 *  - Holds its breath (input Action.Breath, held). In a hiding spot it breathes, and that is heard up close;
 *    louder after a run. Held too long, it gasps.
 *  - Throws what it picked up (input Action.Throw): whatever listens goes and looks there.
 *  - Gets into a hiding spot (UHidingSpotComponent) and out of it (Interact or Jump).
 *
 * Added by itself to whoever the player controls (UStealthSubsystem) and to the characters that are saved.
 * It decides nothing about who notices: an AI asks GetExposure01, IsConcealed..., through a bridge.
 */
UCLASS(ClassGroup = (Stealth), meta = (BlueprintSpawnableComponent))
class STEALTH_API UStealthComponent : public UActorComponent, public IInputReceiverInterface, public IActionGateInterface, public ISaveable
{
	GENERATED_BODY()

public:
	UStealthComponent();

	/** Name of the component when it is added at runtime: also its name in the save. */
	static const FName DefaultName;

	static UStealthComponent* Find(const AActor* Actor);

	// ---- State ----

	/** 0 = in the dark, crouched, still. 1 = in full view. */
	UFUNCTION(BlueprintPure, Category = "Stealth")
	float GetExposure01() const { return Exposure; }

	/** Loudness of the noises it just made, fading. 1 = heard from as far as anything hears. */
	UFUNCTION(BlueprintPure, Category = "Stealth")
	float GetNoise01() const;

	/** Seconds since it last made a noise at least this loud. */
	UFUNCTION(BlueprintPure, Category = "Stealth")
	float GetSecondsSinceNoise() const;

	UFUNCTION(BlueprintPure, Category = "Stealth")
	bool IsHidden() const { return Spot != nullptr; }

	/** Hidden, and nothing shows: a lit lamp under a bed gives it away, behind a locker door it does not. */
	UFUNCTION(BlueprintPure, Category = "Stealth")
	bool IsConcealed() const;

	UFUNCTION(BlueprintPure, Category = "Stealth")
	UHidingSpotComponent* GetHidingSpot() const { return Spot; }

	UFUNCTION(BlueprintPure, Category = "Stealth")
	bool IsCrouchedOrLower() const;

	// ---- Lamp ----

	/** It carries a light that is on. */
	UFUNCTION(BlueprintPure, Category = "Stealth|Lamp")
	bool CarriesLight() const { return bCarriesLight; }

	/** How much its lamp shows: the lowest value set, 1 when nothing dims it. */
	UFUNCTION(BlueprintPure, Category = "Stealth|Lamp")
	float GetGlow() const;

	/** Whoever knows the lamp says how much of it shows (dimmed, covered). 1 = forgets this source. */
	UFUNCTION(BlueprintCallable, Category = "Stealth|Lamp")
	void SetGlow(FName Source, float Glow);

	// ---- Breath ----

	UFUNCTION(BlueprintCallable, Category = "Stealth|Breath")
	bool HoldBreath();

	UFUNCTION(BlueprintCallable, Category = "Stealth|Breath")
	void ReleaseBreath();

	UFUNCTION(BlueprintPure, Category = "Stealth|Breath")
	bool IsHoldingBreath() const { return bHoldingBreath; }

	/** Air left, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Stealth|Breath")
	float GetBreath01() const { return Breath; }

	/** 0 = rested, 1 = out of breath. */
	UFUNCTION(BlueprintPure, Category = "Stealth|Breath")
	float GetExertion01() const { return Exertion; }

	// ---- Hiding ----

	/** Gets into Spot. False if it cannot now: taken, not on its feet, already hidden. */
	UFUNCTION(BlueprintCallable, Category = "Stealth|Hiding")
	bool Hide(UHidingSpotComponent* NewSpot);

	/** Gets out, back to where it came from. */
	UFUNCTION(BlueprintCallable, Category = "Stealth|Hiding")
	void Leave();

	/** Finder opens the spot and pulls it out. */
	UFUNCTION(BlueprintCallable, Category = "Stealth|Hiding")
	void PullOut(AActor* Finder);

	// ---- Throwing ----

	/** False if the hands are full. */
	UFUNCTION(BlueprintCallable, Category = "Stealth|Throwing")
	bool Carry(const FThrowableKind& Kind);

	UFUNCTION(BlueprintPure, Category = "Stealth|Throwing")
	bool CanCarryMore() const;

	UFUNCTION(BlueprintPure, Category = "Stealth|Throwing")
	int32 GetCarriedCount() const { return Carried.Num(); }

	/** The next one to be thrown. */
	UFUNCTION(BlueprintPure, Category = "Stealth|Throwing")
	FText GetCarriedName() const;

	UFUNCTION(BlueprintCallable, Category = "Stealth|Throwing")
	AThrowableProp* Throw();

	/** Called by the subsystem for each noise this character made. */
	void NoteNoise(const FGameplayNoise& Noise);

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	//~ IActionGateInterface
	virtual bool CanPerformAction(const FGameplayTag& ActionTag) const override;

	//~ ISaveable (what it carries; a game saved in a hiding spot resumes next to it)
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	ACharacter* GetCharacter() const;
	APlayerController* GetPlayerController() const;
	double Now() const;
	void UpdateExposure();
	void UpdateBreath(float DeltaTime);
	void MakeNoise(float Loudness, FName Tag) const;
	void Publish(const FGameplayTag& Tag, float Magnitude = 0.f, FName Name = NAME_None, AActor* Instigator = nullptr) const;
	/** Gives the body back its movement, collision and view. bPutBack: also moves it out of the spot. */
	void EndHiding(bool bPutBack);
	void LimitView(const UHidingSpotComponent& InSpot);
	void FreeView();

	float Exposure = 1.f;
	float LastNoiseLoudness = 0.f;
	double LastNoiseTime = -1000.0;

	bool bCarriesLight = false;
	TMap<FName, float> Glows;
	double NextLightCheck = 0.0;
	float LightOnMe = 0.f;

	float Breath = 1.f;
	float Exertion = 0.f;
	bool bHoldingBreath = false;
	double NextBreathTime = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<UHidingSpotComponent> Spot;

	/** Where it stood before getting in, and where the spot put it. */
	FVector ReturnLocation = FVector::ZeroVector;
	FVector HiddenLocation = FVector::ZeroVector;
	double HiddenSince = 0.0;

	/** Limits of the view before the hiding spot. */
	FVector4f FreeViewLimits = FVector4f(-90.f, 90.f, 0.f, 360.f);
	bool bViewLimited = false;
	TWeakObjectPtr<APlayerController> LimitedController;

	UPROPERTY(Transient)
	TArray<FThrowableKind> Carried;

	FInputPressFilter LeavePress;
	FInputPressFilter ThrowPress;
};
