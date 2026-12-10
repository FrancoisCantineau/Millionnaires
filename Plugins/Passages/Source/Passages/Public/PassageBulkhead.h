#pragma once

#include "CoreMinimal.h"
#include "PassageBase.h"
#include "PassageBulkhead.generated.h"

class APassageBulkhead;
class UAudioComponent;
class UBoxComponent;
class UPassageHandleComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EPassageBulkheadState : uint8
{
	Open,
	/** Klaxon and lights before it moves: time to run under it. */
	Warning,
	Closing,
	Sealed,
	/** Someone turns the manual crank: the leaf rises slowly, loudly. */
	Cranking,
	Opening
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPassageBulkheadState, APassageBulkhead*, Bulkhead, EPassageBulkheadState, NewState);

/**
 * A heavy bulkhead door that seals a section when something goes wrong (fire, breach, alert),
 * forcing a detour. Use few of them: each one should be a memorable event, not a routine door.
 *
 * - It closes when a seal order reaches its Zone / Floor (UPassageSubsystem::SealZone, given by a
 *   bridge from the incidents, a script or the console), after WarningTime of klaxon, slowly
 *   enough to dive under. It waits for its doorway to be clear before the last few centimetres.
 * - It reopens when the order is lifted, if it has power (otherwise when power returns).
 * - Manual crank (handles "Crank", one per side): CrankSeconds of loud work heard by creatures,
 *   walking away lets the leaf drop back. Once cranked open it stays open until the order is
 *   lifted and given again.
 * - RemoteOpen: an override from a control panel (it needs power).
 * The leaf is placed open in the Blueprint; LeafClosedOffset is where it goes to close.
 */
UCLASS(Blueprintable)
class PASSAGES_API APassageBulkhead : public APassageBase
{
	GENERATED_BODY()

public:
	APassageBulkhead();

	UFUNCTION(BlueprintPure, Category = "Bulkhead")
	EPassageBulkheadState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Bulkhead")
	bool IsSealed() const { return State == EPassageBulkheadState::Sealed || State == EPassageBulkheadState::Cranking; }

	/** Reason of the seal order that holds it shut (an incident tag...). */
	UFUNCTION(BlueprintPure, Category = "Bulkhead")
	FGameplayTag GetSealReason() const { return SealReason; }

	/** Opens it against the seal order (control panel, script). Needs power. */
	UFUNCTION(BlueprintCallable, Category = "Bulkhead")
	bool RemoteOpen();

	/** Re-reads the seal orders (called on every change; call it after editing Zone at runtime). */
	UFUNCTION(BlueprintCallable, Category = "Bulkhead")
	void RefreshSeal();

	UPROPERTY(BlueprintAssignable, Category = "Bulkhead")
	FOnPassageBulkheadState OnStateChanged;

	//~ APassageBase
	virtual EPassageKind GetPassageKind() const override { return EPassageKind::Bulkhead; }
	virtual bool IsPassable() const override { return State == EPassageBulkheadState::Open || State == EPassageBulkheadState::Warning; }
	virtual void HandleUsed(UPassageHandleComponent* Handle, AActor* User) override;
	virtual FText GetHandlePrompt(const UPassageHandleComponent* Handle) const override;

	// --- Components -----------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UStaticMeshComponent> Frame;

	/** The moving leaf, placed OPEN. No pawn collision: Blocker does that once it is shut. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UStaticMeshComponent> Leaf;

	/** Blocks pawns and shots while sealed. Size it to the doorway. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UBoxComponent> Blocker;

	/** Pawns inside hold the leaf just before it shuts. Size it to the doorway, a bit deeper. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UBoxComponent> Doorway;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UPassageHandleComponent> CrankFront;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UPassageHandleComponent> CrankBack;

	/** Klaxon, motor, crank loops. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bulkhead")
	TObjectPtr<UAudioComponent> Audio;

	// --- Settings ---------------------------------------------------------------------------

	/** Leaf movement from open to shut, relative (default: comes down 3 m from the ceiling). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead")
	FVector LeafClosedOffset = FVector(0.f, 0.f, -300.f);

	/** Seal reasons it obeys (incident tags...). Empty = every order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead")
	FGameplayTagContainer AcceptedSealReasons;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead", meta = (ClampMin = "0.0"))
	float WarningTime = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead", meta = (ClampMin = "0.1"))
	float CloseTime = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead", meta = (ClampMin = "0.1"))
	float OpenTime = 3.f;

	/** Holds the leaf at HoldAlpha while a pawn stands in the doorway. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead")
	bool bWaitForClearDoorway = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "bWaitForClearDoorway"))
	float HoldAlpha = 0.85f;

	/** Closes by itself when the power goes (fail-safe fire door). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Power")
	bool bSealOnPowerLoss = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Crank")
	bool bCanCrank = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Crank", meta = (ClampMin = "0.5", EditCondition = "bCanCrank"))
	float CrankSeconds = 8.f;

	/** Walking further than this from the leaf stops cranking (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Crank", meta = (ClampMin = "50.0", EditCondition = "bCanCrank"))
	float CrankMaxDistance = 250.f;

	/** Noise reported to the AI every second while cranking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Crank", meta = (ClampMin = "0.0", EditCondition = "bCanCrank"))
	float CrankNoiseLoudness = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Crank", meta = (ClampMin = "0.0", EditCondition = "bCanCrank"))
	float CrankNoiseRange = 3000.f;

	/** The slam when it shuts, heard far away. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Noise", meta = (ClampMin = "0.0"))
	float SlamNoiseLoudness = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Noise", meta = (ClampMin = "0.0"))
	float SlamNoiseRange = 4000.f;

	/** Klaxon loop during the warning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Sound")
	TObjectPtr<USoundBase> WarningSound;

	/** Motor loop while closing / opening. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Sound")
	TObjectPtr<USoundBase> MoveSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Sound")
	TObjectPtr<USoundBase> SlamSound;

	/** Ratchet loop while cranking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bulkhead|Sound")
	TObjectPtr<USoundBase> CrankSound;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnPowerChanged(bool bHasPower) override;
	virtual FText GetDefaultPassageName() const override;

	/** State changed (lights, decals, steam...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bulkhead", meta = (DisplayName = "On State Changed"))
	void BP_OnStateChanged(EPassageBulkheadState NewState);

private:
	EPassageBulkheadState State = EPassageBulkheadState::Open;
	/** 0 = open, 1 = shut. */
	float LeafAlpha = 0.f;
	FVector LeafOpenLocation = FVector::ZeroVector;
	FGameplayTag SealReason;
	/** Opened against the order (crank, remote): stays open until the order is lifted. */
	bool bOverridden = false;
	/** Sealed because the power went (bSealOnPowerLoss). */
	bool bPowerSealed = false;
	TWeakObjectPtr<AActor> Cranker;
	float CrankTime = 0.f;
	float CrankNoiseClock = 0.f;
	FTimerHandle WarningTimer;

	bool ShouldBeSealed(FGameplayTag& OutReason) const;
	void SetState(EPassageBulkheadState NewState);
	void StartWarning();
	void StartClosing();
	void StartOpening();
	void FinishClosed();
	void FinishOpened();
	void StopCranking(bool bDone);
	void SetLeafAlpha(float Alpha);
	void SetBlocking(bool bBlock);
	void PlayLoop(USoundBase* Sound);
	bool IsDoorwayOccupied() const;

	UFUNCTION()
	void HandleSealsChanged();
};
