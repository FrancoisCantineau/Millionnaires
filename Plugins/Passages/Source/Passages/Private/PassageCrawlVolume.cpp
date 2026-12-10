#include "PassageCrawlVolume.h"

#include "Components/BoxComponent.h"
#include "PassageCrawlComponent.h"

APassageCrawlVolume::APassageCrawlVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->InitBoxExtent(FVector(200.f, 50.f, 45.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(255, 160, 40);
}

void APassageCrawlVolume::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (UPassageCrawlComponent* Crawl = OtherActor ? OtherActor->FindComponentByClass<UPassageCrawlComponent>() : nullptr)
	{
		Crawl->EnterVolume(this);
	}
}

void APassageCrawlVolume::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
	if (UPassageCrawlComponent* Crawl = OtherActor ? OtherActor->FindComponentByClass<UPassageCrawlComponent>() : nullptr)
	{
		Crawl->ExitVolume(this);
	}
}
