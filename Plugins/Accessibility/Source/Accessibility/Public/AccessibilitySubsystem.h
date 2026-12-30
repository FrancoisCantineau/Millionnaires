#pragma once

#include "CoreMinimal.h"
#include "AccessibilitySettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "AccessibilitySubsystem.generated.h"

class FHoldToToggle;

/**
 * Applies what the player chose (UAccessibilityPreferences) and saves it: colours, camera shakes, flashes,
 * keys pressed once instead of held. The sounds written on screen are drawn by USoundCueSubsystem.
 *
 * A menu only calls these functions. Console: access.status.
 */
UCLASS()
class ACCESSIBILITY_API UAccessibilitySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UAccessibilitySubsystem* Get(const UObject* WorldContext);

	/** Correction for a colour vision deficiency. Strength from 0 to 1. */
	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void SetColorVision(EAccessibilityColorVision Type, float Strength);

	/** 1 = as made, 0 = the camera never shakes. */
	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void SetCameraShake(float Scale);

	/** Lights that flicker, lightning, beacons (PlayerComfort in GameplayCore: a plugin has to ask for it). */
	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void SetReduceFlashes(bool bReduce);

	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void SetSoundCues(ESoundCueMode Mode);

	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void SetSoundCueSize(float Size);

	/** One press starts the action, one more stops it. Action: the name of an input tag of the settings. */
	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void SetPressOnce(FName Action, bool bPressOnce);

	UFUNCTION(BlueprintPure, Category = "Accessibility")
	bool IsPressOnce(FName Action) const;

	/** Actions of the settings that exist in this game. */
	UFUNCTION(BlueprintPure, Category = "Accessibility")
	TArray<FName> GetHoldActions() const;

	/** Name of an action, for a menu. */
	static FText GetActionName(FName Action);

	TArray<FString> Describe() const;

	// UTickableWorldSubsystem
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void ApplyColors() const;
	void ApplyFlashes() const;
	void ApplyHoldActions();
	void UpdateCamera() const;
	void Save() const;

	TSharedPtr<FHoldToToggle> HoldToToggle;
	FDelegateHandle DeviceHandle;
};
