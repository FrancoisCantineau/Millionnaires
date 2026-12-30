#include "MetroAnnouncerComponent.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MetroNetworkDefinition.h"
#include "MetroNetworkSubsystem.h"
#include "MetroSettings.h"
#include "MetroStation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

UMetroAnnouncerComponent::UMetroAnnouncerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMetroAnnouncerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VoiceTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UMetroAnnouncerComponent::PlayAnnouncement(const FMetroAnnouncement& Announcement)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Chime: this speaker's own, else the station's, else the project's.
	USoundBase* Chime = ChimeOverride.LoadSynchronous();
	if (!Chime)
	{
		const AMetroStation* Station = Cast<AMetroStation>(GetOwner());
		const UMetroNetworkSubsystem* Metro = UMetroNetworkSubsystem::Get(this);
		const UMetroNetworkDefinition* Network = Metro ? Metro->GetNetwork() : nullptr;
		if (const FMetroStationDef* Def = (Station && Network) ? Network->FindStation(Station->StationId) : nullptr)
		{
			Chime = Def->ChimeSound.LoadSynchronous();
		}
	}
	if (!Chime)
	{
		Chime = GetDefault<UMetroSettings>()->DefaultChime.LoadSynchronous();
	}

	USoundBase* Voice = Announcement.Voice.LoadSynchronous();
	PlaySound(Chime);
	if (!Voice)
	{
		return;
	}

	// A looping sound reports a duration of 10000 s: treated as unknown.
	const float Delay = (Chime && Chime->GetDuration() < 1000.f ? Chime->GetDuration() : 0.f) + GapAfterChime;
	if (Delay <= KINDA_SMALL_NUMBER)
	{
		PlaySound(Voice);
		return;
	}
	TWeakObjectPtr<UMetroAnnouncerComponent> WeakThis(this);
	TWeakObjectPtr<USoundBase> WeakVoice(Voice);
	World->GetTimerManager().SetTimer(VoiceTimer, FTimerDelegate::CreateLambda([WeakThis, WeakVoice]()
	{
		if (UMetroAnnouncerComponent* Self = WeakThis.Get())
		{
			Self->PlaySound(WeakVoice.Get());
		}
	}), Delay, false);
}

void UMetroAnnouncerComponent::PlaySound(USoundBase* Sound)
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetComponentLocation(), GetComponentRotation(), VolumeMultiplier, 1.f, 0.f, Attenuation);
	}
}
