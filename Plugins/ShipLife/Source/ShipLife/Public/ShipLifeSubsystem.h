#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ISaveable.h"
#include "ShipLifeSubsystem.generated.h"

class AReadableDocument;

USTRUCT()
struct SHIPLIFE_API FShipLifeSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, int32> Occurrences;

	UPROPERTY()
	TArray<FName> DocumentsRead;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDocumentOpened, AReadableDocument*, Document);

/** What the living ship remembers across reloads (global record "ShipLife"), and the document UI hook. */
UCLASS()
class SHIPLIFE_API UShipLifeSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Ship Life")
	int32 GetOccurrences(FName EventId) const;

	void AddOccurrence(FName EventId) { ++Data.Occurrences.FindOrAdd(EventId); }

	UFUNCTION(BlueprintPure, Category = "Ship Life")
	bool HasRead(FName DocumentId) const { return Data.DocumentsRead.Contains(DocumentId); }

	void MarkRead(FName DocumentId) { if (!DocumentId.IsNone()) { Data.DocumentsRead.AddUnique(DocumentId); } }

	/** New run: events can play again (documents stay read unless bAlsoDocuments). */
	UFUNCTION(BlueprintCallable, Category = "Ship Life")
	void ResetRun(bool bAlsoDocuments = false);

	/** Bind the document reader widget here (shows Title / Body, plays nothing: the document does). */
	UPROPERTY(BlueprintAssignable, Category = "Ship Life")
	FOnDocumentOpened OnDocumentOpened;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

private:
	FShipLifeSaveData Data;
};
