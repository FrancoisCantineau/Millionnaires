#include "OnboardingVolume.h"

#include "Components/BoxComponent.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "OnboardingTags.h"

AOnboardingVolume::AOnboardingVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetGenerateOverlapEvents(true);
	Box->ShapeColor = FColor(90, 200, 255);
	SetRootComponent(Box);
}

void AOnboardingVolume::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AOnboardingVolume::HandleBeginOverlap);
	Box->OnComponentEndOverlap.AddDynamic(this, &AOnboardingVolume::HandleEndOverlap);
}

bool AOnboardingVolume::IsLocalPlayer(const AActor* Actor) const
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsPlayerControlled() && Pawn->IsLocallyControlled();
}

void AOnboardingVolume::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsLocalPlayer(OtherActor) || (bOnce && bEnteredOnce))
	{
		return;
	}
	bEnteredOnce = true;
	Publish(true, OtherActor);
}

void AOnboardingVolume::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (IsLocalPlayer(OtherActor))
	{
		Publish(false, OtherActor);
	}
}

void AOnboardingVolume::Publish(bool bEntered, AActor* Player)
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		FGameplayTagContainer AreaTags;
		if (AreaTag.IsValid())
		{
			AreaTags.AddTag(AreaTag);
		}
		Bus->PublishEventWithDetails(bEntered ? OnboardingTags::Event_Onboarding_Area_Entered : OnboardingTags::Event_Onboarding_Area_Left,
			this, AreaTags, 0.f, AreaTag.GetTagName(), Player);
	}
}
