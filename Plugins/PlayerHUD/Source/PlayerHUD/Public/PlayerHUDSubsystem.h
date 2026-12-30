#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "PlayerHUDTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlayerHUDSubsystem.generated.h"

class APawn;
class APlayerController;
class UInputAction;
class UPlayerHUDPreferences;
class UPlayerHUDSubsystem;
class UPlayerHUDWidget;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGatherHUD, UPlayerHUDSubsystem& /*HUD*/, APawn& /*Pawn*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGatherHUDEvent, UPlayerHUDSubsystem*, HUD, APawn*, Pawn);

/**
 * What the local player reads on screen, and when. It knows no gameplay system.
 *
 * Ten times a second it asks whoever knows something about the player's pawn (UPlayerHUDProvider in C++,
 * On Gather HUD in Blueprint) and they answer with SetGauge, SetWeapon, SetObjective, SetPrompt...
 * What nobody sets any more fades away: a disabled bridge, a lost weapon or another pawn leave nothing
 * behind and there is nothing to clean up.
 *
 * In Auto mode an element only shows when it changes, when something is wrong, or when the player presses
 * a check key. Notices, hits (NotifyHurt) and SetHidden can be called at any time.
 *
 * Look and rules: Project Settings > Player HUD. The player's own choices: SetHUDShown, SetElementMode,
 * SetHUDScale... (an options menu calls them; saved for every game). Console: hud.*.
 */
UCLASS()
class PLAYERHUD_API UPlayerHUDSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPlayerHUDSubsystem* Get(const UObject* WorldContext);

	// ---- Feeding it (while gathering only) ----

	FOnGatherHUD OnGather;

	/** Say what there is to read about Pawn, with the Set functions of HUD. */
	UPROPERTY(BlueprintAssignable, Category = "HUD")
	FOnGatherHUDEvent OnGatherHUD;

	UFUNCTION(BlueprintCallable, Category = "HUD|Gather")
	void SetGauge(const FHUDGauge& Gauge);

	UFUNCTION(BlueprintCallable, Category = "HUD|Gather")
	void SetWeapon(const FHUDWeapon& InWeapon);

	UFUNCTION(BlueprintCallable, Category = "HUD|Gather")
	void SetObjective(const FHUDObjective& InObjective);

	UFUNCTION(BlueprintCallable, Category = "HUD|Gather")
	void SetPrompt(const FHUDPrompt& InPrompt);

	UFUNCTION(BlueprintCallable, Category = "HUD|Gather")
	void SetProgress(const FHUDProgress& InProgress);

	/** The last lines heard, oldest first. Shown with the check key, or always. */
	UFUNCTION(BlueprintCallable, Category = "HUD|Gather")
	void SetRadioLog(const TArray<FHUDRadioLine>& Lines);

	// ---- At any time ----

	/** Shows a line at the top of the screen. Seconds <= 0: until HideNotice. */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ShowNotice(const FHUDNotice& Notice, float Seconds = 5.f);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void HideNotice(FName Id);

	/** The body was hit. Share = part of its full health lost (0..1). */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void NotifyHurt(float Share);

	/** Source wants the HUD away (a cutscene, a death), or no longer does. */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void SetHidden(FName Source, bool bHidden);

	/** Everything comes up for that long, as with the check key. */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ShowEverything(float Seconds = 5.f);

	/** Brings one element up for a moment, as if it had just changed (a gauge id or a HUDElement name). */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void WakeElement(FName Element);

	/** Key bound to an input action, for the device in the player's hands ("E", "A" on a pad). Empty if none. */
	UFUNCTION(BlueprintPure, Category = "HUD")
	FText GetKeyText(const UInputAction* Action) const;

	/** Fills the key of Prompt: its name, and its picture if there is one. */
	void SetPromptKey(FHUDPrompt& Prompt, const UInputAction* Action) const;

	/** Name of the key that shows everything (Check Keys), for the device in the player's hands. */
	FText GetCheckKeyText() const;

	/** The player pressed one of the Check Keys (once per press). */
	FSimpleMulticastDelegate OnCheckPressed;

	// ---- The player's choices (saved at once) ----

	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void SetHUDShown(bool bShown);

	UFUNCTION(BlueprintPure, Category = "HUD|Preferences")
	bool IsHUDShown() const;

	/** Element: a gauge id, Weapon, Objective, Prompt, Notices, Radio or Hurt. */
	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void SetElementMode(FName Element, EHUDVisibility Mode);

	/** The player's choice, else the game's, else Auto. */
	UFUNCTION(BlueprintPure, Category = "HUD|Preferences")
	EHUDVisibility GetElementMode(FName Element) const;

	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void SetHUDScale(float Scale);

	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void SetHUDOpacity(float Opacity);

	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void SetTextBackground(bool bBackground);

	/** "!" and "!!" beside the warnings, which are otherwise told by their colour. */
	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void SetAlertMarks(bool bMarks);

	/** Back to the settings of the game. */
	UFUNCTION(BlueprintCallable, Category = "HUD|Preferences")
	void ResetPreferences();

	// ---- For the widget ----

	/** Gauges of one side, by Order. Those fading out are still there. */
	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	TArray<FHUDGauge> GetGauges(EHUDSide Side) const;

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	const FHUDWeapon& GetWeapon() const { return Weapon.Data; }

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	const FHUDObjective& GetObjective() const { return Objective.Data; }

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	const FHUDPrompt& GetPrompt() const { return Prompt.Data; }

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	const TArray<FHUDProgress>& GetProgress() const { return Progress.Data; }

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	const TArray<FHUDRadioLine>& GetRadioLog() const { return Radio.Data; }

	/** Oldest first. */
	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	TArray<FHUDNotice> GetNotices() const;

	/** 0..1: how visible a gauge, Weapon, Objective, Prompt or Radio is now, everything included. */
	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	float GetElementOpacity(FName Element) const;

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	float GetProgressOpacity() const { return Progress.Alpha * MasterAlpha; }

	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	float GetNoticeOpacity(FName Id) const;

	/** 0..1, falls after each hit. */
	UFUNCTION(BlueprintPure, Category = "HUD|Widget")
	float GetHurt() const;

	/** Test data instead of the real one, to judge the layout (hud.demo). */
	void SetDemo(bool bInDemo);
	bool IsDemo() const { return bDemo; }

	/** State in a few lines (hud.status). */
	TArray<FString> Describe() const;

	//~ UWorldSubsystem, FTickableGameObject
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	/** So that the HUD goes away behind a pause menu (Hide With Cursor) instead of staying frozen under it. */
	virtual bool IsTickableWhenPaused() const override { return true; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** What fades in and out. */
	struct FFade
	{
		float Alpha = 0.f;
		double AwakeUntil = 0.0;
		/** Set by the last gathering. */
		bool bPresent = false;
	};

	template <typename T>
	struct TElement : FFade
	{
		T Data;
	};

	struct FGaugeElement : TElement<FHUDGauge>
	{
		/** Ratio when it last came up, and the lowest since: tells a real rise or fall from a slow drift. */
		float ShownRatio = 0.f;
		float LowestRatio = 0.f;
	};

	struct FNoticeElement : TElement<FHUDNotice>
	{
		/** 0 = until hidden. */
		double EndsAt = 0.0;
	};

	void Gather(APawn* Pawn);
	void FillDemo();
	void UpdateFades(float DeltaTime);
	void Fade(FFade& Element, bool bShow, float DeltaTime) const;
	bool ShouldShow(const FFade& Element, FName Id, bool bAlert = false) const;
	void Wake(FFade& Element) const;

	bool ComputeHidden(const APlayerController& PC) const;
	void UpdateInput(const APlayerController& PC);
	void UpdateWidget(APlayerController& PC);
	/** The next frame builds the widget again (size, plates). */
	void DropWidget();
	void SavePreferences(bool bRebuild);
	double Now() const;

	TArray<FGaugeElement> Gauges;
	TElement<FHUDWeapon> Weapon;
	TElement<FHUDObjective> Objective;
	TElement<FHUDPrompt> Prompt;
	TElement<TArray<FHUDProgress>> Progress;
	TElement<TArray<FHUDRadioLine>> Radio;
	TArray<FNoticeElement> Notices;

	float Hurt = 0.f;
	float MasterAlpha = 0.f;
	double CheckUntil = 0.0;
	float GatherCountdown = 0.f;
	bool bGathering = false;
	bool bGathered = false;
	/** The keys mapped to Action now, and the device in the player's hands. */
	TArray<FKey> GetKeys(const UInputAction* Action) const;
	bool IsGamepadInHand() const;

	/** Our own guess, when no plugin looks after the gamepad. */
	bool bGamepad = false;
	bool bCheckHeld = false;
	bool bDemo = false;

	TSet<FName> HiddenBy;
	/** Indexes of the Hide Between pairs that started. */
	TSet<int32> HiddenByEvents;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventHandles;

	TWeakObjectPtr<APawn> LastPawn;

	UPROPERTY(Transient)
	TObjectPtr<UPlayerHUDWidget> Widget;
};
