#pragma once

#include "CoreMinimal.h"
#include "PauseMenuTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PauseMenuOptions.generated.h"

class APlayerController;
class UCameraComponent;
class UInputAction;
class UPauseMenuKeys;
class UPauseMenuLookModifier;
class USoundMix;
struct FPauseMenuLanguage;

/**
 * The player's options: keeps them (GameUserSettings.ini), applies them to the game, and offers them as
 * rows to the pause menu. Works without the menu: call the functions from your own screen.
 *
 * Nothing to edit in the assets: look actions get a modifier and mapping contexts their new keys while
 * the game runs; sound classes are turned down by a sound mix made here; the field of view is that of
 * the camera of the character being played.
 */
UCLASS()
class PAUSEMENU_API UPauseMenuOptions : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- Controls ----

	/** 1 = the game's own. */
	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetMouseSensitivity(float Sensitivity);

	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetStickSensitivity(float Sensitivity);

	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetInvertMouse(bool bInvert);

	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetInvertStick(bool bInvert);

	UPauseMenuKeys* GetKeys() const { return Keys; }

	// ---- View ----

	/** Degrees. 0 = the camera as it was made. */
	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetFieldOfView(float Degrees);

	/** What the player sees with now, without the effects of sprinting. */
	UFUNCTION(BlueprintPure, Category = "Player Options")
	float GetFieldOfView() const;

	/** Display gamma, 2.2 = neutral. */
	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetBrightness(float Gamma);

	// ---- Sound ----

	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetMasterVolume(float Volume);

	/** Id: one of the volumes of the settings. */
	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetVolume(FName Id, float Volume);

	UFUNCTION(BlueprintPure, Category = "Player Options")
	float GetVolume(FName Id) const;

	// ---- Language ----

	/** One of the languages of the settings. Texts already on screen follow when they are written again. */
	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void SetLanguage(const FString& Culture);

	// ---- For the menu ----

	void Gather(FPauseMenuRows& Out);

	/** Writes the choices to disk. The menu does it when a page is left. */
	UFUNCTION(BlueprintCallable, Category = "Player Options")
	void Save();

	/** A level begins: its sounds need the volumes. */
	void ApplyToWorld();
	/** The camera the player sees through, when it changes. */
	void ApplyToCamera(UCameraComponent* Camera);

	/** Window and resolution chosen but not applied yet are forgotten. */
	void ForgetPendingVideo();
	/** Keeps the window and resolution just applied, or puts the old ones back. */
	void SettleVideo(bool bKeep);

private:
	void AddLookModifiers();
	void RemoveLookModifiers();
	void ApplyBrightness(float Gamma) const;
	void ApplyVolumes();
	void ApplyLanguage() const;
	const FPauseMenuLanguage* GetLanguage() const;

	void GatherControls(FPauseMenuRows& Out);
	void GatherDisplay(FPauseMenuRows& Out);
	void GatherQuality(FPauseMenuRows& Out);
	void GatherSoundAndLanguage(FPauseMenuRows& Out);

	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuKeys> Keys;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> LookActions;

	/** Same indexes as LookActions. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPauseMenuLookModifier>> LookModifiers;

	UPROPERTY(Transient)
	TObjectPtr<USoundMix> VolumeMix;

	TWeakObjectPtr<UCameraComponent> PlayerCamera;
	float CameraFieldOfView = 90.f;
	float OriginalGamma = 2.2f;
};
