#include "ShortcutActor.h"

#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "ShortcutComponent.h"
#include "ShortcutHandleComponent.h"
#include "Sound/SoundBase.h"

AShortcutActor::AShortcutActor()
{
	// Only ticks while it opens.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Shortcut = CreateDefaultSubobject<UShortcutComponent>(TEXT("Shortcut"));

	Handle = CreateDefaultSubobject<UShortcutHandleComponent>(TEXT("Handle"));
	Handle->SetupAttachment(Root);
}

void AShortcutActor::BeginPlay()
{
	Shortcut->OnOpened.AddDynamic(this, &AShortcutActor::HandleOpened);
	Shortcut->OnClosed.AddDynamic(this, &AShortcutActor::HandleClosed);
	Super::BeginPlay();
}

void AShortcutActor::HandleOpened(bool bFromSave)
{
	if (bFromSave)
	{
		SetActorTickEnabled(false);
		SetOpenAlpha(1.f);
	}
	else
	{
		if (OpenSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, OpenSound, Handle->GetComponentLocation());
		}
		SetActorTickEnabled(true);
	}
	BP_OnOpened(bFromSave);
}

void AShortcutActor::HandleClosed()
{
	SetActorTickEnabled(false);
	SetOpenAlpha(0.f);
}

void AShortcutActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetOpenAlpha(OpenAlpha + DeltaSeconds / FMath::Max(0.05f, OpenSeconds));
	if (OpenAlpha < 1.f)
	{
		return;
	}
	SetActorTickEnabled(false);
	if (EndSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, EndSound, GetActorLocation());
	}
	if (EndNoiseLoudness > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), EndNoiseLoudness, this, EndNoiseRange, TEXT("ShortcutOpened"));
	}
}

void AShortcutActor::SetOpenAlpha(float Alpha)
{
	OpenAlpha = FMath::Clamp(Alpha, 0.f, 1.f);
	ApplyOpenAlpha(OpenAlpha);
}
