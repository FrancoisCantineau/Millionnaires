#include "PlayerRecoveryDialogueBridge.h"

#include "Comms/CommsSubtitleSubsystem.h"
#include "CrewRelaySubsystem.h"
#include "Engine/World.h"
#include "RecoveryPoint.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerRecoveryDialogueBridge"

namespace PlayerRecoveryDialoguePrivate
{
	static const FLinearColor ShipColor(0.55f, 0.85f, 1.f);
	static const FLinearColor CrewColor(1.f, 0.85f, 0.55f);
}

bool UPlayerRecoveryDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlayerRecoveryDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		Relay->OnRelayStarted.AddDynamic(this, &UPlayerRecoveryDialogueBridge::HandleRelayStarted);
		Relay->OnCrewRelay.AddDynamic(this, &UPlayerRecoveryDialogueBridge::HandleRelay);
		Relay->OnBodyRecovered.AddDynamic(this, &UPlayerRecoveryDialogueBridge::HandleBodyRecovered);
		Relay->OnNobodyLeft.AddDynamic(this, &UPlayerRecoveryDialogueBridge::HandleNobodyLeft);
	}
}

void UPlayerRecoveryDialogueBridge::Deinitialize()
{
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->OnRelayStarted.RemoveDynamic(this, &UPlayerRecoveryDialogueBridge::HandleRelayStarted);
		Relay->OnCrewRelay.RemoveDynamic(this, &UPlayerRecoveryDialogueBridge::HandleRelay);
		Relay->OnBodyRecovered.RemoveDynamic(this, &UPlayerRecoveryDialogueBridge::HandleBodyRecovered);
		Relay->OnNobodyLeft.RemoveDynamic(this, &UPlayerRecoveryDialogueBridge::HandleNobodyLeft);
	}
	Super::Deinitialize();
}

void UPlayerRecoveryDialogueBridge::SayAsShip(const FText& Line) const
{
	if (UCommsSubtitleSubsystem* Subtitles = UCommsSubtitleSubsystem::Get(this))
	{
		Subtitles->ShowLine(GameText::Get(TEXT("Crew.Relay.ShipName"), LOCTEXT("ShipName", "Ship")), PlayerRecoveryDialoguePrivate::ShipColor, Line);
	}
}

void UPlayerRecoveryDialogueBridge::HandleRelayStarted(FName DownCrewId, const FText& DownName, FName NextCrewId, const FText& NextName)
{
	LastDownName = DownName;
	LastNextName = NextName;
	SayAsShip(FText::Format(GameText::Get(TEXT("Crew.Relay.Down"), LOCTEXT("Down", "{0} is not answering anymore. {1} takes over.")), DownName, NextName));
}

void UPlayerRecoveryDialogueBridge::HandleRelay(FName DownCrewId, FName NewCrewId)
{
	FText Line;
	switch (RelayCount++ % 3)
	{
	case 0: Line = GameText::Get(TEXT("Crew.Relay.TakeOver1"), LOCTEXT("TakeOver1", "{0} is still in there. I'm going.")); break;
	case 1: Line = GameText::Get(TEXT("Crew.Relay.TakeOver2"), LOCTEXT("TakeOver2", "I find {0}, I finish the job, I come back. In that order.")); break;
	default: Line = GameText::Get(TEXT("Crew.Relay.TakeOver3"), LOCTEXT("TakeOver3", "Hold on, {0}. Someone's coming.")); break;
	}
	if (UCommsSubtitleSubsystem* Subtitles = UCommsSubtitleSubsystem::Get(this))
	{
		Subtitles->ShowLine(LastNextName, PlayerRecoveryDialoguePrivate::CrewColor, FText::Format(Line, LastDownName));
	}
}

void UPlayerRecoveryDialogueBridge::HandleBodyRecovered(FName CrewId, const FText& DisplayName, ARecoveryPoint* Point)
{
	SayAsShip(FText::Format(GameText::Get(TEXT("Crew.Relay.Saved"), LOCTEXT("Saved", "{0} is in the infirmary, and still breathing. Rest is mandatory.")), DisplayName));
}

void UPlayerRecoveryDialogueBridge::HandleNobodyLeft(FName DownCrewId, const FText& DownName)
{
	SayAsShip(FText::Format(GameText::Get(TEXT("Crew.Relay.NobodyLeft"), LOCTEXT("NobodyLeft", "{0} is down, and there is nobody left to send.")), DownName));
}

#undef LOCTEXT_NAMESPACE
