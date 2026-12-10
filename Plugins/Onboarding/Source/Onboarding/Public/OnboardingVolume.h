#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "OnboardingVolume.generated.h"

class UBoxComponent;

/**
 * A box that tells the bus when the player walks in or out (Event.Onboarding.Area.Entered / Left,
 * AdditionalTags = AreaTag). Lessons use it as a moment ("in front of the first locker") or as a
 * proof ("came out of the duct").
 */
UCLASS()
class ONBOARDING_API AOnboardingVolume : public AActor
{
	GENERATED_BODY()

public:
	AOnboardingVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Onboarding")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding", meta = (Categories = "Onboarding.Area"))
	FGameplayTag AreaTag;

	/** Only the first entry is published. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Onboarding")
	bool bOnce = false;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	bool IsLocalPlayer(const AActor* Actor) const;
	void Publish(bool bEntered, AActor* Player);

	bool bEnteredOnce = false;
};
