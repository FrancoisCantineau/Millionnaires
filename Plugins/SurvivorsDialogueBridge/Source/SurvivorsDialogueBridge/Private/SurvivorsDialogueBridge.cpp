#include "SurvivorsDialogueBridge.h"

#include "Comms/CommsSubtitleSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "SurvivorsSubsystem.h"
#include "Sound/SoundBase.h"

namespace SurvivorsDialogueBridgePrivate
{
	/** Further than this nobody could make out the words. */
	constexpr float HearingDistance = 1800.f;

	static USurvivorsSubsystem* GetSource(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<USurvivorsSubsystem>() : nullptr;
	}
}

bool USurvivorsDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USurvivorsDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (USurvivorsSubsystem* Source = SurvivorsDialogueBridgePrivate::GetSource(&InWorld))
	{
		Source->OnAnyLineSpoken.AddUObject(this, &USurvivorsDialogueBridge::HandleLine);
	}
}

void USurvivorsDialogueBridge::Deinitialize()
{
	if (USurvivorsSubsystem* Source = SurvivorsDialogueBridgePrivate::GetSource(GetWorld()))
	{
		Source->OnAnyLineSpoken.RemoveAll(this);
	}
	Super::Deinitialize();
}

void USurvivorsDialogueBridge::HandleLine(const FText& Speaker, const FText& Text, USoundBase* Voice, const AActor* Where)
{
	UCommsSubtitleSubsystem* Subtitles = UCommsSubtitleSubsystem::Get(this);
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!Subtitles || !Player)
	{
		return;
	}
	if (Where && FVector::DistSquared(Where->GetActorLocation(), Player->GetActorLocation()) > FMath::Square(SurvivorsDialogueBridgePrivate::HearingDistance))
	{
		return;
	}
	// The same colour for honest ones and for liars.
	const float Length = Voice ? Voice->GetDuration() : 0.f;
	// Looping sounds report a huge length: let the subtitles estimate from the text.
	Subtitles->ShowLine(Speaker, FLinearColor(0.95f, 0.85f, 0.6f), Text, Length < 600.f ? Length : 0.f);
}
