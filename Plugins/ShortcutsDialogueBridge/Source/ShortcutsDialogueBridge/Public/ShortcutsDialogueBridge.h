#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ShortcutsDialogueBridge.generated.h"

class UShortcutSubsystem;

/** PROJECT GLUE: says the Opened Line of a shortcut on the radio (UCommsSubsystem) when it opens. */
UCLASS()
class SHORTCUTSDIALOGUEBRIDGE_API UShortcutsDialogueBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleShortcutUnlocked(FGameplayTag ShortcutTag);

	TWeakObjectPtr<UShortcutSubsystem> BoundShortcuts;
};
