#include "IntercomStation.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "IntercomSettings.h"
#include "IntercomSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundEffectSource.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "IntercomStation"

AIntercomStation::AIntercomStation()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoxMesh"));
	BoxMesh->SetupAttachment(Root);
	BoxMesh->SetCanEverAffectNavigation(false);

	Display = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Display"));
	Display->SetupAttachment(Root);
	Display->SetRelativeLocation(FVector(3.f, 0.f, 12.f));
	Display->SetHorizontalAlignment(EHTA_Center);
	Display->SetWorldSize(3.f);
	Display->SetTextRenderColor(FColor(255, 170, 60));
	Display->SetText(FText::GetEmpty());

	auto MakeAudio = [this](const TCHAR* Name)
	{
		UAudioComponent* Audio = CreateDefaultSubobject<UAudioComponent>(Name);
		Audio->SetupAttachment(Root);
		Audio->bAutoActivate = false;
		return Audio;
	};
	RingAudio = MakeAudio(TEXT("RingAudio"));
	VoiceAudio = MakeAudio(TEXT("VoiceAudio"));
	BedAudio = MakeAudio(TEXT("BedAudio"));
}

void AIntercomStation::BeginPlay()
{
	Super::BeginPlay();
	Display->SetVisibility(bIsConsole);
	if (UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this))
	{
		Intercom->RegisterStation(this);
	}
}

void AIntercomStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this))
	{
		Intercom->UnregisterStation(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AIntercomStation::SetWorking(bool bInWorking)
{
	if (bWorking == bInWorking)
	{
		return;
	}
	bWorking = bInWorking;
	if (!bWorking)
	{
		SetRinging(false);
		SetLineBed(false);
		VoiceAudio->Stop();
		bBedOn = false;
	}
	if (UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(this))
	{
		Intercom->NotifyStationChanged(this);
	}
}

FText AIntercomStation::GetStationNameOrDefault() const
{
	return StationName.IsEmpty() ? GameText::Get(TEXT("Intercom.UnknownStation"), LOCTEXT("Unknown", "Unknown station")) : StationName;
}

void AIntercomStation::SetRinging(bool bRinging)
{
	bRinging = bRinging && bWorking;
	if (bIsRinging == bRinging)
	{
		return;
	}
	bIsRinging = bRinging;
	RingAudio->Stop();
	if (bIsRinging)
	{
		if (USoundBase* Ring = GetDefault<UIntercomSettings>()->RingSound.LoadSynchronous())
		{
			RingAudio->SetSound(Ring);
			RingAudio->Play();
		}
	}
	OnRinging.Broadcast(bIsRinging);
}

void AIntercomStation::SetDisplayText(const FText& Text)
{
	Display->SetText(Text);
	OnDisplayChanged.Broadcast(Text);
}

void AIntercomStation::PlayVoice(const FIntercomLine& Line, bool bImpostor)
{
	if (!bWorking || !Line.Voice)
	{
		return;
	}
	// The tells (pitch, effect chain) must be set before Play.
	const UIntercomSettings* Settings = GetDefault<UIntercomSettings>();
	VoiceAudio->Stop();
	VoiceAudio->SetSound(Line.Voice);
	VoiceAudio->SetPitchMultiplier(bImpostor ? Settings->ImpostorPitch : 1.f);
	VoiceAudio->SourceEffectChain = bImpostor ? Settings->ImpostorEffectChain.LoadSynchronous() : nullptr;
	VoiceAudio->Play();
}

void AIntercomStation::SetLineBed(bool bOn)
{
	bOn = bOn && bWorking;
	if (bBedOn == bOn)
	{
		return;
	}
	bBedOn = bOn;
	BedAudio->Stop();
	if (bBedOn)
	{
		if (USoundBase* Bed = GetDefault<UIntercomSettings>()->LineBedSound.LoadSynchronous())
		{
			BedAudio->SetSound(Bed);
			BedAudio->Play();
		}
	}
}

void AIntercomStation::PlayCue(USoundBase* Sound)
{
	if (Sound && bWorking)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}

#undef LOCTEXT_NAMESPACE
