#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ServiceTask.generated.h"

class AActor;
class UServiceAutomatonComponent;

UENUM(BlueprintType)
enum class EServiceTaskStatus : uint8
{
	Running,
	Succeeded,
	Failed
};

/**
 * One step of what a service automaton does (a request, an idle routine, a malfunction).
 * Instanced in the profile; each run works on its own copy, so a task may keep state in its
 * members. Subclass in C++ or Blueprint (override Start Task / Tick Task / Abort Task) for new
 * kinds of steps; bridge plugins add their own (e.g. take from a zone's stocks).
 *
 * Steps run one after the other. A failed step ends the whole job, unless bContinueOnFailure.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class SERVICEAUTOMATA_API UServiceTask : public UObject
{
	GENERATED_BODY()

public:
	/** A failure of this step does not stop the job (e.g. an optional line). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bContinueOnFailure = false;

	/** Called once. Return Running to be ticked, or the result at once. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Service Task")
	EServiceTaskStatus StartTask(UServiceAutomatonComponent* Automaton, AActor* Requester);
	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester);

	/** Called every frame while Running. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Service Task")
	EServiceTaskStatus TickTask(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds);
	virtual EServiceTaskStatus TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds);

	/** The job was interrupted (power cut, new request): stop sounds, release what you hold. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Service Task")
	void AbortTask(UServiceAutomatonComponent* Automaton);
	virtual void AbortTask_Implementation(UServiceAutomatonComponent* Automaton) {}

	/** Short text for logs and service.list. */
	virtual FString Describe() const;

	//~ UObject (lets Blueprint tasks call world functions)
	virtual UWorld* GetWorld() const override;
};
