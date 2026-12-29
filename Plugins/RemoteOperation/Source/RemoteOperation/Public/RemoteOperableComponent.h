#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionInterface.h"
#include "RemoteOperationTypes.h"
#include "GameplayTagContainer.h"
#include "RemoteOperableComponent.generated.h"

class AController;
class APawn;
class UCameraComponent;
class UDamageType;
class URemoteAbility;
class URemoteOperatorComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UItemDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoteMachineStateChanged, ERemoteMachineState, NewState, ERemoteMachineState, OldState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemoteMachineDamaged, float, IntegrityLeft);

/**
 * Makes a pawn a remote-controlled machine: spider drone, cart, android, anything with a pawn.
 * Add it to the pawn (Blueprint or C++). It holds what is specific to the machine: name, camera
 * feed, battery, radio range, integrity and abilities. A Remote Operator component on the player
 * drives it through a port (terminal) or a plug on the machine itself (bHasOwnPort).
 *
 * Driving: the pawn implements IRemoteMachineInterface, or it is driven generically
 * (AddMovementInput, turning the pawn, pitching its feed camera). The pawn gets an AI controller
 * if it has none (movement components need one); an AI brain is paused while driven.
 *
 * The component is interactable (walk up to the machine): plug the controller into it
 * (bHasOwnPort), fetch it when its battery died (back to its dock: where it was placed), or
 * repair it when destroyed (needs an item of RepairItemCategory, consumed).
 */
UCLASS(ClassGroup = (RemoteOperation), meta = (BlueprintSpawnableComponent))
class REMOTEOPERATION_API URemoteOperableComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	URemoteOperableComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Identity ---------------------------------------------------------------------------

	/** Shown on screens and prompts ("Spider drone D-3"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine")
	FText DisplayName;

	/** Unique id (console remote.link, saves later). Empty: the actor's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine")
	FName MachineId;

	/** Kind of machine (Remote.Kind.Drone...), for ports that only drive some kinds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine")
	FGameplayTag Kind;

	// --- Camera -----------------------------------------------------------------------------

	/** Has a camera: its picture is shown on the port's screen. Without one, the screen says NO VIDEO and the machine is driven by sight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Camera")
	bool bHasCamera = true;

	/** Camera component used for the feed: the one with this component tag, else the first camera of the pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Camera", meta = (EditCondition = "bHasCamera"))
	FName FeedCameraTag = TEXT("RemoteFeed");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Camera", meta = (EditCondition = "bHasCamera"))
	FRemoteFeedStyle FeedStyle;

	/** Pitch limits of the camera for the generic look (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Camera", meta = (EditCondition = "bHasCamera"))
	FVector2D CameraPitchRange = FVector2D(-60.0f, 60.0f);

	// --- Battery ----------------------------------------------------------------------------

	/** Seconds of driving on a full battery (0 = no battery). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Battery", meta = (ClampMin = "0"))
	float BatterySeconds = 300.0f;

	/** Battery at the start (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float StartBattery = 1.0f;

	/** Seconds of battery regained per second while resting on its dock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Battery", meta = (ClampMin = "0"))
	float DockChargeRate = 5.0f;

	/** Within this distance of its dock (where it was placed), it charges (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Battery", meta = (ClampMin = "0"))
	float DockRadius = 120.0f;

	/** Below this (0..1) the screen warns and the machine slows down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Battery", meta = (ClampMin = "0", ClampMax = "1"))
	float LowBattery = 0.2f;

	// --- Radio ------------------------------------------------------------------------------

	/** Radio range from a port or relay in open space (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Radio", meta = (ClampMin = "100"))
	float RadioRange = 3500.0f;

	/** Signal lost per wall between the machine and the port or relay (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Radio", meta = (ClampMin = "0", ClampMax = "1"))
	float WallLoss = 0.3f;

	/** Seconds without signal before the link drops. Static fills the screen meanwhile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Radio", meta = (ClampMin = "0"))
	float NoSignalGrace = 2.5f;

	/** The controller can be plugged into the machine itself (cable: no radio, no screen, driven by sight). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Radio")
	bool bHasOwnPort = false;

	/** Plugged into the machine: the cable comes off past this distance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Radio", meta = (ClampMin = "50", EditCondition = "bHasOwnPort"))
	float CableLength = 600.0f;

	// --- Driving ----------------------------------------------------------------------------

	/** Turn speed when steered by sight (degrees per second at full stick). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Driving", meta = (ClampMin = "0"))
	float SteerRate = 110.0f;

	/** In direct view, left/right turns the machine (RC car) instead of strafing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Driving")
	bool bSteerInDirectView = true;

	/** Under LowBattery, move input is scaled by this (the machine crawls). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Driving", meta = (ClampMin = "0", ClampMax = "1"))
	float LowBatterySpeed = 0.6f;

	/** What it can do besides moving. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Remote Machine|Abilities")
	TArray<TObjectPtr<URemoteAbility>> Abilities;

	// --- Integrity --------------------------------------------------------------------------

	/** Hits it can take (engine damage: Apply Damage, or ApplyHit from a bridge). 0 = indestructible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Integrity", meta = (ClampMin = "0"))
	float MaxIntegrity = 30.0f;

	/** Item category that repairs a destroyed machine (one item consumed). None: cannot be repaired by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Machine|Integrity")
	FGameplayTag RepairItemCategory;

	// --- State ------------------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	ERemoteMachineState GetState() const { return State; }

	/** 0..1 (1 when the machine has no battery). */
	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	float GetBattery() const { return BatterySeconds > 0.0f ? Battery : 1.0f; }

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	float GetIntegrity01() const { return MaxIntegrity > 0.0f ? Integrity / MaxIntegrity : 1.0f; }

	/** Last signal quality computed by the operator (0..1). */
	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	float GetSignal() const { return Signal; }

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	FName GetMachineId() const;

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	FText GetMachineName() const;

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	APawn* GetPawn() const;

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	URemoteOperatorComponent* GetOperator() const { return Operator.Get(); }

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	bool IsDocked() const;

	/** Not destroyed, not dead, not already driven. */
	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	bool IsAvailable() const;

	// --- Actions ----------------------------------------------------------------------------

	/** Damage from a bridge (creature attack...). Engine damage (Apply Damage) comes here too. */
	UFUNCTION(BlueprintCallable, Category = "Remote Machine")
	void ApplyHit(float Amount, AActor* Causer = nullptr);

	/** Puts it back on its dock with its battery as is (fetched by hand). */
	UFUNCTION(BlueprintCallable, Category = "Remote Machine")
	void Recover(AActor* By);

	/** Back to full integrity (workbench, repair kit, bridge). */
	UFUNCTION(BlueprintCallable, Category = "Remote Machine")
	void Repair();

	UFUNCTION(BlueprintCallable, Category = "Remote Machine")
	void SetBattery(float Value01);

	UFUNCTION(BlueprintPure, Category = "Remote Machine")
	FTransform GetDockTransform() const { return DockTransform; }

	/** Moves the dock (the machine charges and is brought back there). */
	UFUNCTION(BlueprintCallable, Category = "Remote Machine")
	void SetDockTransform(const FTransform& NewDock) { DockTransform = NewDock; }

	/** For a save system: battery, integrity, dock and state. */
	FRemoteMachineSaveData GetSaveData() const;

	/** Unplugs whoever drives it, then puts it back as it was. */
	void RestoreSaveData(const FRemoteMachineSaveData& Data);

	UPROPERTY(BlueprintAssignable, Category = "Remote Machine")
	FOnRemoteMachineStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Remote Machine")
	FOnRemoteMachineDamaged OnDamaged;

	// --- Used by the operator ---------------------------------------------------------------

	void NotifyLinked(URemoteOperatorComponent* InOperator);
	void NotifyUnlinked(ERemoteUnlinkReason Reason);
	void SetSignal(float InSignal) { Signal = InSignal; }

	void DriveMove(FVector2D Input, bool bDirectView, float DeltaTime);
	void DriveLook(FVector2D DegreesInput);
	void DriveJump();
	void PressAbility(int32 Index);
	void ReleaseAbility(int32 Index);

	/** Feed camera viewpoint (or the pawn's eyes without camera). */
	void GetViewPoint(FVector& OutLocation, FRotator& OutRotation, float& OutFOV) const;

	/** The camera picture, rendered while linked; null without camera. */
	UTextureRenderTarget2D* GetFeedTexture() const;

	/** Renders one frame of the camera into the feed texture (the operator calls it at the feed's rate). */
	void CaptureFeedNow();

	/** Battery drain per second right now (1 + abilities). */
	float GetDrainRate() const;

	// --- IInteractionInterface --------------------------------------------------------------

	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

private:
	void SetState(ERemoteMachineState NewState);
	void SetPowered(bool bPowered);
	void StartFeed();
	void StopFeed();
	UCameraComponent* FindFeedCamera() const;
	UItemDefinition* FindRepairItem(const AActor* Actor) const;

	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	ERemoteMachineState State = ERemoteMachineState::Idle;
	float Battery = 1.0f;
	float Integrity = 0.0f;
	float Signal = 0.0f;
	float CameraPitch = 0.0f;
	FTransform DockTransform;

	TWeakObjectPtr<URemoteOperatorComponent> Operator;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> FeedCapture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> FeedTarget;
};
