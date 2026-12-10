#include "ServiceSpot.h"

#include "Components/ArrowComponent.h"
#include "ServiceSubsystem.h"

void UServiceSpotComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UServiceSubsystem* Service = UServiceSubsystem::Get(this))
	{
		Service->RegisterSpot(this);
	}
}

void UServiceSpotComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UServiceSubsystem* Service = UServiceSubsystem::Get(this))
	{
		Service->UnregisterSpot(this);
	}
	Super::EndPlay(EndPlayReason);
}

AServiceSpot::AServiceSpot()
{
	PrimaryActorTick.bCanEverTick = false;
	Spot = CreateDefaultSubobject<UServiceSpotComponent>(TEXT("Spot"));
	RootComponent = Spot;

#if WITH_EDITORONLY_DATA
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(Spot);
		Arrow->ArrowColor = FColor(80, 200, 255);
		Arrow->ArrowSize = 0.6f;
	}
#endif
}
