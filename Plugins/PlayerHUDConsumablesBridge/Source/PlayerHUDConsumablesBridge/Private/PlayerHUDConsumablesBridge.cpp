#include "PlayerHUDConsumablesBridge.h"

#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "NativeGameplayTags.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDConsumablesBridge"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_HUDConsumables_Used, "Event.Consumable.Used");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_HUDConsumables_Refused, "Event.Consumable.Refused");
static const FName QuickUseNotice(TEXT("QuickUse"));

void UPlayerHUDConsumablesBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		RefusedHandle = Bus->SubscribeNative(TAG_HUDConsumables_Refused, this, [this](const FEventContext& Context) { HandleRefused(Context); });
		UsedHandle = Bus->SubscribeNative(TAG_HUDConsumables_Used, this, [this](const FEventContext& Context)
		{
			if (UPlayerHUDSubsystem* HUD = GetHUD())
			{
				HUD->HideNotice(QuickUseNotice);
			}
		});
	}
}

void UPlayerHUDConsumablesBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->Unsubscribe(TAG_HUDConsumables_Refused, RefusedHandle);
		Bus->Unsubscribe(TAG_HUDConsumables_Used, UsedHandle);
	}
	Super::Deinitialize();
}

void UPlayerHUDConsumablesBridge::HandleRefused(const FEventContext& Context)
{
	UPlayerHUDSubsystem* HUD = GetHUD();
	const APawn* User = Cast<APawn>(Context.Sender.Get());
	if (!HUD || !User || !User->IsLocallyControlled())
	{
		return;
	}
	FHUDNotice Notice;
	Notice.Id = QuickUseNotice;
	const FString Name = Context.AdditionalTags.First().ToString();
	if (Context.Name != TEXT("NoItem"))
	{
		Notice.Text = GameText::Get(TEXT("HUD.QuickUse.NotNeeded"), LOCTEXT("NotNeeded", "No need for that now"));
	}
	else if (Name.EndsWith(TEXT(".Health")))
	{
		Notice.Text = GameText::Get(TEXT("HUD.QuickUse.NoHealth"), LOCTEXT("NoHealth", "Nothing to treat a wound with"));
	}
	else if (Name.EndsWith(TEXT(".Food")))
	{
		Notice.Text = GameText::Get(TEXT("HUD.QuickUse.NoFood"), LOCTEXT("NoFood", "Nothing to eat"));
	}
	else
	{
		Notice.Text = GameText::Get(TEXT("HUD.QuickUse.NoBattery"), LOCTEXT("NoBattery", "No spare battery"));
	}
	HUD->ShowNotice(Notice, 2.5f);
}

#undef LOCTEXT_NAMESPACE
