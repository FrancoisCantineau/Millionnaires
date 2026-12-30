#pragma once

#include "CoreMinimal.h"
#include "PlayerHUDProvider.h"
#include "PlayerHUDItemsBridge.generated.h"

/** Says that what was picked up does not fit in the bag (Event.Item.NoRoom). */
UCLASS()
class PLAYERHUDITEMSBRIDGE_API UPlayerHUDItemsBridge : public UPlayerHUDProvider
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	FDelegateHandle NoRoomHandle;
};
