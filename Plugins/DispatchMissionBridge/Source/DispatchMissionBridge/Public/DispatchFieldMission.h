#pragma once

#include "CoreMinimal.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "NativeGameplayTags.h"
#include "DispatchFieldMission.generated.h"

class UDispatchMissionDefinition;

namespace DispatchMissionTags
{
	DISPATCHMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mission_Field);
	DISPATCHMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Objective_Field_Reach);
	DISPATCHMISSIONBRIDGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Objective_Field_Bring);
}

/** What a field mission is made of: enough to build it again after a load. */
USTRUCT()
struct DISPATCHMISSIONBRIDGE_API FDispatchFieldOrder
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FGuid Id;

	UPROPERTY(SaveGame)
	TSoftObjectPtr<UDispatchMissionDefinition> Source;

	UPROPERTY(SaveGame)
	FDispatchMissionTarget Target;

	/** Units to put in the stores. 0 = just get there (scouting). */
	UPROPERTY(SaveGame)
	float Wanted = 0.f;

	UPROPERTY(SaveGame)
	float Deposited = 0.f;
};

/** The field mission of a save, with how far it was. */
USTRUCT()
struct DISPATCHMISSIONBRIDGE_API FDispatchFieldSaveData
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FDispatchFieldOrder Order;

	UPROPERTY(SaveGame)
	EMissionRunState State = EMissionRunState::None;

	UPROPERTY(SaveGame)
	bool bLeftStartArea = false;

	UPROPERTY(SaveGame)
	FMissionProgressSaveData Progress;
};

/** A Dispatch offer the player does in person: a mission made while playing, not an asset. */
UCLASS()
class DISPATCHMISSIONBRIDGE_API UDispatchFieldMission : public UMissionDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	FDispatchFieldOrder Order;

	/** Writes the title, the briefing and the objectives from Order. */
	void Build();
};
