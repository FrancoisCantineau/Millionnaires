#pragma once

#include "CoreMinimal.h"
#include "IntercomTypes.h"
#include "OnboardingAction.h"
#include "OnboardingAction_IntercomCall.generated.h"

/**
 * Someone calls the control room on the intercom: the consoles ring, the player answers (or not).
 * The call comes from the station named OriginStationName, else the one nearest OriginAnchor,
 * else the one nearest the player. Answers to the console's questions come from the caller's
 * profile (UIntercomCallerProfile with the same CallerId) merged with Answers.
 */
UCLASS(meta = (DisplayName = "Intercom Call"))
class ONBOARDINGINTERCOMBRIDGE_API UOnboardingAction_IntercomCall : public UOnboardingAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Call")
	FName CallerId;

	/** Empty = the caller profile's name. */
	UPROPERTY(EditAnywhere, Category = "Call")
	FText CallerName;

	/** First thing said once the player picks up. */
	UPROPERTY(EditAnywhere, Category = "Call")
	FIntercomLine Opening;

	UPROPERTY(EditAnywhere, Category = "Call", meta = (Categories = "Intercom.Question"))
	TMap<FGameplayTag, FIntercomLine> Answers;

	/** Station Name of the box it comes from (as written on the station). */
	UPROPERTY(EditAnywhere, Category = "Call")
	FString OriginStationName;

	/** Else: the box nearest this anchor. */
	UPROPERTY(EditAnywhere, Category = "Call", meta = (Categories = "Onboarding.Anchor"))
	FGameplayTag OriginAnchor;

	/** Rings before it is missed (0 = intercom settings). A tutorial call may ring longer. */
	UPROPERTY(EditAnywhere, Category = "Call", meta = (ClampMin = "0"))
	int32 Attempts = 0;

	/** No new call if this caller is already on the line or ringing. */
	UPROPERTY(EditAnywhere, Category = "Call")
	bool bSkipIfLive = true;

	/** No working console or box in this level: this is said on the radio instead... */
	UPROPERTY(EditAnywhere, Category = "No Call")
	FOnboardingLine RadioLine;

	/** ... and this cue is published (Event.Onboarding.Cue, Name), for the beat that waits for the end of the call. */
	UPROPERTY(EditAnywhere, Category = "No Call")
	FName NoCallCue;

	virtual void Execute_Implementation(const FOnboardingContext& Context) const override;

private:
	void GiveUp(const FOnboardingContext& Context) const;
};
