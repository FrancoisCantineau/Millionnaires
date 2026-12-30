#include "PlayerHUDItemsBridge.h"

#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "NativeGameplayTags.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDItemsBridge"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_HUDItems_NoRoom, "Event.Item.NoRoom");

void UPlayerHUDItemsBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		NoRoomHandle = Bus->SubscribeNative(TAG_HUDItems_NoRoom, this, [this](const FEventContext& Context)
		{
			UPlayerHUDSubsystem* HUD = GetHUD();
			const APawn* Picker = Cast<APawn>(Context.Instigator.Get());
			if (HUD && Picker && Picker->IsLocallyControlled())
			{
				FHUDNotice Notice;
				Notice.Id = TEXT("BagFull");
				Notice.Text = GameText::Get(TEXT("HUD.Item.NoRoom"), LOCTEXT("NoRoom", "No room left in the bag"));
				HUD->ShowNotice(Notice, 2.5f);
			}
		});
	}
}

void UPlayerHUDItemsBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->Unsubscribe(TAG_HUDItems_NoRoom, NoRoomHandle);
	}
	Super::Deinitialize();
}

#undef LOCTEXT_NAMESPACE
