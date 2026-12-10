#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Map/Events/IncidentManager.h"
#include "ShipAlarm.generated.h"

class UAudioComponent;
class UPointLightComponent;
class USoundBase;
class USpotLightComponent;
class UStaticMeshComponent;

/**
 * A rotating beacon and a klaxon that react to the incidents of their zone. Place one per room or
 * corridor section that should warn the player.
 *
 * - Active while an incident reaches its Zone / Floor (hierarchical, like lamps) with at least
 *   MinSeverity and passes IncidentFilter. Incidents made from data only count if their definition
 *   has bTriggersAlarm.
 * - Colour, rotation speed and klaxon follow the worst incident's severity.
 * - The klaxon stops after KlaxonDuration (the beacon keeps turning): realistic, and the player can
 *   still hear the ship. SilenceKlaxon() stops it at once (a switch on the wall).
 * - Battery backed by default: it keeps working during a power cut, which is when it matters.
 *
 * Mesh and sounds are set in the Blueprint child. OnAlarmStarted / OnAlarmStopped / OnAlarmSeverityChanged
 * let it add sparks, a screen message...
 */
UCLASS(Blueprintable)
class SHIPWORLD_API AShipAlarm : public AActor
{
	GENERATED_BODY()

public:
	AShipAlarm();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "Alarm")
	bool IsAlarmActive() const { return bActive; }

	UFUNCTION(BlueprintPure, Category = "Alarm")
	EShipIncidentSeverity GetCurrentSeverity() const { return CurrentSeverity; }

	/** Stops the klaxon until the alarm stops and starts again (the beacon keeps turning). */
	UFUNCTION(BlueprintCallable, Category = "Alarm")
	void SilenceKlaxon();

	/** Re-reads the incidents (called on every incident change). */
	UFUNCTION(BlueprintCallable, Category = "Alarm")
	void RefreshAlarm();

	UFUNCTION(BlueprintImplementableEvent, Category = "Alarm")
	void OnAlarmStarted(EShipIncidentSeverity Severity);

	UFUNCTION(BlueprintImplementableEvent, Category = "Alarm")
	void OnAlarmStopped();

	UFUNCTION(BlueprintImplementableEvent, Category = "Alarm")
	void OnAlarmSeverityChanged(EShipIncidentSeverity Severity);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	/** Turns while active; the two spots are attached to it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<USceneComponent> RotatorPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<USpotLightComponent> SpotA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<USpotLightComponent> SpotB;

	/** Soft glow around the beacon itself. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alarm")
	TObjectPtr<UAudioComponent> Klaxon;

	/** Zone watched (hierarchical: Zone.Quarter also hears incidents of the whole ship). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Zone")
	FGameplayTag Zone;

	/** Deck watched, -1 = any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Zone")
	int32 Floor = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Zone")
	EShipIncidentSeverity MinSeverity = EShipIncidentSeverity::Major;

	/** Only these incident types (and their children). Empty = every type. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Zone")
	FGameplayTagContainer IncidentFilter;

	/** Hand-made incidents (no definition: console power cuts, old Blueprints) count too. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Zone")
	bool bReactToIncidentsWithoutDefinition = true;

	/** Keeps working during a power cut of its zone. False = goes dark with the zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Zone")
	bool bBatteryBacked = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Look")
	FLinearColor MinorColor = FLinearColor(1.f, 0.75f, 0.1f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Look")
	FLinearColor MajorColor = FLinearColor(1.f, 0.35f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Look")
	FLinearColor CriticalColor = FLinearColor(1.f, 0.f, 0.f);

	/** Spot intensity in candelas (Movable lights, Lumen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Look", meta = (ClampMin = "0"))
	float SpotIntensity = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Look", meta = (ClampMin = "0"))
	float GlowIntensity = 6.f;

	/** Degrees per second, multiplied by 1 / 1.5 / 2 for minor / major / critical. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Look", meta = (ClampMin = "0"))
	float RotationSpeed = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Sound")
	TObjectPtr<USoundBase> MinorKlaxon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Sound")
	TObjectPtr<USoundBase> MajorKlaxon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Sound")
	TObjectPtr<USoundBase> CriticalKlaxon = nullptr;

	/** Seconds the klaxon sounds after the alarm starts or gets worse. 0 = as long as the alarm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alarm|Sound", meta = (ClampMin = "0"))
	float KlaxonDuration = 20.f;

private:
	UFUNCTION()
	void HandleIncidentChanged(FShipIncident Incident);

	UFUNCTION()
	void HandleIncidentsRestored();

	bool Counts(const FShipIncident& Incident) const;
	void StartAlarm(EShipIncidentSeverity Severity);
	void StopAlarm();
	void ApplyLook(EShipIncidentSeverity Severity);
	void StartKlaxon(EShipIncidentSeverity Severity);
	void StopKlaxon();

	bool bActive = false;
	EShipIncidentSeverity CurrentSeverity = EShipIncidentSeverity::Minor;
	float CurrentRotationSpeed = 0.f;
	FTimerHandle KlaxonTimer;
};
