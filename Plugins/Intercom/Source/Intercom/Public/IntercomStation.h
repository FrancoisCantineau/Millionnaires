#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "IntercomTypes.h"
#include "IntercomStation.generated.h"

class UAudioComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIntercomStationRinging, bool, bRinging);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIntercomStationDisplay, const FText&, Text);

/**
 * An intercom box on a wall. Calls come FROM stations (the one nearest the caller) and ring AT
 * consoles (bIsConsole: the control room). A console shows the calling station's name on its
 * display: that is how the player knows where a call really comes from. Add
 * UIntercomButtonComponent buttons to a console (answer, questions, hang up) in a Blueprint child.
 */
UCLASS(Blueprintable)
class INTERCOM_API AIntercomStation : public AActor
{
	GENERATED_BODY()

public:
	AIntercomStation();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Intercom")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Intercom")
	TObjectPtr<UStaticMeshComponent> BoxMesh;

	/** Console only: caller and calling station ("Nadia - Cold room, deck 2"). Hidden on plain stations. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Intercom")
	TObjectPtr<UTextRenderComponent> Display;

	/** Shown on the console when a call comes from here ("Cold room, deck 2"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	FText StationName;

	/** Where it is, for other systems (a Zone.* tag, a deck...). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	FGameplayTag LocationTag;

	/** Calls ring here and are answered here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	bool bIsConsole = false;

	/** A dead box (power cut, smashed): no call can come from or ring here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Intercom")
	bool bWorking = true;

	UPROPERTY(BlueprintAssignable, Category = "Intercom")
	FOnIntercomStationRinging OnRinging;

	/** The console's display changed (drive a screen widget from it). */
	UPROPERTY(BlueprintAssignable, Category = "Intercom")
	FOnIntercomStationDisplay OnDisplayChanged;

	UFUNCTION(BlueprintCallable, Category = "Intercom")
	void SetWorking(bool bInWorking);

	UFUNCTION(BlueprintPure, Category = "Intercom")
	FText GetStationNameOrDefault() const;

	UFUNCTION(BlueprintPure, Category = "Intercom")
	bool IsRinging() const { return bIsRinging; }

	// --- Driven by UIntercomSubsystem (consoles) ---

	void SetRinging(bool bRinging);
	void SetDisplayText(const FText& Text);
	/** Plays a caller's voice here (with or without the impostor's tells). */
	void PlayVoice(const FIntercomLine& Line, bool bImpostor);
	/** Starts / stops the line bed (breath, room tone) of a connected real call. */
	void SetLineBed(bool bOn);
	void PlayCue(USoundBase* Sound);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Intercom")
	TObjectPtr<UAudioComponent> RingAudio;

	UPROPERTY(VisibleAnywhere, Category = "Intercom")
	TObjectPtr<UAudioComponent> VoiceAudio;

	UPROPERTY(VisibleAnywhere, Category = "Intercom")
	TObjectPtr<UAudioComponent> BedAudio;

	bool bIsRinging = false;
	bool bBedOn = false;
};
