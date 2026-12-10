#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "IntercomTypes.h"
#include "IntercomCallerProfile.generated.h"

/**
 * How someone answers on the intercom. Found by CallerId: every asset of this class is
 * discovered at start (no list to fill). Write the Personal answer as something the player can
 * learn elsewhere (a confidence over a meal, a letter): that is how an impostor is caught.
 * A question without an answer here gets the generic one (Where = the calling station's name).
 */
UCLASS(BlueprintType)
class INTERCOM_API UIntercomCallerProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FName CallerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FText CallerName;

	/** Said when picking up if the request brings no opening line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FIntercomLine DefaultOpening;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom", meta = (Categories = "Intercom.Question"))
	TMap<FGameplayTag, FIntercomLine> Answers;

	/** Answer to a question with no entry (and no generic one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Intercom")
	FIntercomLine Fallback;
};
