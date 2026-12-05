#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MillionnaireSaveManager.generated.h"

/**
 * LEGACY facade kept so BP_MapGenerator keeps working: everything is now saved by SaveFramework.
 * SaveAll / LoadAll save and load the whole game (actors with a SaveGuid + global saveables such as
 * WorldState, Quests, OrchestratorWorldState) in the "ShipSave_0" slot.
 * New code should call USaveFrameworkSubsystem::SaveGame / LoadGame directly.
 */
UCLASS()
class MILLIONNAIRES_API UMillionnaireSaveManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Slot used by SaveAll / LoadAll (BP_MapGenerator checks this slot with DoesSaveGameExist). */
	static const FString ShipSlotName;

	UFUNCTION(BlueprintCallable, Category = "Save")
	void SaveAll();

	UFUNCTION(BlueprintCallable, Category = "Save")
	void LoadAll();

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
