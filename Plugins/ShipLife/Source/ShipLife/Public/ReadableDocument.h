#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "ReadableDocument.generated.h"

class UAudioComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * A note, a log on a tablet, a recorder: what happened here, in the words of those who were
 * here. Reading it may teach something (KnowledgeTags, e.g. a door code AccessControl learns
 * through Event.Knowledge.Learned). An audio log plays its Voice at the object.
 *
 * The reader UI binds UShipLifeSubsystem::OnDocumentOpened; until one does, the text shows as
 * debug text.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Readable Document"))
class SHIPLIFE_API AReadableDocument : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	AReadableDocument();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Stable id. Empty = derived from the actor's path. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FName DocumentId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = "true"))
	FText Body;

	/** Who wrote / recorded it (shown under the title). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText Author;

	/** Audio log: played at the object when opened (again = stop). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	TObjectPtr<USoundBase> Voice;

	/** What reading it teaches (e.g. Knowledge.Code.Substation). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FGameplayTagContainer KnowledgeTags;

	UFUNCTION(BlueprintCallable, Category = "Document")
	void Open(AActor* Reader);

	UFUNCTION(BlueprintPure, Category = "Document")
	FName GetDocumentId() const;

	UFUNCTION(BlueprintPure, Category = "Document")
	bool HasBeenRead() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

protected:
	/** Blueprint hook (e.g. the tablet screen lights up). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Document")
	void OnOpened(AActor* Reader, bool bFirstTime);

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceAudio;
};
