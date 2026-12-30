#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "PacingModel.h"
#include "Subsystems/WorldSubsystem.h"
#include "PacingDirectorSubsystem.generated.h"

struct FEventContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGamePacingPhaseChanged, EPacingPhase, NewPhase);
/** Set bHandled once something was done about it: the others leave it. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPacingNudge, int32 /*Level*/, bool& /*bHandled*/);

/**
 * Paces a whole game: a calm, a rise, a crest, a calm again. Answers the systems that ask before they
 * strike (UGameplayBeatSubsystem), hears on the event bus what happens without asking, and asks for
 * something small when nothing has happened for too long (OnNudge).
 *
 * It only moves in time what comes by itself. It cancels nothing, and never touches what the player
 * caused or left to get worse. Nothing to place. Not saved: a loaded game starts with a calm.
 *
 * Console: pacing.on 0/1, pacing.status, pacing.debug 0/1, pacing.history, pacing.phase calm|rising|crest, pacing.nudge.
 */
UCLASS()
class PACINGDIRECTOR_API UPacingDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static UPacingDirectorSubsystem* Get(const UObject* WorldContext);

	bool IsEnabled() const { return bEnabled; }
	void SetEnabled(bool bInEnabled);

	UFUNCTION(BlueprintPure, Category = "Pacing")
	EPacingPhase GetPhase() const { return Model.GetPhase(); }

	/** How hard the moment is, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Pacing")
	float GetIntensity() const { return Model.GetIntensity(); }

	/** 0..1 through the rise, 1 in a crest, 0 in a calm. */
	UFUNCTION(BlueprintPure, Category = "Pacing")
	float GetRise01() const { return Model.GetRise01(); }

	UFUNCTION(BlueprintPure, Category = "Pacing")
	float GetStrain() const { return Model.GetStrain(); }

	/** True where the player should feel safe. */
	UFUNCTION(BlueprintPure, Category = "Pacing")
	bool IsInRefuge() const { return bRefuge; }

	/** Straight to a phase (a scripted scene). */
	UFUNCTION(BlueprintCallable, Category = "Pacing")
	void ForcePhase(EPacingPhase NewPhase);

	/** Fear of the player, 0..1, from outside. */
	UFUNCTION(BlueprintCallable, Category = "Pacing")
	void SetMeasuredIntensity(float Value) { Model.SetMeasured(Value); }

	/** How bad a state the player is in, 0..1 (wounded, starving). The worst source counts. */
	UFUNCTION(BlueprintCallable, Category = "Pacing")
	void SetStrain(FName Source, float Value) { Model.SetStrain(Source, Value); }

	UFUNCTION(BlueprintCallable, Category = "Pacing")
	void SetRefuge(bool bInRefuge) { bRefuge = bInRefuge; }

	/** Asks for something to happen now, as after a long silence. */
	void Nudge(int32 Level);

	UPROPERTY(BlueprintAssignable, Category = "Pacing")
	FOnGamePacingPhaseChanged OnPhaseChanged;

	FOnPacingNudge OnNudge;

	/** The last things that happened or were held back, oldest first. */
	const TArray<FString>& GetHistory() const { return History; }

	FString Describe() const;

	static bool bDebugDraw;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleAsk(FName Kind, FName Asker, float& WaitSeconds);
	void HandleBeat(FName Kind, FName Asker);
	void HandleEvent(const FEventContext& Context, int32 RuleIndex);
	void HandleRelief(FName Event);
	void ListenToBus();
	void NotePhase();
	void Note(const FString& What);
	void Publish(const FGameplayTag& Tag, float Magnitude) const;

	FPacingModel Model;
	EPacingPhase KnownPhase = EPacingPhase::Calm;
	bool bEnabled = true;
	bool bRefuge = false;
	FDelegateHandle AskHandle;
	FDelegateHandle BeatHandle;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
	/** Who is being held, so that it is written once. */
	TSet<FName> Held;
	TArray<FString> History;
};
