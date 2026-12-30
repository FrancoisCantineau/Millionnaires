#include "ShortcutDoor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ShortcutHandleComponent.h"

AShortcutDoor::AShortcutDoor()
{
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Root);

	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Root);
	Leaf->SetMobility(EComponentMobility::Movable);

	Bar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bar"));
	Bar->SetupAttachment(Root);
	Bar->SetMobility(EComponentMobility::Movable);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->InitBoxExtent(FVector(10.f, 60.f, 110.f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	// Sticks out on both sides: the wrong one says why it does not open.
	Handle->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
}

void AShortcutDoor::BeginPlay()
{
	LeafShut = Leaf->GetRelativeTransform();
	BarShut = Bar->GetRelativeTransform();
	if (!bUseBlocker)
	{
		Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Super::BeginPlay();
}

void AShortcutDoor::ApplyOpenAlpha(float Alpha)
{
	// The bar for the first quarter, then the leaf.
	const float BarAlpha = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Alpha / 0.25f, 0.f, 1.f), 2.f);
	const float LeafAlpha = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp((Alpha - 0.25f) / 0.75f, 0.f, 1.f), 2.f);
	Bar->SetRelativeLocationAndRotation(BarShut.GetLocation() + BarOffset * BarAlpha,
		BarShut.GetRotation() * FQuat::Slerp(FQuat::Identity, BarRotation.Quaternion(), BarAlpha));
	Leaf->SetRelativeLocationAndRotation(LeafShut.GetLocation() + LeafOffset * LeafAlpha,
		LeafShut.GetRotation() * FQuat::Slerp(FQuat::Identity, LeafRotation.Quaternion(), LeafAlpha));
	if (bUseBlocker)
	{
		Blocker->SetCollisionEnabled(LeafAlpha > 0.f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}
