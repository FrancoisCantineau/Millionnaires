#include "ItemActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "ItemSystemModule.h"
#include "Text/GameTextSettings.h"

AItemActor::AItemActor()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	RootComponent = MeshComponent;
}

void AItemActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SetupMesh();
}

void AItemActor::InitializeItem(UItemDefinition* InItem, int32 InStackAmount)
{
	Item = InItem;
	StackAmount = FMath::Max(1, InStackAmount);
	SetupMesh();
}

FText AItemActor::GetInteractionDisplayName_Implementation() const
{
	return Item ? Item->DisplayName : GameText::Get(TEXT("Item.Unknown"), NSLOCTEXT("ItemSystem", "UnknownItem", "Unknown Item"));
}

void AItemActor::Interact_Implementation(AActor* InteractingActor)
{
	if (!InteractingActor || !Item)
	{
		UE_LOG(LogItemSystem, Warning, TEXT("%s: pickup without interactor or without Item."), *GetName());
		return;
	}

	const int32 Added = UInventoryFunctionLibrary::AddItemToActor(InteractingActor, Item, StackAmount);
	if (Added <= 0)
	{
		UE_LOG(LogItemSystem, Verbose, TEXT("%s: no room for %s."), *GetName(), *Item->GetName());
		return;
	}

	StackAmount -= Added;
	OnPickedUp.Broadcast(this, InteractingActor);

	if (StackAmount <= 0)
	{
		Destroy();
	}
}

void AItemActor::SetupMesh()
{
	if (!Item || Item->WorldMesh.IsNull() || !MeshComponent)
	{
		return;
	}

	if (UStaticMesh* Mesh = Item->WorldMesh.LoadSynchronous())
	{
		MeshComponent->SetStaticMesh(Mesh);
	}
}
