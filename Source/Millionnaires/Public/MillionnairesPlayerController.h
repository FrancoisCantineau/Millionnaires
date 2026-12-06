#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MillionnairesPlayerController.generated.h"

class UCharacterDefinition;
class UContextCameraComponent;
class UContextInputMappingDataAsset;
class UContextInputRouterComponent;
class UInputAction;
class UInputChallengeComponent;
class UInputMappingContext;
struct FInputActionInstance;

/** High-level game phases. */
UENUM(BlueprintType)
enum class EMillionairesGamePhase : uint8
{
	Dispatch UMETA(DisplayName = "Dispatch"),
	Mission  UMETA(DisplayName = "Mission")
};

/**
 * First person player controller.
 * - Binds every input action listed in InputDataAssets and hands it to the context router
 *   (ContextFramework), which sends it to the receiver of the active context (usually the pawn).
 *   Look input goes to the context camera when it wants it, else to the control rotation.
 * - Switches between the Dispatch phase (top-down camera tagged DispatchCameraTag, mouse cursor)
 *   and the Mission phase (first person).
 */
UCLASS(abstract, config = "Game")
class MILLIONNAIRES_API AMillionnairesPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMillionnairesPlayerController();

	UFUNCTION()
	void HandleLookInput(FVector2D Value);

	FORCEINLINE UInputChallengeComponent* GetChallengeComponent() const { return ChallengeComponent; }

	UFUNCTION(BlueprintCallable, Category = "Phase")
	void EnterDispatchPhase();

	UFUNCTION(BlueprintCallable, Category = "Phase")
	void EnterMissionPhase(UCharacterDefinition* SelectedCharacter);

	UFUNCTION(BlueprintPure, Category = "Phase")
	EMillionairesGamePhase GetCurrentPhase() const { return CurrentPhase; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	void OnInput(const FInputActionInstance& Instance);

	/** Every action of these assets is bound and routed by tag to the active context. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<TObjectPtr<UContextInputMappingDataAsset>> InputDataAssets;

	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	/** Added only when touch controls are not used. */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<TObjectPtr<UInputMappingContext>> MobileExcludedMappingContexts;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Actions")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Actions")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	UPROPERTY(VisibleAnywhere, Category = "Input")
	TObjectPtr<UContextInputRouterComponent> InputRouterComponent;

	UPROPERTY(VisibleAnywhere, Category = "Challenge")
	TObjectPtr<UInputChallengeComponent> ChallengeComponent;

	UPROPERTY(Transient)
	TObjectPtr<UContextCameraComponent> CameraComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Phase|Runtime")
	EMillionairesGamePhase CurrentPhase = EMillionairesGamePhase::Dispatch;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase|Camera")
	FName DispatchCameraTag = FName("DispatchCamera");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase|Camera", meta = (ClampMin = "0.0"))
	float PhaseTransitionBlendTime = 1.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> DispatchCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Phase|Runtime")
	TObjectPtr<UCharacterDefinition> LastSelectedCharacter;

	bool ShouldUseTouchControls() const;
	void InitializeDispatchCamera();

	UFUNCTION()
	void HandleSelectedCharacterChanged(UCharacterDefinition* NewSelection);
};
