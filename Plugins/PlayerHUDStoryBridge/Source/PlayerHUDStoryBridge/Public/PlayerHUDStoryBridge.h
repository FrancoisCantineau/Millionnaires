#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PlayerHUDStoryBridge.generated.h"

class UStorySubsystem;

/** PROJECT GLUE: a line on the HUD when a fragment joins the file, and when a question can be answered. */
UCLASS()
class PLAYERHUDSTORYBRIDGE_API UPlayerHUDStoryBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleFragmentFound(FName FragmentId);

	TWeakObjectPtr<UStorySubsystem> BoundStory;
};
