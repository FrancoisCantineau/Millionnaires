#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TraversalMovesShortcutsBridge.generated.h"

class UShortcutComponent;
class UShortcutSubsystem;

/** PROJECT GLUE: a Traversal Ladder Volume in the Linked Actors of a shortcut works once the shortcut is open. */
UCLASS()
class TRAVERSALMOVESSHORTCUTSBRIDGE_API UTraversalMovesShortcutsBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandlePlacedChanged(UShortcutComponent* Component);

	TWeakObjectPtr<UShortcutSubsystem> BoundShortcuts;
	FDelegateHandle ChangedHandle;
};
