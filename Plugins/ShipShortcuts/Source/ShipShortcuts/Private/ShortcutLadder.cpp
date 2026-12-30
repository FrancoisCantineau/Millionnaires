#include "ShortcutLadder.h"

#include "Components/StaticMeshComponent.h"
#include "ShortcutComponent.h"
#include "ShortcutHandleComponent.h"

AShortcutLadder::AShortcutLadder()
{
	Ladder = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ladder"));
	Ladder->SetupAttachment(Root);
	Ladder->SetMobility(EComponentMobility::Movable);

	LowerHandle = CreateDefaultSubobject<UShortcutHandleComponent>(TEXT("LowerHandle"));
	LowerHandle->SetupAttachment(Root);
	LowerHandle->SetRelativeLocation(FVector(0.f, 0.f, -90.f));

	Handle->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	Handle->WorkSeconds = 0.8f;
	Shortcut->OpensFrom = EShortcutSide::Above;
	OpenSeconds = 0.7f;
	EndNoiseLoudness = 1.2f;
}

void AShortcutLadder::BeginPlay()
{
	RaisedLocation = Ladder->GetRelativeLocation();
	Super::BeginPlay();
}

void AShortcutLadder::ApplyOpenAlpha(float Alpha)
{
	// It falls: faster and faster.
	Ladder->SetRelativeLocation(RaisedLocation + DropOffset * FMath::Square(Alpha));
}
