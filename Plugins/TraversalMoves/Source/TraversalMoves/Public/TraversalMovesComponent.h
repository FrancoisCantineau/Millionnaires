#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/ActionGateInterface.h"
#include "Interfaces/InputReceiverInterface.h"
#include "TraversalMovesTypes.h"
#include "TraversalMovesComponent.generated.h"

class ACharacter;
class AController;
class ATraversalLadderVolume;
class UCapsuleComponent;
class UCharacterMovementComponent;
class USoundBase;
struct FHitResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTraversalMoveChanged, FGameplayTag, Move, bool, bStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTraversalHardLanding, float, LandingSpeed, bool, bRolled);

/**
 * First-person traversal read from the level geometry. Add it to the player in Blueprint (and to
 * crew characters if they should climb). No animation, no context and no placed actor are needed,
 * except ladders (Traversal Ladder Volume on any ladder mesh). Every move can be switched off here,
 * forbidden in an area (Traversal Rule Volume), on a mesh (actor tag NoMantle / NoLedgeHang), by an
 * action gate (IActionGateInterface blocking its Traversal.Move.* tag) or by a filter of another
 * plugin (UTraversalMovesSubsystem::AddMoveFilter).
 *
 * Moves (default inputs are the pawn's forwarded Action.* tags):
 * - Mantle: Jump facing a ledge between knee and head height climbs onto it. In mid-air, moving
 *   toward a ledge at chest height climbs onto it too. Low headroom on top = you arrive crouched
 *   (duct mouths, under pipes).
 * - Vault: same, running (or sprinting) at a thin obstacle up to the hips with floor behind it:
 *   over it in one go.
 * - Ledge hang: in mid-air, moving toward a ledge out of reach for a mantle (up to the hands raised)
 *   catches it. Strafe = shimmy along it; forward or Jump = climb up (or over a railing); back or
 *   Crouch = let go; Jump while looking away from the wall = leap backwards (to the catwalk across).
 *   Optional grip time (HangMaxTime) for tension.
 * - Ladders: see ATraversalLadderVolume.
 * - Slide: Crouch while running fast enough = slide on the floor, faster downhill, steer a little,
 *   Jump out of it keeps the speed. Ends slow, or when Crouch is released.
 * - Prone: Action.Prone toggles lying down (very low capsule, slow crawl). Crouch = back to crouch,
 *   Prone / Jump / Sprint = stand up (when there is room). Until crawl animations exist, ProneMeshDrop
 *   lowers the body (and a camera attached to it).
 * - Jump assist: jump shortly after walking off an edge (coyote time), or shortly before landing
 *   (buffer).
 * - Landing: a fall faster than HardLandingSpeed fires Event.Traversal.HardLanding (a bridge turns
 *   it into damage); Crouch held or pressed just before landing = roll, which softens it.
 *
 * Moves are noisy for creatures (AI hearing, like footsteps) and announced on the event bus
 * (Event.Traversal.*). Mantle, vault, hang and ladder run with the movement mode Falling or Custom,
 * so other features (zero gravity...) see that the body is taken.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent, DisplayName = "Traversal Moves"))
class TRAVERSALMOVES_API UTraversalMovesComponent : public UActorComponent, public IInputReceiverInterface, public IActionGateInterface
{
	GENERATED_BODY()

public:
	UTraversalMovesComponent();

	// ---- Inputs ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traversal|Input")
	FGameplayTag MoveInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traversal|Input")
	FGameplayTag JumpInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traversal|Input")
	FGameplayTag CrouchInputTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traversal|Input")
	FGameplayTag SprintInputTag;

	/** Toggles prone. Needs an input action mapped to this tag (Action.Prone by default). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traversal|Input")
	FGameplayTag ProneInputTag;

	// ---- Switches ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableMantle = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableVault = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableLedgeHang = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableLadders = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableSlide = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableProne = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Moves")
	bool bEnableJumpAssist = true;

	// ---- Mantle ----

	/** Lowest ledge worth a mantle above the feet (cm). Lower = step or jump. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle", meta = (ClampMin = "0.0"))
	float MantleMinHeight = 50.0f;

	/** Highest ledge climbed from the floor (cm above the feet). About head height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle", meta = (ClampMin = "0.0"))
	float MantleMaxHeight = 190.0f;

	/** In mid-air, ledges up to this height above the feet are climbed directly (higher = hang). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle", meta = (ClampMin = "0.0"))
	float AirMantleMaxHeight = 125.0f;

	/** How far in front of the capsule a wall is looked for (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle", meta = (ClampMin = "5.0"))
	float LedgeReach = 55.0f;

	/** Seconds to climb a ledge at hip height; higher ledges take proportionally longer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle", meta = (ClampMin = "0.05"))
	float MantleDuration = 0.5f;

	/** Seconds to climb a ledge at MantleMaxHeight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle", meta = (ClampMin = "0.05"))
	float MantleHighDuration = 0.95f;

	/** Climbing in mid-air needs a move input toward the ledge (else falling past a ledge never grabs it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Mantle")
	bool bAirMovesNeedInput = true;

	// ---- Vault ----

	/** Highest obstacle vaulted (cm above the feet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Vault", meta = (ClampMin = "0.0"))
	float VaultMaxHeight = 115.0f;

	/** Thickest obstacle vaulted (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Vault", meta = (ClampMin = "5.0"))
	float VaultMaxDepth = 100.0f;

	/** Horizontal speed needed to vault rather than climb onto (cm/s). Sprint held always vaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Vault", meta = (ClampMin = "0.0"))
	float VaultMinSpeed = 300.0f;

	/** Lowest landing behind the obstacle, below the feet (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Vault", meta = (ClampMin = "0.0"))
	float VaultMaxDrop = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Vault", meta = (ClampMin = "0.05"))
	float VaultDuration = 0.55f;

	/** Horizontal speed kept after landing a vault (cm/s, along the vault). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Vault", meta = (ClampMin = "0.0"))
	float VaultExitSpeed = 300.0f;

	// ---- Ledge hang ----

	/** Highest ledge caught, above the top of the capsule (cm): the arms raised. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float HangReachAbove = 45.0f;

	/** While hanging, the top of the capsule is this far under the lip (cm). The eyes peek over at 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang")
	float HangHeadBelowLedge = 20.0f;

	/** No catch while still going up faster than this (cm/s): the top of a jump catches, the take-off does not. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float HangMaxUpSpeed = 150.0f;

	/** Shimmy speed along the ledge (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float ShimmySpeed = 90.0f;

	/** Seconds before the hands let go (0 = never). GripSlipping fires 2 s before. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float HangMaxTime = 0.0f;

	/** Leap away from the wall while hanging (Jump looking away): horizontal speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float LeapSpeed = 520.0f;

	/** Upward speed of that leap (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float LeapUpSpeed = 380.0f;

	/** After letting go or leaping, seconds before the same hands catch again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Hang", meta = (ClampMin = "0.0"))
	float RegrabDelay = 0.35f;

	// ---- Ladders ----

	/** Climb speed (cm/s), times the ladder's multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0"))
	float LadderClimbSpeed = 170.0f;

	/** Sliding down with Crouch held (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0"))
	float LadderSlideSpeed = 650.0f;

	/** Sideways speed on wide ladders (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0"))
	float LadderLateralSpeed = 70.0f;

	/** Facing the rungs and looking down more than this (degrees), forward goes down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float LadderLookDownAngle = 35.0f;

	/** Gap between the rungs and the capsule (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0"))
	float LadderGap = 6.0f;

	/** Push-off speed when jumping off a ladder (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0"))
	float LadderJumpOffSpeed = 260.0f;

	/** Grab a ladder only when facing it within this angle (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Ladder", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float LadderGrabAngle = 60.0f;

	// ---- Slide ----

	/** Horizontal speed needed to start a slide (cm/s): above walking, below sprinting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideMinStartSpeed = 450.0f;

	/** Speed added at the start (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideStartBoost = 120.0f;

	/** Deceleration on flat floor (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideFriction = 420.0f;

	/** Share of gravity along the slope that accelerates (downhill) or brakes (uphill). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideSlopeFactor = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideMaxSpeed = 1100.0f;

	/** The slide ends below this speed (cm/s), crouched. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideEndSpeed = 200.0f;

	/** Steering acceleration while sliding (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideSteering = 250.0f;

	/** Seconds before another slide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Slide", meta = (ClampMin = "0.0"))
	float SlideCooldown = 0.6f;

	// ---- Prone ----

	/** Capsule half-height lying down (cm). Never below the capsule radius (Unreal clamps it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Prone", meta = (ClampMin = "15.0"))
	float ProneHalfHeight = 38.0f;

	/** Crawling speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Prone", meta = (ClampMin = "0.0"))
	float ProneSpeed = 90.0f;

	/** Extra drop of the character mesh lying down (cm), for a camera attached to the mesh, until crawl animations exist. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Prone", meta = (ClampMin = "0.0"))
	float ProneMeshDrop = 45.0f;

	// ---- Jump assist ----

	/** Seconds after walking off an edge during which Jump still jumps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Jump Assist", meta = (ClampMin = "0.0"))
	float CoyoteTime = 0.15f;

	/** Seconds before landing during which a Jump press is kept and done on landing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Jump Assist", meta = (ClampMin = "0.0"))
	float JumpBufferTime = 0.15f;

	// ---- Landing ----

	/** Landing faster than this (cm/s) is a hard landing. About 900 = a 4 m fall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Landing", meta = (ClampMin = "0.0"))
	float HardLandingSpeed = 900.0f;

	/** Crouch pressed this many seconds before landing (or held) rolls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Landing", meta = (ClampMin = "0.0"))
	float RollWindow = 0.35f;

	/** Share of the landing speed a roll takes away (0.4 = the event reports 60 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Landing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RollReduction = 0.4f;

	// ---- Noise (AI hearing) ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise")
	bool bMakeNoise = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float MantleLoudness = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float VaultLoudness = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float HangGrabLoudness = 0.4f;

	/** Per rung, times the ladder's NoiseMultiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float LadderRungLoudness = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float SlideLoudness = 0.6f;

	/** Rolls and hard landings (hard landing = this, a roll half). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float HardLandingLoudness = 1.0f;

	/** Max range of these noises (cm), 0 = listener's hearing range. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Noise", meta = (ClampMin = "0.0"))
	float NoiseRange = 1500.0f;

	// ---- Sounds (optional) ----

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Sound")
	TObjectPtr<USoundBase> MantleSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Sound")
	TObjectPtr<USoundBase> HangGrabSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Sound")
	TObjectPtr<USoundBase> SlideSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Sound")
	TObjectPtr<USoundBase> RollSound;

	// ---- Action gate ----

	/** Actions refused while climbing, hanging or on a ladder (asked by other plugins: fire, aim, interact...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Gate")
	FGameplayTagContainer BlockedActionsWhileClimbing;

	/** Actions refused while prone (sprint, aim...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Gate")
	FGameplayTagContainer BlockedActionsWhileProne;

	// ---- Debug ----

	/** Draws the ledge traces (also console: traversal.Debug 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traversal|Debug")
	bool bDrawDebug = false;

	// ---- Events ----

	/** A move started (true) or ended (false). Move = its Traversal.Move.* tag. */
	UPROPERTY(BlueprintAssignable, Category = "Traversal")
	FOnTraversalMoveChanged OnMoveChanged;

	UPROPERTY(BlueprintAssignable, Category = "Traversal")
	FOnTraversalHardLanding OnHardLanding;

	// ---- Reading ----

	UFUNCTION(BlueprintPure, Category = "Traversal")
	ETraversalMoveState GetMoveState() const { return State; }

	/** Mantling, vaulting, hanging or on a ladder: hands busy, body taken. */
	UFUNCTION(BlueprintPure, Category = "Traversal")
	bool IsClimbing() const;

	UFUNCTION(BlueprintPure, Category = "Traversal")
	bool IsProne() const { return bProne; }

	UFUNCTION(BlueprintPure, Category = "Traversal")
	bool IsSliding() const { return State == ETraversalMoveState::Sliding; }

	/** The ladder climbed now (null if none). */
	UFUNCTION(BlueprintPure, Category = "Traversal")
	ATraversalLadderVolume* GetLadder() const { return CurrentLadder.Get(); }

	/** Where the current move takes the body: top of the ledge, ladder end it heads to, vault landing.
	 *  False when no move is running. A creature can wait there. */
	UFUNCTION(BlueprintPure, Category = "Traversal")
	bool GetMoveDestination(FVector& OutLocation) const;

	/** The Traversal.Move.* tag of the running move (or of prone), empty if none. */
	UFUNCTION(BlueprintPure, Category = "Traversal")
	FGameplayTag GetCurrentMoveTag() const;

	/** Looks for a ledge in Direction (flat; zero = where the character faces). */
	UFUNCTION(BlueprintCallable, Category = "Traversal")
	FTraversalLedge FindLedge(FVector Direction, bool bInAir) const;

	/** Move may start now (switch, gates, filters, rule volumes). */
	UFUNCTION(BlueprintPure, Category = "Traversal")
	bool CanStartMove(FGameplayTag Move) const;

	// ---- Actions ----

	/** Climbs (or vaults) the ledge in front if there is one. */
	UFUNCTION(BlueprintCallable, Category = "Traversal")
	bool TryMantle();

	UFUNCTION(BlueprintCallable, Category = "Traversal")
	bool TrySlide();

	/** Lies down (true) or gets up (false; stays down without room). */
	UFUNCTION(BlueprintCallable, Category = "Traversal")
	bool SetProne(bool bInProne, bool bToCrouch = false);

	/** Ends whatever move runs (lets go of the ledge or ladder, stops sliding). Prone is kept. */
	UFUNCTION(BlueprintCallable, Category = "Traversal")
	void CancelMove();

	/** Called by ladder volumes. */
	void NotifyLadderOverlap(ATraversalLadderVolume* Ladder, bool bInside);

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	//~ IActionGateInterface
	virtual bool CanPerformAction(const FGameplayTag& ActionTag) const override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// ---- Helpers ----
	UCharacterMovementComponent* GetMovement() const;
	UCapsuleComponent* GetCapsule() const;
	float Now() const;
	FVector2D GetMoveInput() const;
	FVector GetMoveInputWorld() const;
	float GetStandingHalfHeight() const;
	float GetCrouchedHalfHeightScaled() const;
	bool IsMoveStillAllowed(const FGameplayTag& Move) const;
	static FGameplayTag GetMoveTagForState(ETraversalMoveState InState);
	FVector GetViewForwardFlat() const;
	bool IsDebugDrawing() const;
	bool IsMoveSwitchedOn(const FGameplayTag& Move) const;
	void ReportNoise(float Loudness, const FVector& Location) const;
	void PlaySound(USoundBase* Sound) const;
	void PublishMove(const FGameplayTag& Move, bool bStarted, bool bCompleted, FName EventName) const;
	void SetState(ETraversalMoveState NewState, bool bCompleted, FName EventName = NAME_None);
	void EnsureTickOrder();

	/** Capsule of HalfHeight (scaled) at Location fits without touching blocking geometry. */
	bool FitsAt(const FVector& Location, float HalfHeight, float Radius) const;

	/** Capsule of HalfHeight can travel from Start to End. */
	bool SweepClear(const FVector& Start, const FVector& End, float HalfHeight, float Radius) const;

	/** Query params ignoring the owner and the pass-through actors (ladder meshes). */
	FCollisionQueryParams MakeQueryParams(FName StatName) const;

	/** The capsule moves through these (and traces ignore them) until the move ends. */
	void SetPassThroughActors(const TArray<AActor*>& Actors);

	/** NoMantle / NoLedgeHang on the actor or the component. */
	static bool HasRefusalTag(const FHitResult& Hit, FName Tag);

	// ---- Mantle / vault (body driven along a path, movement mode Falling, no gravity) ----
	bool StartPathMove(ETraversalMoveState MoveState, const TArray<FVector>& Points, float Duration, const FVector& ExitVelocity, bool bCrouchAtEnd);
	bool StartMantleFromLedge(const FTraversalLedge& Ledge, bool bAllowVault, bool bFromHold);
	void TickPathMove(float DeltaTime);
	void FinishPathMove(bool bCompleted);
	FVector EvaluatePath(float Alpha) const;

	// ---- Hang ----
	/** bExplicit: Jump was pressed (no move input needed). */
	bool TryStartHang(bool bExplicit);
	void TickHang(float DeltaTime);
	void ClimbFromHang();
	void LeaveHang(bool bLeap);

	// ---- Ladder ----
	bool TryGrabLadder();
	void TickLadder(float DeltaTime);
	void LeaveLadder(bool bJumpOff);
	float GetLadderVerticalInput() const;

	// ---- Slide ----
	void TickSlide(float DeltaTime);
	void StopSlide(bool bCompleted);

	// ---- Prone ----
	void TickProne();
	bool ResizeCrouchedCapsule(float NewHalfHeight);
	void ApplyProneMeshDrop();

	// ---- Air and landing ----
	void TickAir(float DeltaTime);
	void HandleJumpPressed();

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	UFUNCTION()
	void HandleMovementModeChanged(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode);

	// ---- State ----
	TWeakObjectPtr<ACharacter> Character;
	TWeakObjectPtr<AController> TickController;
	ETraversalMoveState State = ETraversalMoveState::None;
	FName StateEventName;

	FVector2D MoveInput = FVector2D::ZeroVector;
	uint64 MoveInputFrame = 0;
	bool bCrouchHeld = false;
	bool bSprintHeld = false;
	float LastCrouchPressTime = -100.0f;
	FInputPressFilter JumpPress;
	FInputPressFilter CrouchPress;
	FInputPressFilter PronePress;

	// Path move
	TArray<FVector> PathPoints;
	TArray<float> PathLengths;
	float PathTotalLength = 0.0f;
	float PathDuration = 0.0f;
	float PathTime = 0.0f;
	FVector PathExitVelocity = FVector::ZeroVector;
	bool bPathCrouchAtEnd = false;
	float SavedGravityScale = 1.0f;
	float SavedAirControl = 0.05f;
	bool bPathSettingsSaved = false;

	// Hang
	FVector HangWallNormal = FVector::ZeroVector;
	FVector HangTarget = FVector::ZeroVector;
	float HangLedgeZ = 0.0f;
	float HangStartTime = 0.0f;
	bool bGripWarned = false;
	bool bHangInputReleased = false;
	float RegrabAllowedTime = -100.0f;
	float ClimbIntentTime = 0.0f;
	TWeakObjectPtr<AActor> HangActor;

	TArray<TWeakObjectPtr<AActor>> PassThroughActors;

	// Ladder
	TArray<TWeakObjectPtr<ATraversalLadderVolume>> NearbyLadders;
	TWeakObjectPtr<ATraversalLadderVolume> CurrentLadder;
	float LadderRungDistance = 0.0f;
	float LadderLastVertical = 0.0f;

	// Slide
	float SlideSpeed = 0.0f;
	float SlideAllowedTime = -100.0f;
	float SlideSavedGroundFriction = 8.0f;
	float SlideSavedBraking = 2048.0f;
	float SlideSavedMaxAcceleration = 2048.0f;
	float SlideSavedBrakingFriction = 0.0f;

	// Prone
	bool bProne = false;
	float ProneSavedCrouchedHalfHeight = 0.0f;
	float ProneSavedCrouchedSpeed = 0.0f;

	// Air
	bool bWasFalling = false;
	float LastFallSpeed = 0.0f;
	float CoyoteUntil = -100.0f;
	float JumpBufferedUntil = -100.0f;
	bool bJumpQueued = false;
	float SuppressLandingUntil = -100.0f;
};
