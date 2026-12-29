#include "CrewRescueDialogueBridge.h"

#include "Comms/CommsSubtitleSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "CrewRescueSubsystem.h"
#include "Sound/SoundBase.h"

namespace CrewRescueDialogueBridgePrivate
{
	/** Further than this nobody could make out the words. */
	constexpr float HearingDistance = 1800.f;

	static UCrewRescueSubsystem* GetSource(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UCrewRescueSubsystem>() : nullptr;
	}
}

bool UCrewRescueDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewRescueDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRescueSubsystem* Source = CrewRescueDialogueBridgePrivate::GetSource(&InWorld))
	{
		Source->OnAnyLineSpoken.AddUObject(this, &UCrewRescueDialogueBridge::HandleLine);
	}
}

void UCrewRescueDialogueBridge::Deinitialize()
{
	if (UCrewRescueSubsystem* Source = CrewRescueDialogueBridgePrivate::GetSource(GetWorld()))
	{
		Source->OnAnyLineSpoken.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UCrewRescueDialogueBridge::HandleLine(const FText& Speaker, const FText& Text, USoundBase* Voice, const AActor* Where)
{
	UCommsSubtitleSubsystem* Subtitles = UCommsSubtitleSubsystem::Get(this);
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!Subtitles || !Player)
	{
		return;
	}
	if (Where && FVector::DistSquared(Where->GetActorLocation(), Player->GetActorLocation()) > FMath::Square(CrewRescueDialogueBridgePrivate::HearingDistance))
	{
		return;
	}
	// The blue of the crew.
	const float Length = Voice ? Voice->GetDuration() : 0.f;
	// Looping sounds report a huge length: let the subtitles estimate from the text.
	Subtitles->ShowLine(Speaker, FLinearColor(0.55f, 0.8f, 1.f), Text, Length < 600.f ? Length : 0.f);
}
