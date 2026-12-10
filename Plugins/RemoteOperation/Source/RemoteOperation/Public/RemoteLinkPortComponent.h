#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameplayTagContainer.h"
#include "RemoteLinkPortComponent.generated.h"

class AActor;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class URemoteOperableComponent;
class UTexture;

/**
 * Where the held controller is plugged: a socket on a terminal, a wall box, a maintenance panel.
 * Its location is where the cable ends and where the radio signal starts. A port with a screen
 * (set by its owner, see ARemoteTerminal) shows the machine's camera and allows the screen view.
 */
UCLASS(ClassGroup = (RemoteOperation), meta = (BlueprintSpawnableComponent))
class REMOTEOPERATION_API URemoteLinkPortComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	URemoteLinkPortComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Machines this port drives, in switching order. Empty: every machine its signal reaches. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Remote Port")
	TArray<TObjectPtr<AActor>> Machines;

	/** Only machines of these kinds (empty = all). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Port")
	FGameplayTagContainer AllowedKinds;

	/** The operator must carry a controller (item of category ControllerItemCategory). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Port")
	bool bRequiresController = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Port", meta = (EditCondition = "bRequiresController"))
	FGameplayTag ControllerItemCategory;

	/** Multiplies the machines' radio range from this port (a big antenna). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Port", meta = (ClampMin = "0"))
	float RangeMultiplier = 1.0f;

	/** Switched off (power cut through a bridge): cannot be used, links through it drop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Port")
	bool bPowered = true;

	UFUNCTION(BlueprintCallable, Category = "Remote Port")
	void SetPowered(bool bInPowered);

	/** Gives the port a screen: Screen's material MaterialIndex gets a dynamic instance whose TextureParameter shows the feed. ViewCamera frames the screen for the screen view. */
	UFUNCTION(BlueprintCallable, Category = "Remote Port")
	void SetScreen(UPrimitiveComponent* Screen, int32 MaterialIndex, FName TextureParameter, UCameraComponent* ViewCamera);

	UFUNCTION(BlueprintPure, Category = "Remote Port")
	bool HasScreen() const { return ScreenMaterial.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Remote Port")
	UCameraComponent* GetViewCamera() const { return ScreenCamera.Get(); }

	/** Shows Texture on the screen (null = idle screen). */
	void ShowOnScreen(UTexture* Texture);

	/** Machines that can be linked from here now, in order (available, reached by the signal). */
	UFUNCTION(BlueprintCallable, Category = "Remote Port")
	TArray<URemoteOperableComponent*> GetLinkableMachines() const;

	/** Machines this port knows (Machines, or every registered machine), whatever their state. */
	TArray<URemoteOperableComponent*> GetCandidateMachines() const;

	bool AcceptsMachine(const URemoteOperableComponent* Machine) const;

private:
	TWeakObjectPtr<UMaterialInstanceDynamic> ScreenMaterial;
	TWeakObjectPtr<UCameraComponent> ScreenCamera;
	FName ScreenParameter;
};
