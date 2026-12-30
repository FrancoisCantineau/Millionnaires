#include "ItemActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "EngineUtils.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "ItemSystemModule.h"
#include "ItemSystemSettings.h"
#include "NativeGameplayTags.h"
#include "Text/GameTextSettings.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Item_NoRoom, "Event.Item.NoRoom");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Event_Item_Dropped, "Event.Item.Dropped");

namespace ItemActorPrivate
{
	constexpr float DropDistance = 90.f;
	constexpr float FloorReach = 400.f;
	/** The same item this close: one pile. */
	constexpr float PileDistance = 80.f;
	constexpr float GripRadius = 22.f;

	static AItemActor* Announce(AItemActor* Dropped, AActor& Holder)
	{
		if (UGameplayEventBus* Bus = Dropped ? UGameplayEventBus::Get(Dropped) : nullptr)
		{
			Bus->PublishEvent(TAG_Event_Item_Dropped, Dropped, &Holder);
		}
		return Dropped;
	}
}

AItemActor::AItemActor()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	RootComponent = MeshComponent;

	Grip = CreateDefaultSubobject<USphereComponent>(TEXT("Grip"));
	Grip->SetupAttachment(MeshComponent);
	Grip->SetUsingAbsoluteScale(true); // the mesh may be scaled down
	Grip->SetSphereRadius(ItemActorPrivate::GripRadius);
	Grip->SetCollisionObjectType(ECC_WorldDynamic);
	Grip->SetCollisionResponseToAllChannels(ECR_Ignore);
	Grip->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Grip->SetCollisionEnabled(ECollisionEnabled::NoCollision); // SetupMesh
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

AItemActor* AItemActor::DropInFrontOf(AActor* Holder, UItemDefinition* InItem, int32 Amount)
{
	using namespace ItemActorPrivate;
	UWorld* World = Holder ? Holder->GetWorld() : nullptr;
	if (!World || !InItem || Amount <= 0)
	{
		return nullptr;
	}
	FVector Eyes;
	FRotator View;
	Holder->GetActorEyesViewPoint(Eyes, View);
	const FVector Forward = FRotator(0.f, View.Yaw, 0.f).Vector();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ItemDrop), false, Holder);
	for (TActorIterator<AItemActor> It(World); It; ++It)
	{
		Params.AddIgnoredActor(*It); // on the floor, not on another item
	}
	const FVector Start = Holder->GetActorLocation();
	FVector Spot = Start + Forward * DropDistance;
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, Spot, ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint - Forward * 25.f; // this side of the wall
	}
	if (World->LineTraceSingleByChannel(Hit, Spot, Spot - FVector(0.f, 0.f, FloorReach), ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint;
	}

	for (TActorIterator<AItemActor> It(World); It; ++It)
	{
		AItemActor* Pile = *It;
		if (IsValid(Pile) && Pile->Item == InItem && FVector::Dist(Pile->GetActorLocation(), Spot) < PileDistance)
		{
			Pile->StackAmount += Amount;
			return Announce(Pile, *Holder);
		}
	}
	// Turned any way: several things put down at the same place can be told apart.
	const float Angle = FMath::FRandRange(0.f, 360.f);
	const FVector Aside = FRotator(0.f, Angle, 0.f).Vector() * 15.f;
	const FTransform Transform(FRotator(0.f, Angle, 0.f), Spot + Aside);
	AItemActor* Dropped = World->SpawnActorDeferred<AItemActor>(AItemActor::StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Dropped)
	{
		Dropped->Item = InItem;
		Dropped->StackAmount = Amount;
		Dropped->FinishSpawning(Transform);
	}
	return Announce(Dropped, *Holder);
}

FText AItemActor::GetInteractionDisplayName_Implementation() const
{
	if (!Item)
	{
		return GameText::Get(TEXT("Item.Unknown"), NSLOCTEXT("ItemSystem", "UnknownItem", "Unknown Item"));
	}
	return StackAmount > 1
		? FText::Format(GameText::Get(TEXT("Item.Pile"), NSLOCTEXT("ItemSystem", "Pile", "{0} x{1}")), Item->DisplayName, FText::AsNumber(StackAmount))
		: Item->DisplayName;
}

void AItemActor::Interact_Implementation(AActor* InteractingActor)
{
	if (!InteractingActor || !Item)
	{
		UE_LOG(LogItemSystem, Warning, TEXT("%s: pickup without interactor or without Item."), *GetName());
		return;
	}

	const int32 Added = UInventoryFunctionLibrary::AddItemToActor(InteractingActor, Item, StackAmount);
	if (Added < StackAmount)
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			Bus->PublishEvent(TAG_Event_Item_NoRoom, this, InteractingActor);
		}
	}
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
	if (!Item || !MeshComponent)
	{
		return;
	}

	if (UStaticMesh* Mesh = Item->WorldMesh.LoadSynchronous())
	{
		MeshComponent->SetStaticMesh(Mesh);
	}
	else if (!MeshComponent->GetStaticMesh())
	{
		const UItemSystemSettings* Settings = GetDefault<UItemSystemSettings>();
		if (UStaticMesh* Default = Settings->DefaultMesh.LoadSynchronous())
		{
			MeshComponent->SetStaticMesh(Default);
			MeshComponent->SetRelativeScale3D(FVector(Settings->DefaultMeshScale));
		}
		Grip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}
