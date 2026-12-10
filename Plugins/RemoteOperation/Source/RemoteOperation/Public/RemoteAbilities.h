#pragma once

#include "CoreMinimal.h"
#include "RemoteAbility.h"
#include "Engine/EngineTypes.h"
#include "RemoteAbilities.generated.h"

class USoundBase;
class UPrimitiveComponent;

/**
 * Uses what is in front of the machine: anything carrying a Remote Access component (lever,
 * terminal, vent grille seen from inside, valve), or with bAnyInteractable any interactable
 * actor or component (IInteractionInterface, with the machine as interactor).
 */
UCLASS(meta = (DisplayName = "Use"))
class REMOTEOPERATION_API URemoteAbility_Use : public URemoteAbility
{
	GENERATED_BODY()

public:
	URemoteAbility_Use();

	/** Reach from the viewpoint (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use", meta = (ClampMin = "10"))
	float Reach = 120.0f;

	/** Also uses any interactable, not only Remote Access components. Careful: an interactable may expect a character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Use")
	bool bAnyInteractable = false;

	virtual FText GetStatusText() const override;

protected:
	virtual void OnPressed() override;
	virtual void OnTick(float DeltaTime) override;
	virtual FText GetDefaultLabel() const override;

private:
	/** Actor or component under the crosshair that can be used. */
	UObject* FindTarget(FText& OutLabel) const;

	TWeakObjectPtr<UObject> Focus;
	FText FocusLabel;
};

/** Picks up one small object (light enough, or tagged Remote.Grabbable) and drops it on second press. */
UCLASS(meta = (DisplayName = "Grab"))
class REMOTEOPERATION_API URemoteAbility_Grab : public URemoteAbility
{
	GENERATED_BODY()

public:
	URemoteAbility_Grab();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "10"))
	float Reach = 90.0f;

	/** Heaviest simulated object it can lift (kg). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab", meta = (ClampMin = "0"))
	float MaxMass = 6.0f;

	/** Actors with this tag can be grabbed whatever their mass (keys, cards, fuses). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	FName GrabbableTag = TEXT("Remote.Grabbable");

	/** Where the object is held, in the machine's frame (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grab")
	FVector HoldOffset = FVector(16.0f, 0.0f, 6.0f);

	virtual bool IsActive() const override { return Held.IsValid(); }
	virtual FText GetStatusText() const override;

	/** Drops what it holds (link lost, machine destroyed...). */
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void Drop();

	UFUNCTION(BlueprintPure, Category = "Grab")
	AActor* GetHeldActor() const { return Held.Get(); }

protected:
	virtual void OnPressed() override;
	virtual void OnShutdown() override;
	virtual FText GetDefaultLabel() const override;

private:
	AActor* FindGrabbable() const;

	TWeakObjectPtr<AActor> Held;
	TWeakObjectPtr<UPrimitiveComponent> HeldPrimitive;
	bool bHeldWasSimulating = false;
	TEnumAsByte<ECollisionEnabled::Type> HeldCollision = ECollisionEnabled::QueryAndPhysics;
};

/**
 * Toggles the machine's lights (light components carrying LightComponentTag). A lit machine is
 * seen: light-sensitive creatures react to it (LightSense counts every light in the level).
 */
UCLASS(meta = (DisplayName = "Lamp"))
class REMOTEOPERATION_API URemoteAbility_Lamp : public URemoteAbility
{
	GENERATED_BODY()

public:
	URemoteAbility_Lamp();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamp")
	FName LightComponentTag = TEXT("RemoteLamp");

	/** Extra battery drain while lit (seconds of battery per second). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamp", meta = (ClampMin = "0"))
	float DrainWhileOn = 0.6f;

	/** Keeps the lamp on after the link ends (a lit drone left behind is a lure). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamp")
	bool bStaysOnWhenUnlinked = false;

	UFUNCTION(BlueprintCallable, Category = "Lamp")
	void SetLampOn(bool bOn);

	virtual bool IsActive() const override { return bOn; }
	virtual float GetExtraDrain() const override { return bOn ? DrainWhileOn : 0.0f; }

protected:
	virtual void OnPressed() override;
	virtual void OnShutdown() override;
	virtual FText GetDefaultLabel() const override;

private:
	bool bOn = false;
};

/**
 * Sweeps the camera's view: pawns that are not players (and actors tagged Remote.Scannable) in
 * range, in the cone and in line of sight are marked on every feed for MarkDuration seconds.
 */
UCLASS(meta = (DisplayName = "Scan"))
class REMOTEOPERATION_API URemoteAbility_Scan : public URemoteAbility
{
	GENERATED_BODY()

public:
	URemoteAbility_Scan();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scan", meta = (ClampMin = "100"))
	float Range = 1800.0f;

	/** Half angle of the scanned cone (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scan", meta = (ClampMin = "1", ClampMax = "90"))
	float HalfAngle = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scan", meta = (ClampMin = "0.5"))
	float MarkDuration = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scan")
	FName ScannableTag = TEXT("Remote.Scannable");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scan")
	TObjectPtr<USoundBase> ScanSound;

	virtual FText GetStatusText() const override;

protected:
	virtual void OnPressed() override;
	virtual FText GetDefaultLabel() const override;

private:
	int32 LastFound = -1;
	double LastScanTime = -100.0;
};

/** Makes a noise (beep, clatter) that AI hears: lures creatures away from the operator's body, or onto the machine. */
UCLASS(meta = (DisplayName = "Lure"))
class REMOTEOPERATION_API URemoteAbility_Lure : public URemoteAbility
{
	GENERATED_BODY()

public:
	URemoteAbility_Lure();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure", meta = (ClampMin = "0"))
	float Loudness = 1.0f;

	/** How far AI can hear it (cm, 0 = their own hearing range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure", meta = (ClampMin = "0"))
	float MaxRange = 2500.0f;

	/** Noise tag given to AI hearing (behaviours can tell a lure from footsteps). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure")
	FName NoiseTag = TEXT("RemoteLure");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lure")
	TObjectPtr<USoundBase> Sound;

protected:
	virtual void OnPressed() override;
	virtual FText GetDefaultLabel() const override;
};

/** Jump / hop / let go of the wall (IRemoteMachineInterface::RemoteJump, or ACharacter::Jump). */
UCLASS(meta = (DisplayName = "Hop"))
class REMOTEOPERATION_API URemoteAbility_Hop : public URemoteAbility
{
	GENERATED_BODY()

public:
	URemoteAbility_Hop();

protected:
	virtual void OnPressed() override;
	virtual FText GetDefaultLabel() const override;
};
