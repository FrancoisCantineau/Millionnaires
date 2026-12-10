#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ServiceTypes.h"
#include "ServiceAutomatonProfile.generated.h"

class USoundBase;

/**
 * What a kind of service automaton is and does: its requests, its idle routines, its voice, how
 * it malfunctions. One asset per kind (bartender, cleaning robot, coffee machine...), shared by
 * every automaton of that kind.
 */
UCLASS(BlueprintType)
class SERVICEAUTOMATA_API UServiceAutomatonProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Name shown in prompts ("Arthur", "Coffee machine"). The component can override it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	/** What it does (Service.Role.*): call buttons and commands find automata by role. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (Categories = "Service.Role"))
	FGameplayTagContainer Roles;

	// --- Requests ----------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Requests", meta = (TitleProperty = "Id"))
	TArray<FServiceRequest> Requests;

	// --- Idle --------------------------------------------------------------------------------

	/** Picked at random (weights) when it has nothing to do: patrol, clean, polish a glass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle")
	TArray<FServiceRoutine> IdleRoutines;

	/** Seconds between two idle routines (min, max). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle")
	FVector2D IdlePause = FVector2D(4.f, 10.f);

	/** Idle lines are said when the player is closer than this (0 = never). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle", meta = (ClampMin = "0.0"))
	float IdleChatterRadius = 600.f;

	/** Seconds between two idle lines (min, max). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Idle")
	FVector2D IdleChatterInterval = FVector2D(25.f, 60.f);

	// --- Voice -------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	FServiceVoice Voice;

	// --- Power -------------------------------------------------------------------------------

	/** Seconds between the power coming back and the automaton working again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power", meta = (ClampMin = "0.0"))
	float RebootSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<USoundBase> PowerDownSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<USoundBase> RebootSound;

	/** Color of its status lights (lights tagged ServiceLight on the actor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power")
	FLinearColor LightColor = FLinearColor(0.55f, 0.8f, 1.f);

	// --- Malfunction -------------------------------------------------------------------------

	/** Chance to come back broken after a power cut (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MalfunctionChanceOnReboot = 0.25f;

	/** Chance per minute of play to start malfunctioning on its own (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MalfunctionChancePerMinute = 0.f;

	/** How long a malfunction lasts, seconds (min, max). 0 = until rebooted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction")
	FVector2D MalfunctionDuration = FVector2D(40.f, 120.f);

	/** Played instead of the idle routines while it malfunctions (empty = idle routines). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction")
	TArray<FServiceRoutine> MalfunctionRoutines;

	/** While malfunctioning, chance to refuse a request with a broken line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RefuseChance = 0.35f;

	/** While malfunctioning, chance to serve another request than the one asked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WrongRequestChance = 0.3f;

	/** Noise heard by the AI every NoiseInterval while malfunctioning (0 = silent for the AI). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.0"))
	float NoiseRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction", meta = (ClampMin = "0.5"))
	float NoiseInterval = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction")
	FName NoiseTag = TEXT("ServiceMalfunction");

	/** Played with the noise (servo grinding, a broken jingle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction")
	TObjectPtr<USoundBase> MalfunctionSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction")
	FLinearColor MalfunctionLightColor = FLinearColor(1.f, 0.45f, 0.05f);

	/** Extra bus events published when it starts to malfunction (Sender = the automaton). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Malfunction")
	FGameplayTagContainer MalfunctionEvents;

	// --- Movement ----------------------------------------------------------------------------

	/** Walking speed set on a character's movement at start (0 = keep the actor's). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float WalkSpeed = 0.f;

	// --- Lookups -----------------------------------------------------------------------------

	const FServiceRequest* FindRequest(FName RequestId) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
