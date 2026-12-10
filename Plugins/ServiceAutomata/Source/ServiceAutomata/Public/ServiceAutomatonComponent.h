#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "ServiceTypes.h"
#include "ServiceAutomatonComponent.generated.h"

class AAIController;
class APawn;
class UAudioComponent;
class ULightComponent;
class USoundBase;
class UTextRenderComponent;
class UServiceAutomatonProfile;
class UServiceTask;

UENUM(BlueprintType)
enum class EServiceAutomatonState : uint8
{
	/** No power: frozen where it stood, lights off. */
	Off,
	/** Power is back, starting up. */
	Rebooting,
	/** Nothing to do (waiting between two idle routines). */
	Idle,
	/** Running a request or an idle routine. */
	Working
};

UENUM(BlueprintType)
enum class EServiceJobKind : uint8
{
	None,
	Request,
	Routine
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnServiceSpoke, const FText&, Text, USoundBase*, Sound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnServicePowerChanged, bool, bPowered);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnServiceMalfunctionChanged, bool, bMalfunctioning);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnServiceRequestFinished, FName, RequestId, AActor*, Requester, bool, bSucceeded);

/**
 * Makes its owner a service automaton: a robot (a pawn with an AI controller: it walks) or a
 * machine (any actor: it stays put). What it does comes from its profile (UServiceAutomatonProfile).
 *
 * - Asking: use the automaton (it offers its first request marked "offer on body") or a request
 *   button (UServiceRequestButtonComponent: a bar menu, a wall call panel). Also RequestService
 *   from Blueprint, or the bus command Event.Service.Command.Request.
 * - One request at a time; a request interrupts an idle routine. Uses left are saved.
 * - Power: off by script (SetPowered) or when the mains are cut (SetMainsPower, called by a bridge,
 *   e.g. ServiceShipWorldBridge from the ship's power cuts). BatterySeconds keeps it running a while
 *   after a cut. Off = the job stops, it freezes, its lights go out. Back on = reboot, sometimes broken.
 * - Malfunction: stuttering lines, refused or wrong requests, flickering amber lights, noise the AI
 *   hears (UAISense_Hearing) and Event.Service.Malfunction on the bus.
 * - Optional parts found on the owner by component tag: lights tagged "ServiceLight" (status
 *   lights), a text render tagged "ServiceSpeech" (its screen / subtitles).
 */
UCLASS(ClassGroup = (Service), Blueprintable, meta = (BlueprintSpawnableComponent))
class SERVICEAUTOMATA_API UServiceAutomatonComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	UServiceAutomatonComponent();

	// --- Settings ----------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	TObjectPtr<UServiceAutomatonProfile> Profile;

	/** Empty = the profile's name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	FText DisplayNameOverride;

	/** Save id. Empty = path of the owner in its level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service")
	FName PersistentId;

	/** Power zone (Zone.*), read by power bridges. Empty = never loses the mains. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service|Power", meta = (Categories = "Zone"))
	FGameplayTag PowerZone;

	/** Deck of the power zone (-1 = any). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service|Power")
	int32 PowerFloor = -1;

	/** A robot that walks between zones: its power zone is the zone where it stands (needs a zone
	 *  resolver, e.g. ServiceZoneBridge), PowerZone when none is found. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service|Power")
	bool bTrackZoneFromLocation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service|Power")
	bool bStartPowered = true;

	/** Seconds it keeps running on its battery after the mains are cut (0 = none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Service|Power", meta = (ClampMin = "0.0"))
	float BatterySeconds = 0.f;

	// --- Asking ------------------------------------------------------------------------------

	/** Asks for a request. False (and a spoken refusal) if it cannot serve now. */
	UFUNCTION(BlueprintCallable, Category = "Service")
	bool RequestService(FName RequestId, AActor* Requester);

	/** Why RequestId cannot be served now (empty text = it can). */
	UFUNCTION(BlueprintPure, Category = "Service")
	FText GetUnavailableReason(FName RequestId) const;

	/** The request offered when using the automaton itself (None if nothing to offer). */
	UFUNCTION(BlueprintPure, Category = "Service")
	FName GetSuggestedRequest() const;

	/** Uses left (-1 = unlimited, 0 = empty). */
	UFUNCTION(BlueprintPure, Category = "Service")
	int32 GetUsesLeft(FName RequestId) const;

	/** Refills a request (Amount < 0 = back to its MaxUses). */
	UFUNCTION(BlueprintCallable, Category = "Service")
	void RefillRequest(FName RequestId, int32 Amount = -1);

	UFUNCTION(BlueprintPure, Category = "Service")
	FText GetDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Service")
	bool HasRole(FGameplayTag Role) const;

	/** Stops what it does (the job is aborted) and goes idle. */
	UFUNCTION(BlueprintCallable, Category = "Service")
	void CancelJob();

	// --- State -------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Service")
	EServiceAutomatonState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Service")
	EServiceJobKind GetJobKind() const { return JobKind; }

	UFUNCTION(BlueprintPure, Category = "Service")
	FName GetCurrentRequest() const { return JobKind == EServiceJobKind::Request ? JobRequestId : NAME_None; }

	/** The step running now (null when idle). */
	UFUNCTION(BlueprintPure, Category = "Service")
	UServiceTask* GetCurrentTask() const;

	// --- Power -------------------------------------------------------------------------------

	/** Script switch (a breaker, a quest). Off stays off whatever the mains. */
	UFUNCTION(BlueprintCallable, Category = "Service|Power")
	void SetPowered(bool bNewPowered);

	/** Mains present or not (power bridges). The battery takes over when cut. */
	UFUNCTION(BlueprintCallable, Category = "Service|Power")
	void SetMainsPower(bool bHasMains);

	UFUNCTION(BlueprintPure, Category = "Service|Power")
	bool IsPowered() const { return State != EServiceAutomatonState::Off; }

	UFUNCTION(BlueprintPure, Category = "Service|Power")
	bool HasMainsPower() const { return bMains; }

	UFUNCTION(BlueprintPure, Category = "Service|Power")
	float GetBatteryLeft() const { return BatteryLeft; }

	/** The zone power bridges must check: where it stands when tracking, else PowerZone. */
	UFUNCTION(BlueprintPure, Category = "Service|Power")
	FGameplayTag GetCurrentPowerZone() const;

	// --- Malfunction -------------------------------------------------------------------------

	/** Starts a malfunction. Seconds < 0 = profile's duration; 0 = until rebooted. */
	UFUNCTION(BlueprintCallable, Category = "Service|Malfunction")
	void StartMalfunction(float Seconds = -1.f);

	UFUNCTION(BlueprintCallable, Category = "Service|Malfunction")
	void EndMalfunction();

	/** Ends a malfunction with a short shutdown and a reboot. */
	UFUNCTION(BlueprintCallable, Category = "Service|Malfunction")
	void Reboot();

	UFUNCTION(BlueprintPure, Category = "Service|Malfunction")
	bool IsMalfunctioning() const { return bMalfunctioning; }

	// --- Helpers for tasks -------------------------------------------------------------------

	/** Says a line (stuttering when malfunctioning). Returns how long it lasts. */
	UFUNCTION(BlueprintCallable, Category = "Service|Tasks")
	float Say(const FServiceLine& Line);

	/** Says one of the lines at random. 0 if the list is empty. */
	UFUNCTION(BlueprintCallable, Category = "Service|Tasks")
	float SayRandom(const TArray<FServiceLine>& Lines);

	UFUNCTION(BlueprintPure, Category = "Service|Tasks")
	bool IsSpeaking() const;

	UFUNCTION(BlueprintCallable, Category = "Service|Tasks")
	void StopSpeaking();

	/** True when the owner is a pawn with an AI controller (it can walk). */
	UFUNCTION(BlueprintPure, Category = "Service|Tasks")
	bool CanMove() const;

	/** Starts walking to Goal. False if it cannot move there. */
	UFUNCTION(BlueprintCallable, Category = "Service|Tasks")
	bool MoveToLocation(FVector Goal, float AcceptRadius = 60.f);

	/** A move is in progress. */
	UFUNCTION(BlueprintPure, Category = "Service|Tasks")
	bool IsMoving() const;

	UFUNCTION(BlueprintCallable, Category = "Service|Tasks")
	void StopMoving();

	/** Turns (yaw) toward Location over the next frames (walking robots only). */
	UFUNCTION(BlueprintCallable, Category = "Service|Tasks")
	void FaceLocation(FVector Location);

	/** Where the owner stood when the game started. */
	UFUNCTION(BlueprintPure, Category = "Service|Tasks")
	FVector GetHomeLocation() const { return HomeLocation; }

	UFUNCTION(BlueprintPure, Category = "Service|Tasks")
	FVector GetAutomatonLocation() const;

	/** Publishes an event on the bus with the automaton as Sender. */
	void Publish(const FGameplayTag& EventTag, AActor* Instigator, FName Name = NAME_None, float Magnitude = 0.f, const FGameplayTagContainer& ExtraTags = FGameplayTagContainer()) const;

	FName GetPersistentId() const;

	// --- Events ------------------------------------------------------------------------------

	/** A line was said (bind a subtitle widget, a mouth light). */
	UPROPERTY(BlueprintAssignable, Category = "Service")
	FOnServiceSpoke OnSpoke;

	UPROPERTY(BlueprintAssignable, Category = "Service")
	FOnServicePowerChanged OnPowerChanged;

	UPROPERTY(BlueprintAssignable, Category = "Service")
	FOnServiceMalfunctionChanged OnMalfunctionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Service")
	FOnServiceRequestFinished OnRequestFinished;

	//~ IInteractionInterface (the automaton itself)
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	//~ UActorComponent
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	EServiceAutomatonState State = EServiceAutomatonState::Idle;
	bool bScriptPowered = true;
	bool bMains = true;
	float BatteryLeft = 0.f;
	bool bMalfunctioning = false;
	bool bCleanReboot = false;
	FVector HomeLocation = FVector::ZeroVector;

	// Job.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UServiceTask>> JobTasks;
	EServiceJobKind JobKind = EServiceJobKind::None;
	FName JobRequestId;
	TWeakObjectPtr<AActor> JobRequester;
	int32 JobIndex = 0;
	bool bStepStarted = false;
	uint32 JobSerial = 0;

	// Requests.
	TMap<FName, int32> UsesLeft;
	TMap<FName, double> ReadyAt;

	// Facing.
	bool bTurning = false;
	float DesiredYaw = 0.f;

	// Speech and lights.
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceAudio;
	UPROPERTY(Transient)
	TObjectPtr<UTextRenderComponent> SpeechText;
	TArray<TPair<TWeakObjectPtr<ULightComponent>, float>> StatusLights;
	double SpeechEndTime = 0.0;

	FTimerHandle IdleTimer;
	FTimerHandle ChatterTimer;
	FTimerHandle RebootTimer;
	FTimerHandle MalfunctionEndTimer;
	FTimerHandle MalfunctionNoiseTimer;
	FTimerHandle MalfunctionRollTimer;
	FTimerHandle SpeechClearTimer;

	// --- Implemented in ServiceAutomatonComponent_Jobs.cpp ---
	void StartJob(const TArray<TObjectPtr<UServiceTask>>& Templates, EServiceJobKind Kind, FName RequestId, AActor* Requester);
	void AdvanceJob(float DeltaSeconds);
	void FinishJob(bool bSucceeded);
	void AbortJob();
	void ScheduleIdle(float Delay = -1.f);
	void StartIdleRoutine();
	void ScheduleChatter();
	void Chatter();
	bool RefuseRequest(FName RequestId, AActor* Requester, const TArray<FServiceLine>& Lines, const FText& Fallback);
	FName PickWrongRequest(FName Asked) const;

	// --- Implemented in ServiceAutomatonComponent.cpp ---
	void RefreshPower();
	void PowerDown();
	void PowerUp();
	void FinishReboot();
	void ApplyLights();
	void MalfunctionNoise();
	void RollMalfunction();
	void ScheduleMalfunctionRoll();
	void ClearSpeech();
	void UpdateTickEnabled();
	void SaveState() const;
	void LoadState();
	AAIController* GetAIController() const;

	UFUNCTION()
	void HandleSaveRestored();
};
