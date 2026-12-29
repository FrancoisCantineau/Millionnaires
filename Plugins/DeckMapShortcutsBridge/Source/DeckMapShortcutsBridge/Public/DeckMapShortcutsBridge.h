#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DeckMapShortcutsBridge.generated.h"

class UShortcutSubsystem;

/**
 * PROJECT GLUE between ShipShortcuts and DeckMap, through the Map Links of the shortcut network:
 * - shut, or something in the way: the route avoids the link;
 * - open: the route takes it both ways, even if the plan says it opens from one side;
 * - spotted but shut: a marker with its name and how to open it.
 */
UCLASS()
class DECKMAPSHORTCUTSBRIDGE_API UDeckMapShortcutsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void Refresh();

	TWeakObjectPtr<UShortcutSubsystem> BoundShortcuts;
};
