#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BodyCarrierComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCarryChanged, AActor*, Body);

/**
 * Carries a downed crew member's body (UCrewMemberComponent down) on the shoulder. While carrying,
 * the owner walks slower (CarrySpeedMultiplier on the character movement) and cannot carry another.
 * Dropping the body close to an infirmary bed (ARecoveryPoint accepting bodies) saves the crew member.
 * No animation yet: the body is hidden while carried; Blueprints can show a carried mesh on OnPickedUp.
 */
UCLASS(ClassGroup = (Player), meta = (BlueprintSpawnableComponent, DisplayName = "Body Carrier"))
class PLAYERRECOVERY_API UBodyCarrierComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBodyCarrierComponent();

	/** Picks up Body if it is a downed crew member within MaxPickUpDistance. */
	UFUNCTION(BlueprintCallable, Category = "Carry")
	bool PickUpBody(AActor* Body);

	/** Puts the body down in front of the owner. Returns true if it saved the crew member. */
	UFUNCTION(BlueprintCallable, Category = "Carry")
	bool DropBody();

	/** Closest downed body within MaxPickUpDistance, or null (for prompts). */
	UFUNCTION(BlueprintPure, Category = "Carry")
	AActor* FindBodyInReach() const;

	UFUNCTION(BlueprintPure, Category = "Carry")
	bool IsCarrying() const { return CarriedBody.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "Carry")
	AActor* GetCarriedBody() const { return CarriedBody.Get(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carry", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxPickUpDistance = 250.f;

	/** Walk speed multiplier while carrying (applied to the character movement max walk speed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carry", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float CarrySpeedMultiplier = 0.55f;

	UPROPERTY(BlueprintAssignable, Category = "Carry")
	FOnCarryChanged OnPickedUp;

	UPROPERTY(BlueprintAssignable, Category = "Carry")
	FOnCarryChanged OnDropped;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplySpeed(bool bCarrying);

	TWeakObjectPtr<AActor> CarriedBody;
	float SavedMaxWalkSpeed = -1.f;
};
