#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "CrewRescueTypes.h"
#include "RecruitableCrewComponent.generated.h"

class UAudioComponent;
class UCrewRescueSubsystem;

UENUM(BlueprintType)
enum class ECrewRescueState : uint8
{
	/** Not found yet: hiding, calling for help. */
	Lost,
	/** Found, talking, not yet hired (requirements, locked room). */
	Found,
	/** Hired, walking back alone or following the player. */
	Recruited,
	/** Arrived in the control room (the actor is removed). */
	Arrived,
	/** Gone for this run: nobody answered its calls in time (the actor is removed). */
	Taken
};

UENUM(BlueprintType)
enum class ECrewReturnMode : uint8
{
	/** Goes back to the control room on its own (despawns once out of sight). */
	ReturnAlone,
	/** Follows the player until a rally point (escort: keep them alive). */
	FollowPlayer
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCrewLineSpoken, const FText&, Subtitle, USoundBase*, Voice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCrewStateChanged, ECrewRescueState, NewState);

/**
 * Makes any pawn a lost crewmate the player can hire. Add it to the NPC Blueprint.
 *
 * - Lost: calls for help every DistressInterval (voice played at the crewmate: enable occlusion
 *   in its attenuation so the door muffles it; relayed by the ship's speakers through
 *   Event.Intercom.Broadcast).
 * - Found once the player comes within ContactRadius with a line of sight (or talks to it):
 *   greets. While a requirement is unmet (room still locked, needs a medkit...), talking makes it
 *   say what it needs and the prompt shows it.
 * - Recruited: requirements fulfilled (item handed over), Event.Crew.Recruited published with
 *   Profile as payload (Dispatch adds the agent), then it walks back or follows the player.
 * - Saved: a recruited crewmate never comes back to its room after a reload.
 */
UCLASS(ClassGroup = (Crew), meta = (BlueprintSpawnableComponent))
class CREWRESCUE_API URecruitableCrewComponent : public UActorComponent, public IInteractionInterface
{
	GENERATED_BODY()

public:
	URecruitableCrewComponent();

	/** Stable id (save, Dispatch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FName CrewId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FText DisplayName;

	/** Passed to whoever hires (e.g. a UDispatchAgentProfile). Opaque here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	TObjectPtr<UObject> Profile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FGameplayTag CrewTag;

	/** Door / hatch keeping the crewmate in (lockable). Used by "Room unlocked". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	TSoftObjectPtr<AActor> RoomDoor;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Crew")
	TArray<TObjectPtr<UCrewRecruitRequirement>> Requirements;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	ECrewReturnMode ReturnMode = ECrewReturnMode::ReturnAlone;

	/** Actor tag of the rally points (control room) a following crewmate must reach. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FName RallyPointTag = TEXT("Crew.RallyPoint");

	// --- Voice -------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice")
	TArray<FCrewLine> DistressLines;

	/** Seconds between calls for help (random in [X, Y]). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice")
	FVector2D DistressInterval = FVector2D(40.f, 90.f);

	/** Relay distress calls on the ship's speakers (intercom). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice")
	bool bDistressOnIntercom = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice")
	TArray<FCrewLine> GreetingLines;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice")
	TArray<FCrewLine> RecruitedLines;

	/** Shows subtitles as debug text until a subtitle widget listens to OnLineSpoken. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice")
	bool bDebugSubtitles = true;

	/**
	 * Calls for help nobody answers before the crewmate is gone for this run (Taken). Counted by
	 * whoever relays its calls (the intercom bridge: one per missed call). 0 = never taken.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew|Voice", meta = (ClampMin = "0"))
	int32 MaxUnansweredCalls = 0;

	/** First contact distance (with line of sight). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew", meta = (ClampMin = "0.0"))
	float ContactRadius = 500.f;

	// --- API ---------------------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Crew")
	bool TryRecruit(AActor* Recruiter);

	/** Called by a director right after spawning this NPC (before its first tick). */
	UFUNCTION(BlueprintCallable, Category = "Crew")
	void ConfigurePlacement(FName InCrewId, AActor* InRoomDoor, UObject* InProfile);

	/** Says a line (voice at the crewmate + subtitle event). */
	UFUNCTION(BlueprintCallable, Category = "Crew")
	void Speak(const FCrewLine& Line);

	UFUNCTION(BlueprintPure, Category = "Crew")
	ECrewRescueState GetRescueState() const { return RescueState; }

	/** The last line it said (a relay copies it: intercom call, radio). */
	UFUNCTION(BlueprintPure, Category = "Crew")
	FCrewLine GetLastSpokenLine() const { return LastLine; }

	/** One more call for help went unanswered: past MaxUnansweredCalls the crewmate is Taken. */
	UFUNCTION(BlueprintCallable, Category = "Crew")
	void RegisterUnansweredCall();

	/** Someone answered: the count starts over. */
	UFUNCTION(BlueprintCallable, Category = "Crew")
	void ResetUnansweredCalls() { UnansweredCalls = 0; }

	/** Gone for this run (saved): Event.Crew.Taken, the actor is removed. Only while Lost. */
	UFUNCTION(BlueprintCallable, Category = "Crew")
	void BeTaken();

	/** First unmet requirement for Recruiter, or null. */
	UFUNCTION(BlueprintPure, Category = "Crew")
	UCrewRecruitRequirement* GetUnmetRequirement(AActor* Recruiter) const;

	UPROPERTY(BlueprintAssignable, Category = "Crew")
	FOnCrewLineSpoken OnLineSpoken;

	UPROPERTY(BlueprintAssignable, Category = "Crew")
	FOnCrewStateChanged OnStateChanged;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	ECrewRescueState RescueState = ECrewRescueState::Lost;
	FTimerHandle DistressTimer;
	FTimerHandle ContactTimer;
	FTimerHandle ReturnTimer;
	FDelegateHandle RestoredHandle;
	double LastSpokeTime = -100.0;
	FCrewLine LastLine;
	int32 UnansweredCalls = 0;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceAudio;

	UCrewRescueSubsystem* GetCrewSubsystem() const;
	void StartRescue();
	/** A save was loaded: starts over from what it says. */
	void HandleRestored();
	void AnnounceArrival();
	void SetRescueState(ECrewRescueState NewState);
	void CallForHelp();
	void CheckContact();
	void UpdateReturn();
	void ScheduleDistress();
	void MarkFound(AActor* ByWho);
	void Publish(const FGameplayTag& EventTag, AActor* Who, UObject* Payload, const FGameplayTag& Extra = FGameplayTag());
	const AActor* GetLocalPlayerPawn() const;
};
