#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "UObject/SoftObjectPtr.h"
#include "CrewRelaySaveTypes.generated.h"

class APawn;

/** The body of a downed crew member, waiting in a level. */
USTRUCT(BlueprintType)
struct PLAYERRECOVERY_API FCrewBodySaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	FName CrewId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	FText DisplayName;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	TSoftClassPtr<APawn> PawnClass;

	/** Where the body lies (its carrier's place if it was being carried). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	FTransform Transform = FTransform::Identity;

	/** Level the body lies in (name without path). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	FName Level;
};

/** Who the player controls and who lies where. */
USTRUCT(BlueprintType)
struct PLAYERRECOVERY_API FCrewRelaySaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	FName ControlledCrewId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	FText ControlledName;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Crew")
	TArray<FCrewBodySaveData> Bodies;
};
