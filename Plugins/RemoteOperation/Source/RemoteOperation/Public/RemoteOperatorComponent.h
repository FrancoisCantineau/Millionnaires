#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "RemoteOperationTypes.h"
#include "RemoteOperatorComponent.generated.h"

class AController;
class APlayerController;
class ARemoteHeldController;
class UCanvas;
class UCanvasRenderTarget2D;
class UDamageType;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
class URemoteLinkPortComponent;
class URemoteOperableComponent;
struct FInputActionInstance;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemoteLinked, URemoteOperableComponent*, Machine);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRemoteUnlinked, URemoteOperableComponent*, Machine, ERemoteUnlinkReason, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemoteViewChanged, ERemoteView, NewView);

/**
 * On the player's pawn: lets them drive remote machines with a held controller plugged into a
 * port. The player never leaves their body:
 *  - Screen view: the camera blends to the port's screen, which shows the machine's camera with
 *    an on-screen display (battery, signal, marks, keys). Look input turns the machine's camera.
 *  - Direct view (toggle key, or no screen / no camera): the player looks around for real,
 *    controller in hand; move input still drives the machine (left/right steer).
 * While linked, the controller is held in front of the camera with a cable to the port, the
 * pawn's own movement keys are taken by the machine, and the body is exposed: any damage to it
 * (engine damage, or NotifyBodyHit from a bridge) yanks the cable.
 *
 * Input: works with no asset. Default keys (WASD / left stick move, mouse / right stick look,
 * Q toggle view, Tab next machine, E unplug) are built at runtime; set the input assets to
 * use the project's own. Ability keys come from each ability.
 */
UCLASS(ClassGroup = (RemoteOperation), meta = (BlueprintSpawnableComponent))
class REMOTEOPERATION_API URemoteOperatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URemoteOperatorComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Settings ---------------------------------------------------------------------------

	/** Priority of the driving input over the pawn's own (higher wins, keys are consumed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	int32 InputPriority = 50;

	/** Optional assets. Empty: built at runtime with the default keys. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputAction> MoveAction;

	/** The machine is driven with the keys the player walks with: those of Walk Action in Walk Mapping, read each time the
	 *  controller is plugged in (another keyboard, keys changed in a menu). Empty: W, A, S, D and the left stick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputMappingContext> WalkMapping;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputAction> WalkAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputAction> ToggleViewAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputAction> SwitchMachineAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputAction> UnplugAction;

	/** Mapping used in screen view (needs move, look, toggle, switch, unplug). Empty: default keys. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputMappingContext> ScreenMapping;

	/** Mapping used in direct view (no look: the head moves). Empty: default keys. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	TObjectPtr<UInputMappingContext> DirectMapping;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	FKey ToggleViewKey = EKeys::C;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	FKey SwitchMachineKey = EKeys::Tab;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	FKey UnplugKey = EKeys::E;

	/** Degrees per unit of look input (mouse counts, stick). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input", meta = (ClampMin = "0"))
	float LookSensitivity = 0.6f;

	/** Stick look speed (degrees per second at full tilt). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input", meta = (ClampMin = "0"))
	float StickLookRate = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Input")
	bool bInvertLookY = false;

	/** View when plugging into a port with a screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|View")
	ERemoteView PreferredView = ERemoteView::Screen;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|View", meta = (ClampMin = "0"))
	float ViewBlendTime = 0.35f;

	/** The controller held in hand (default: a simple box with a stick and a cable). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|View")
	TSubclassOf<ARemoteHeldController> HeldControllerClass;

	/** Where the controller is held, from the view camera (cm: forward, right, up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|View")
	FVector HeldOffset = FVector(30.0f, 6.0f, -16.0f);

	/** Damage under this does not yank the cable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Body", meta = (ClampMin = "0"))
	float BodyHitThreshold = 0.0f;

	/** Actor tags added to the body while operating (other systems can read them). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remote Operator|Body")
	TArray<FName> TagsWhileOperating;

	// --- API --------------------------------------------------------------------------------

	/** Plugs into Port and drives its first linkable machine. False (and OutWhy) if not possible. */
	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	bool PlugInto(URemoteLinkPortComponent* Port, FText& OutWhy);

	/** Plugs into a machine's own port (cable, by sight). */
	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	bool PlugIntoMachine(URemoteOperableComponent* Machine, FText& OutWhy);

	/** Debug: drives a machine without port nor controller (console remote.link). */
	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	bool DebugLink(URemoteOperableComponent* Machine);

	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	void Unplug(ERemoteUnlinkReason Reason = ERemoteUnlinkReason::Player);

	/** Next machine reachable from the same port. */
	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	bool SwitchMachine();

	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	void SetView(ERemoteView NewView);

	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	void ToggleView();

	/** A bridge reports that the body got hurt (GAS damage...): yanks the cable over the threshold. */
	UFUNCTION(BlueprintCallable, Category = "Remote Operator")
	void NotifyBodyHit(float Damage, AActor* Causer = nullptr);

	UFUNCTION(BlueprintPure, Category = "Remote Operator")
	bool IsOperating() const { return Machine.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Remote Operator")
	URemoteOperableComponent* GetMachine() const { return Machine.Get(); }

	UFUNCTION(BlueprintPure, Category = "Remote Operator")
	URemoteLinkPortComponent* GetPort() const { return Port.Get(); }

	UFUNCTION(BlueprintPure, Category = "Remote Operator")
	ERemoteView GetView() const { return View; }

	/** True if the actor carries a controller item of Category (any inventory component of it). */
	UFUNCTION(BlueprintPure, Category = "Remote Operator")
	static bool HasControllerItem(const AActor* Actor, FGameplayTag Category);

	/** The feed drawn for screens (camera + on-screen display). */
	UFUNCTION(BlueprintPure, Category = "Remote Operator")
	UCanvasRenderTarget2D* GetFeedCanvas() const { return FeedCanvas; }

	UPROPERTY(BlueprintAssignable, Category = "Remote Operator")
	FOnRemoteLinked OnLinked;

	UPROPERTY(BlueprintAssignable, Category = "Remote Operator")
	FOnRemoteUnlinked OnUnlinked;

	UPROPERTY(BlueprintAssignable, Category = "Remote Operator")
	FOnRemoteViewChanged OnViewChanged;

private:
	bool Link(URemoteOperableComponent* NewMachine, URemoteLinkPortComponent* NewPort, bool bCable, bool bDebug, FText& OutWhy);
	void EndLink(ERemoteUnlinkReason Reason, bool bKeepInput);
	APlayerController* GetPlayerController() const;

	// Input
	void BuildDefaultInput();
	void PushInput();
	void PopInput();
	void RefreshMappings();
	void OnMove(const FInputActionValue& Value);
	void OnMoveReleased(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnStickLook(const FInputActionValue& Value);
	void BindActions();
	UInputAction* GetMoveAction() const;
	UInputAction* GetLookAction() const;
	UInputAction* GetToggleAction() const;
	UInputAction* GetSwitchAction() const;
	UInputAction* GetUnplugAction() const;
	void PublishLinkEvent(bool bLinked, URemoteOperableComponent* Target, ERemoteUnlinkReason Reason);
	void OnToggleView(const FInputActionValue& Value);
	void OnSwitch(const FInputActionValue& Value);
	void OnUnplug(const FInputActionValue& Value);
	void OnAbilityPressed(const FInputActionInstance& Instance);
	void OnAbilityReleased(const FInputActionInstance& Instance);
	int32 FindAbilityIndex(const UInputAction* Action) const;

	// Signal and feed
	void UpdateSignal();
	float ComputeSignal() const;
	void StartFeed();
	void StopFeed();
	void RefreshFeed();

	UFUNCTION()
	void DrawFeed(UCanvas* Canvas, int32 Width, int32 Height);

	// Held controller and view
	void SpawnHeldController();
	void DestroyHeldController();
	void AttachHeldController();
	void ApplyView(bool bInstant);

	UFUNCTION()
	void HandleBodyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	TWeakObjectPtr<URemoteOperableComponent> Machine;
	TWeakObjectPtr<URemoteLinkPortComponent> Port;
	ERemoteView View = ERemoteView::Screen;
	bool bCableToMachine = false;
	bool bDebugLink = false;
	float NoSignalTime = 0.0f;
	/** World time of the first link: the key that plugged in (E) is still down for a moment. */
	double PluggedAt = -100.0;
	float SignalTimer = 0.0f;
	float FeedTimer = 0.0f;
	FVector2D MoveInput = FVector2D::ZeroVector;
	bool bMoveThisFrame = false;

	UPROPERTY(Transient)
	TObjectPtr<UEnhancedInputComponent> DriveInput;

	/** Player whose input and view we changed: the body may lose its controller (death, crew change) while driving. */
	TWeakObjectPtr<APlayerController> InputController;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> RuntimeScreenMapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> RuntimeDirectMapping;

	/** Keys of the current machine's abilities, added next to the main mapping. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> AbilityMapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RuntimeMove;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RuntimeLook;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RuntimeStickLook;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RuntimeToggle;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RuntimeSwitch;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RuntimeUnplug;

	/** One action per ability of the current machine (asset or runtime). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> AbilityActions;

	UPROPERTY(Transient)
	TObjectPtr<ARemoteHeldController> HeldController;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasRenderTarget2D> FeedCanvas;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> AddedMapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> AddedAbilityMapping;
};
