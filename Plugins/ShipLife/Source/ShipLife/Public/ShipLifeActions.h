#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "ShipLifeActions.generated.h"

class AActor;
class APawn;
class AShipLifeMarker;
class UShipLifeEventDefinition;
class USoundAttenuation;
class USoundBase;

/** Where and for whom an event plays. */
USTRUCT(BlueprintType)
struct SHIPLIFE_API FShipLifeContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ship Life")
	TObjectPtr<UShipLifeEventDefinition> Definition;

	/** The chosen marker (null when the event needs none). */
	UPROPERTY(BlueprintReadOnly, Category = "Ship Life")
	TObjectPtr<AShipLifeMarker> Marker;

	/** Marker location, or a point near the listener. */
	UPROPERTY(BlueprintReadOnly, Category = "Ship Life")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Ship Life")
	TObjectPtr<APawn> Listener;
};

/**
 * One step of a ship life event. Instanced in the event definition; subclass in C++ or
 * Blueprint (override Execute) for new kinds of steps.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class SHIPLIFE_API UShipLifeAction : public UObject
{
	GENERATED_BODY()

public:
	/** Seconds after the event starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0.0"))
	float Delay = 0.f;

	/** Runs the step. World is valid during the call (GetWorld). */
	void Run(UWorld* World, const FShipLifeContext& Context);

	virtual UWorld* GetWorld() const override;

protected:
	UFUNCTION(BlueprintNativeEvent, Category = "Ship Life")
	void Execute(const FShipLifeContext& Context);
	virtual void Execute_Implementation(const FShipLifeContext& Context) {}

private:
	TWeakObjectPtr<UWorld> RunWorld;
};

/** Plays a sound at the marker (3D) or for the listener only (2D). */
UCLASS(meta = (DisplayName = "Play sound"))
class SHIPLIFE_API UShipLifeAction_PlaySound : public UShipLifeAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	TObjectPtr<USoundBase> Sound;

	/** At the marker / event location; off = 2D (a voice in the head, a ship-wide rumble). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	bool bAtLocation = true;

	/** Offset from the location (marker space). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "bAtLocation"))
	FVector Offset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FVector2D VolumeRange = FVector2D(0.9f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FVector2D PitchRange = FVector2D(0.95f, 1.05f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "bAtLocation"))
	TObjectPtr<USoundAttenuation> Attenuation;

protected:
	virtual void Execute_Implementation(const FShipLifeContext& Context) override;
};

/**
 * Publishes a bus event at the location: the glue to every other system without depending on
 * it (Atmosphere.Scare.LightCascade, Event.Intercom.Broadcast with a voice as payload, a door
 * or elevator listening to its own tag...).
 */
UCLASS(meta = (DisplayName = "Broadcast bus event"))
class SHIPLIFE_API UShipLifeAction_BroadcastEvent : public UShipLifeAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FGameplayTagContainer AdditionalTags;

	/** e.g. the sound for Event.Intercom.Broadcast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	TObjectPtr<UObject> Payload;

protected:
	virtual void Execute_Implementation(const FShipLifeContext& Context) override;
};

/** Tells the marker to play a cue (its Blueprint animates: phone shakes, elevator doors open). */
UCLASS(meta = (DisplayName = "Marker cue"))
class SHIPLIFE_API UShipLifeAction_MarkerCue : public UShipLifeAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FName Cue = TEXT("Activate");

protected:
	virtual void Execute_Implementation(const FShipLifeContext& Context) override;
};

/** Spawns an actor at the location (a steam leak emitter, a rolling can, a dropped object). */
UCLASS(meta = (DisplayName = "Spawn actor"))
class SHIPLIFE_API UShipLifeAction_SpawnActor : public UShipLifeAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	TSoftClassPtr<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FTransform RelativeTransform;

	/** 0 = stays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0.0"))
	float LifeSpan = 0.f;

protected:
	virtual void Execute_Implementation(const FShipLifeContext& Context) override;
};

/** Adds a ship state tag (for Duration seconds, 0 = until removed) or removes one. */
UCLASS(meta = (DisplayName = "Ship state tag"))
class SHIPLIFE_API UShipLifeAction_StateTag : public UShipLifeAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FGameplayTag Tag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	bool bAdd = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0.0", EditCondition = "bAdd"))
	float Duration = 0.f;

protected:
	virtual void Execute_Implementation(const FShipLifeContext& Context) override;
};

/** Chains another event (same marker if it fits, otherwise chosen again). */
UCLASS(meta = (DisplayName = "Trigger another event"))
class SHIPLIFE_API UShipLifeAction_TriggerEvent : public UShipLifeAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	TObjectPtr<UShipLifeEventDefinition> Event;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	bool bSameMarker = true;

protected:
	virtual void Execute_Implementation(const FShipLifeContext& Context) override;
};
