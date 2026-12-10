#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "RemoteAbility.generated.h"

class AActor;
class APawn;
class UInputAction;
class URemoteOperableComponent;

/**
 * One thing a machine can do besides moving, bound to a key while it is driven. Abilities are
 * set per machine (Abilities list of its Remote Operable component, or created in the machine's
 * C++ constructor), each instance keeps its own state.
 *
 * Subclass in C++ or Blueprint (OnPressed / OnReleased / OnTick events). Built-in: Use, Grab,
 * Lamp, Scan, Lure, Hop (RemoteAbilities.h).
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class REMOTEOPERATION_API URemoteAbility : public UObject
{
	GENERATED_BODY()

public:
	/** Name on the screen's key list. Empty: the class default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText DisplayName;

	/** Keyboard / mouse key while driving (consumed: the body does not get it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FKey Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FKey GamepadKey;

	/** Optional input action asset instead of Key / GamepadKey (rebinding through the project's input settings). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TObjectPtr<UInputAction> InputAction;

	/** Battery spent per use (seconds of battery). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float BatteryCost = 0.0f;

	/** Seconds before it can be used again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float Cooldown = 0.0f;

	/** Only usable in screen view (needs the camera: scan). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bScreenViewOnly = false;

	/** Called by the machine when it starts (BeginPlay). */
	void Initialize(URemoteOperableComponent* InMachine);

	/** Pressed: checks cooldown and battery, then OnPressed. */
	void Press();
	void Release();
	void Tick(float DeltaTime);
	/** The link ended (or the machine died): stop what needs a driver. */
	void Shutdown();

	UFUNCTION(BlueprintPure, Category = "Ability")
	URemoteOperableComponent* GetMachine() const { return Machine.Get(); }

	UFUNCTION(BlueprintPure, Category = "Ability")
	APawn* GetMachinePawn() const;

	/** DisplayName, or the class default. */
	UFUNCTION(BlueprintPure, Category = "Ability")
	FText GetLabel() const;

	/** Extra battery drain while it runs (seconds of battery per second): a lamp left on. */
	virtual float GetExtraDrain() const { return 0.0f; }

	/** Line for the screen ("Open the vent grille"), empty if nothing to say. */
	virtual FText GetStatusText() const { return FText::GetEmpty(); }

	/** True while it is "on" (lamp lit, object held): shown highlighted on the screen. */
	virtual bool IsActive() const { return false; }

	virtual UWorld* GetWorld() const override;

protected:
	virtual void OnPressed() {}
	virtual void OnReleased() {}
	virtual void OnTick(float DeltaTime) {}
	virtual void OnShutdown() {}
	virtual FText GetDefaultLabel() const;

	/** Viewpoint of the machine (feed camera, else the pawn's eyes). */
	void GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Ability", meta = (DisplayName = "On Pressed"))
	void K2_OnPressed();

	UFUNCTION(BlueprintImplementableEvent, Category = "Ability", meta = (DisplayName = "On Released"))
	void K2_OnReleased();

	UFUNCTION(BlueprintImplementableEvent, Category = "Ability", meta = (DisplayName = "On Tick"))
	void K2_OnTick(float DeltaTime);

	/** Starts the cooldown and spends BatteryCost. Called by Press when OnPressed did something. */
	void Commit();

	/** Set to false in OnPressed to skip the cooldown and battery cost (nothing happened). */
	bool bCommitThisPress = true;

private:
	TWeakObjectPtr<URemoteOperableComponent> Machine;
	double ReadyAt = 0.0;
};
