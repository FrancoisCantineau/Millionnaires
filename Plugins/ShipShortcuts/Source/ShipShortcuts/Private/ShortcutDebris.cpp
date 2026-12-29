#include "ShortcutDebris.h"

#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ShortcutComponent.h"
#include "ShortcutHandleComponent.h"
#include "Sound/SoundBase.h"

AShortcutDebris::AShortcutDebris()
{
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->InitBoxExtent(FVector(40.f, 45.f, 45.f));
	Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	// Larger than the blocker: the pieces themselves must not hide it from the interaction trace.
	Handle->InitBoxExtent(FVector(60.f, 50.f, 50.f));
	Handle->WorkSeconds = 3.f;
	Handle->NoiseLoudness = 0.7f;
	Shortcut->OpensFrom = EShortcutSide::Any;
	OpenSeconds = 0.1f;
	EndNoiseLoudness = 0.f;
}

void AShortcutDebris::BeginPlay()
{
	Shortcut->Steps = FMath::Max(1, Pieces.Num());
	Shortcut->OnStep.AddDynamic(this, &AShortcutDebris::HandleStep);
	Super::BeginPlay();
}

void AShortcutDebris::HandleStep(int32 StepsDone, bool bFromSave)
{
	ShowPieces(StepsDone);
	if (!bFromSave && PieceSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PieceSound, Handle->GetComponentLocation());
	}
}

void AShortcutDebris::HandleOpened(bool bFromSave)
{
	ShowPieces(Pieces.Num());
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Super::HandleOpened(bFromSave);
}

void AShortcutDebris::HandleClosed()
{
	ShowPieces(0);
	Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Super::HandleClosed();
}

void AShortcutDebris::ShowPieces(int32 Cleared)
{
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		if (AActor* Piece = Pieces[Index])
		{
			Piece->SetActorHiddenInGame(Index < Cleared);
			Piece->SetActorEnableCollision(Index >= Cleared);
		}
	}
}
