#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ServiceTask.h"
#include "ServiceTypes.h"
#include "ServiceTasks.generated.h"

class UAnimMontage;
class UAudioComponent;
class USceneComponent;
class USoundBase;

/** Where a Move To step goes. */
UENUM(BlueprintType)
enum class EServiceMoveTarget : uint8
{
	/** The actor who asked (follows them if they move). */
	Requester,
	/** A spot (UServiceSpotComponent) of a tag. */
	Spot,
	/** Where the automaton stood at the start. */
	Home,
	/** The local player, even in an idle routine. */
	Player
};

/** Walk somewhere. Machines (no AI controller) skip it. */
UCLASS(meta = (DisplayName = "Move To"))
class SERVICEAUTOMATA_API UServiceTask_MoveTo : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	EServiceMoveTarget Target = EServiceMoveTarget::Spot;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (Categories = "Service.Spot", EditCondition = "Target == EServiceMoveTarget::Spot"))
	FGameplayTag SpotTag;

	/** A random spot of the tag instead of the nearest (patrols). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (EditCondition = "Target == EServiceMoveTarget::Spot"))
	bool bRandomSpot = false;

	/** Only spots closer than this to the automaton (0 = any). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0", EditCondition = "Target == EServiceMoveTarget::Spot"))
	float SpotSearchRadius = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "10.0"))
	float AcceptRadius = 70.f;

	/** At the end, turn to the spot's forward axis (spots) or to the actor (requester, player). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bFaceAtEnd = true;

	/** Gives up (fails) after this many seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "1.0"))
	float TimeoutSeconds = 45.f;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual EServiceTaskStatus TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds) override;
	virtual void AbortTask_Implementation(UServiceAutomatonComponent* Automaton) override;
	virtual FString Describe() const override;

private:
	FVector Goal = FVector::ZeroVector;
	FVector FaceTarget = FVector::ZeroVector;
	TWeakObjectPtr<AActor> Followed;
	float Elapsed = 0.f;
	float RepathTimer = 0.f;
	int32 Retries = 0;

	bool ResolveGoal(UServiceAutomatonComponent* Automaton, AActor* Requester);
	EServiceTaskStatus Arrive(UServiceAutomatonComponent* Automaton) const;
};

/** Lead the requester to a spot, waiting for them when they fall behind (a guide). */
UCLASS(meta = (DisplayName = "Lead To"))
class SERVICEAUTOMATA_API UServiceTask_LeadTo : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (Categories = "Service.Spot"))
	FGameplayTag SpotTag;

	/** Stops and waits when the requester is farther than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "100.0"))
	float WaitDistance = 500.f;

	/** Walks again once the requester is closer than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "50.0"))
	float ResumeDistance = 280.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "10.0"))
	float AcceptRadius = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "10.0"))
	float TimeoutSeconds = 300.f;

	/** Said when it stops to wait ("This way, please."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> WaitLines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> ArrivalLines;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual EServiceTaskStatus TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds) override;
	virtual void AbortTask_Implementation(UServiceAutomatonComponent* Automaton) override;
	virtual FString Describe() const override;

private:
	FVector Goal = FVector::ZeroVector;
	bool bWaiting = false;
	float Elapsed = 0.f;
	float LineCooldown = 0.f;
};

/** Say a line (one of the list at random). */
UCLASS(meta = (DisplayName = "Say"))
class SERVICEAUTOMATA_API UServiceTask_Say : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> Lines;

	/** Wait for the line to end before the next step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bWaitUntilDone = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bFaceRequester = true;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual EServiceTaskStatus TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds) override;

private:
	float TimeLeft = 0.f;
};

/** Wait (preparing a drink, scrubbing, a pause), with an optional loop sound and animation. */
UCLASS(meta = (DisplayName = "Wait"))
class SERVICEAUTOMATA_API UServiceTask_Wait : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0"))
	float Seconds = 2.f;

	/** Adds 0..this at random. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0"))
	float RandomExtra = 0.f;

	/** Played on the automaton while it waits (stopped at the end). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TObjectPtr<USoundBase> Sound;

	/** Played on a character automaton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TObjectPtr<UAnimMontage> Montage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bFaceRequester = false;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual EServiceTaskStatus TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds) override;
	virtual void AbortTask_Implementation(UServiceAutomatonComponent* Automaton) override;

private:
	float TimeLeft = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Audio;

	void StopEffects(UServiceAutomatonComponent* Automaton);
};

/** A noise the AI hears (creatures come to look), with an optional sound. */
UCLASS(meta = (DisplayName = "Make Noise"))
class SERVICEAUTOMATA_API UServiceTask_MakeNoise : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0"))
	float Loudness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0"))
	float Range = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FName NoiseTag = TEXT("ServiceAutomaton");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TObjectPtr<USoundBase> Sound;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
};

/** Publishes an event on the bus (Sender = automaton, Instigator = requester): open a door, teach a code
 *  (Event.Knowledge.Learned with the knowledge in AdditionalTags), start a quest step... */
UCLASS(meta = (DisplayName = "Publish Event"))
class SERVICEAUTOMATA_API UServiceTask_PublishEvent : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FGameplayTag EventTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FGameplayTagContainer AdditionalTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	float Magnitude = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	FName Name;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual FString Describe() const override;
};

/** Starts or ends a malfunction (scripted scares: "the bartender goes mad when you take the key"). */
UCLASS(meta = (DisplayName = "Set Malfunction"))
class SERVICEAUTOMATA_API UServiceTask_SetMalfunction : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bMalfunction = true;

	/** < 0 = profile's duration, 0 = until rebooted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (EditCondition = "bMalfunction"))
	float Seconds = -1.f;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
};
