#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RemoteAccessComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemoteAccessUsed, AActor*, Machine);

/**
 * Marks something a remote machine can use with its Use ability: a lever, a valve, a vent grille
 * opened from inside, a small terminal. On use it fires OnUsed and, with bInteractWithOwner, calls
 * the owner's interaction (IInteractionInterface on the actor or one of its components) with the
 * machine as interactor.
 */
UCLASS(ClassGroup = (RemoteOperation), meta = (BlueprintSpawnableComponent))
class REMOTEOPERATION_API URemoteAccessComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Text on the machine's screen. Empty: the owner's interaction name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Access")
	FText Label;

	/** Also triggers the owner's normal interaction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Access")
	bool bInteractWithOwner = true;

	/** Can be used. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Remote Access")
	bool bEnabled = true;

	UPROPERTY(BlueprintAssignable, Category = "Remote Access")
	FOnRemoteAccessUsed OnUsed;

	UFUNCTION(BlueprintCallable, Category = "Remote Access")
	void Use(AActor* Machine);

	UFUNCTION(BlueprintPure, Category = "Remote Access")
	FText GetLabel() const;
};
