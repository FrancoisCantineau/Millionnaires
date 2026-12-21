#include "GrowthObstruction.h"

#include "GrowthStageComponent.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"

AGrowthObstruction::AGrowthObstruction()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	GrowthMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrowthMesh"));
	GrowthMesh->SetupAttachment(Root);
	GrowthMesh->ComponentTags.Add(TEXT("Growth"));
	GrowthMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->ComponentTags.Add(TEXT("Growth"));
	Blocker->SetBoxExtent(FVector(20.f, 100.f, 110.f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	Blocker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Blocker->SetHiddenInGame(true);

	Growth = CreateDefaultSubobject<UGrowthStageComponent>(TEXT("Growth"));
	Growth->AppearStage = EGrowthStage::Creeping;
	Growth->FullStage = EGrowthStage::Overgrown;
	Growth->CollisionFrom = 0.6f;
	Growth->bDamageable = true;
	Growth->bCanRegrow = true;
}
