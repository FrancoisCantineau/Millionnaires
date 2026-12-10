#pragma once

#include "CoreMinimal.h"
#include "CrewMomentActivity.h"
#include "GameFramework/Actor.h"
#include "InteractionInterface.h"
#include "CrewMomentSpot.generated.h"

class UAudioComponent;
class UStaticMeshComponent;
struct FCrewScene;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCrewMomentLine, const FText&, SpeakerName, const FText&, Text, USoundBase*, Voice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCrewMomentStarted, const FCrewMomentOutcome&, Outcome);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCrewMomentEnded);

/**
 * A place in the hub where the player spends a moment with the crew: the mess table, the
 * record player, the crew lockers, a bunk. The player looks at it and uses it; Activity decides
 * what happens. Then the crew talks (a scene from the conversation sets) while the music plays.
 * Busy until the scene is over.
 */
UCLASS(Blueprintable)
class CREWMOMENTS_API ACrewMomentSpot : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ACrewMomentSpot();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crew Moments")
	TObjectPtr<USceneComponent> Root;

	/** Table, record player, lockers, bunk: the interaction trace hits it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crew Moments")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Music and voices of the scene. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crew Moments")
	TObjectPtr<UAudioComponent> MusicAudio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crew Moments")
	TObjectPtr<UAudioComponent> VoiceAudio;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Crew Moments")
	TObjectPtr<UCrewMomentActivity> Activity;

	UPROPERTY(BlueprintAssignable, Category = "Crew Moments")
	FOnCrewMomentLine OnLineSpoken;

	UPROPERTY(BlueprintAssignable, Category = "Crew Moments")
	FOnCrewMomentStarted OnMomentStarted;

	UPROPERTY(BlueprintAssignable, Category = "Crew Moments")
	FOnCrewMomentEnded OnMomentEnded;

	UFUNCTION(BlueprintPure, Category = "Crew Moments")
	bool IsBusy() const { return bBusy; }

	/** Runs the activity for Player (the interaction does it). */
	UFUNCTION(BlueprintCallable, Category = "Crew Moments")
	bool StartMoment(AActor* Player);

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void PlayNextLine();
	void FinishScene();
	FText GetSpeakerName(FName MemberId) const;

	struct FQueuedLine
	{
		FName Speaker;
		FText Text;
		TObjectPtr<USoundBase> Voice;
	};
	TArray<FQueuedLine> Queue;
	FTimerHandle LineTimer;
	bool bBusy = false;
};
