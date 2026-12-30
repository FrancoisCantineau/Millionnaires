#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDConsumablesBridge.generated.h"

struct FEventContext;

/** Says why the key to heal, eat or change the battery did nothing (Event.Consumable.Refused). */
UCLASS()
class PLAYERHUDCONSUMABLESBRIDGE_API UPlayerHUDConsumablesBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void HandleRefused(const FEventContext& Context);

	FDelegateHandle UsedHandle;
	FDelegateHandle RefusedHandle;
};
