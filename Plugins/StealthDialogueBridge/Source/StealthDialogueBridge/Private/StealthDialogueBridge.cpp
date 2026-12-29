#include "StealthDialogueBridge.h"

#include "Comms/CommsSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "StealthComponent.h"
#include "TimerManager.h"

UStealthRadioSettings::UStealthRadioSettings()
{
	SpeakerChannels = { TEXT("Comms.Announcement"), TEXT("Comms.ShipAI") };
}

bool UStealthDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStealthDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &UStealthDialogueBridge::Check),
		FMath::Max(0.2f, GetDefault<UStealthRadioSettings>()->Interval), true);
}

void UStealthDialogueBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::Deinitialize();
}

void UStealthDialogueBridge::Check() const
{
	const UCommsSubsystem* Radio = UCommsSubsystem::Get(this);
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UStealthComponent* Stealth = UStealthComponent::Find(Player);
	if (!Radio || !Radio->IsPlaying() || !Stealth)
	{
		return;
	}
	const UStealthRadioSettings* Settings = GetDefault<UStealthRadioSettings>();
	const FGameplayTag Channel = Radio->GetCurrentMessage().Channel;
	for (const FName Name : Settings->SpeakerChannels)
	{
		const FGameplayTag Speaker = FGameplayTag::RequestGameplayTag(Name, /*ErrorIfNotFound*/ false);
		if (Speaker.IsValid() && Channel.MatchesTag(Speaker))
		{
			return;
		}
	}
	const bool bQuiet = Stealth->IsHidden() || Stealth->IsCrouchedOrLower();
	UGameplayNoiseSubsystem::Report(this, Player->GetActorLocation(), bQuiet ? Settings->QuietLoudness : Settings->Loudness, Player, 0.f, TEXT("Radio"));
}
