#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "Interfaces/InputReceiverInterface.h"
#include "Core/ISaveable.h"
#include "GrowthTorchComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGrowthTorchChanged, bool, bBurning);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGrowthTorchFuelChanged, float, Fuel01);

/** What the save keeps of a torch. */
USTRUCT()
struct ORGANICGROWTH_API FGrowthTorchSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	float Fuel = 0.f;
};

/**
 * A hand torch (a cutting torch, a small flamethrower) that burns the growth in front of its owner
 * while its input is held. Uses fuel (seconds of flame), refilled with AddFuel (a canister item,
 * a workbench...). Saved with the owner by a Persistent Actor component.
 *
 * Input: the owner forwards its input (IInputReceiverInterface); InputTag held = burning.
 * Show the flame in Blueprint with OnTorchChanged (Niagara, light, sound). Event bus:
 * Event.Growth.Torch.Started / Stopped / Empty.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class ORGANICGROWTH_API UGrowthTorchComponent : public UActorComponent, public IInputReceiverInterface, public ISaveable
{
	GENERATED_BODY()

public:
	UGrowthTorchComponent();

	/** Input that burns while held. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch")
	FGameplayTag InputTag;

	/** Reach of the flame (cm, from the owner's eyes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch", meta = (ClampMin = "10.0"))
	float Range = 220.f;

	/** Width of the flame (sphere radius, cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch", meta = (ClampMin = "1.0"))
	float Radius = 35.f;

	/** Growth damage per second, kind Growth.Damage.Burn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch", meta = (ClampMin = "0.0"))
	float BurnPerSecond = 45.f;

	/** Seconds of flame in a full tank. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch|Fuel", meta = (ClampMin = "1.0"))
	float MaxFuel = 40.f;

	/** Fuel at the start (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch|Fuel", meta = (ClampMin = "0.0"))
	float Fuel = 20.f;

	/** Never runs out (debug, a fixed torch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch|Fuel")
	bool bInfiniteFuel = false;

	/** Collision channel of the flame sweep. Growth meshes and blockers block it by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UFUNCTION(BlueprintCallable, Category = "Torch")
	void StartBurning();

	UFUNCTION(BlueprintCallable, Category = "Torch")
	void StopBurning();

	UFUNCTION(BlueprintPure, Category = "Torch")
	bool IsBurning() const { return bBurning; }

	/** Adds fuel (seconds). Returns what really went in. */
	UFUNCTION(BlueprintCallable, Category = "Torch")
	float AddFuel(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Torch")
	float GetFuel01() const { return MaxFuel > 0.f ? Fuel / MaxFuel : 0.f; }

	/** Burning started (true) or stopped (false). */
	UPROPERTY(BlueprintAssignable, Category = "Torch")
	FOnGrowthTorchChanged OnTorchChanged;

	UPROPERTY(BlueprintAssignable, Category = "Torch")
	FOnGrowthTorchFuelChanged OnFuelChanged;

	/**
	 * Every actor a flame touches, each frame, growth or not: torch owner, touched actor, burn damage
	 * of the frame. For bridges (something else that burns). Shared by all worlds: check yours.
	 */
	DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnTorchTouchedNative, AActor* /*TorchOwner*/, AActor* /*Target*/, float /*Damage*/);
	static FOnTorchTouchedNative OnTorchTouchedNative;

	//~ IInputReceiverInterface
	virtual void HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent) override;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void BurnInFront(float DeltaTime);
	void Publish(const FGameplayTag& EventTag) const;

	bool bBurning = false;
};
