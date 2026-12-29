#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StoryShipLifeBridge.generated.h"

class AReadableDocument;
class UShipLifeSubsystem;

/** PROJECT GLUE: any Readable Document opens on the page of the story reader. Used again, it is put down. */
UCLASS()
class STORYSHIPLIFEBRIDGE_API UStoryShipLifeBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleDocumentOpened(AReadableDocument* Document);

	TWeakObjectPtr<UShipLifeSubsystem> BoundShipLife;
};
