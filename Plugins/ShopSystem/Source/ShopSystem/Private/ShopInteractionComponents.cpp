#include "ShopInteractionComponents.h"

#include "ShopKiosk.h"

namespace
{
	void SetupInteractionBox(UBoxComponent* Box)
	{
		// Only the interaction trace (visibility) sees it: nothing collides with it.
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Box->SetGenerateOverlapEvents(false);
		Box->SetCanEverAffectNavigation(false);
		Box->SetHiddenInGame(true);
	}
}

UShopSlotComponent::UShopSlotComponent()
{
	SetupInteractionBox(this);
}

void UShopSlotComponent::Interact_Implementation(AActor* Interactor)
{
	if (AShopKiosk* Kiosk = Cast<AShopKiosk>(GetOwner()))
	{
		Kiosk->HandleSlotUsed(OfferIndex, Interactor);
	}
}

FText UShopSlotComponent::GetInteractionDisplayName_Implementation() const
{
	const AShopKiosk* Kiosk = Cast<AShopKiosk>(GetOwner());
	return Kiosk ? Kiosk->GetSlotPrompt(OfferIndex) : FText::GetEmpty();
}

UShopHatchComponent::UShopHatchComponent()
{
	SetupInteractionBox(this);
	InitBoxExtent(FVector(15.f, 20.f, 12.f));
}

void UShopHatchComponent::Interact_Implementation(AActor* Interactor)
{
	if (AShopKiosk* Kiosk = Cast<AShopKiosk>(GetOwner()))
	{
		Kiosk->TakeFromHatch(Interactor);
	}
}

FText UShopHatchComponent::GetInteractionDisplayName_Implementation() const
{
	const AShopKiosk* Kiosk = Cast<AShopKiosk>(GetOwner());
	return Kiosk ? Kiosk->GetHatchPrompt() : FText::GetEmpty();
}
