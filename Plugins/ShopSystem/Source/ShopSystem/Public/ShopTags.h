#pragma once

#include "NativeGameplayTags.h"

/**
 * ShopSystem tags.
 *  Currency.Credits          the ship's credits (default currency)
 *  Item.Valuable             items a kiosk buys back (jewels, watches, art: the millionaires' things)
 *  Event.Shop.Purchased      Sender = kiosk, Instigator = buyer, Payload = item
 *  Event.Shop.Sold           Sender = kiosk, Instigator = seller
 */
namespace ShopTags
{
	SHOPSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Currency_Credits);
	SHOPSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Valuable);
	SHOPSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shop_Purchased);
	SHOPSYSTEM_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Shop_Sold);
}
