// UServiceAutomatonComponent: power (mains, battery, shutdown, reboot) and malfunctions.
#include "ServiceAutomatonComponent.h"

#include "Components/LightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "ServiceAutomataLog.h"
#include "ServiceAutomatonProfile.h"
#include "ServiceSubsystem.h"
#include "ServiceTags.h"
#include "TimerManager.h"

// --- Power ------------------------------------------------------------------------------------

void UServiceAutomatonComponent::SetPowered(bool bNewPowered)
{
	bScriptPowered = bNewPowered;
	RefreshPower();
}

void UServiceAutomatonComponent::SetMainsPower(bool bHasMains)
{
	if (bMains == bHasMains)
	{
		return;
	}
	bMains = bHasMains;
	if (bMains)
	{
		BatteryLeft = BatterySeconds; // recharged
	}
	RefreshPower();
}

FGameplayTag UServiceAutomatonComponent::GetCurrentPowerZone() const
{
	if (bTrackZoneFromLocation)
	{
		if (const UServiceSubsystem* Service = UServiceSubsystem::Get(this))
		{
			const FGameplayTag Here = Service->ResolveZone(GetAutomatonLocation());
			if (Here.IsValid())
			{
				return Here;
			}
		}
	}
	return PowerZone;
}

void UServiceAutomatonComponent::RefreshPower()
{
	if (!HasBegunPlay())
	{
		return;
	}
	const bool bWant = bScriptPowered && (bMains || BatteryLeft > 0.f);
	if (bWant == IsPowered())
	{
		return;
	}
	if (bWant)
	{
		PowerUp();
	}
	else
	{
		PowerDown();
	}
}

void UServiceAutomatonComponent::PowerDown()
{
	if (JobKind == EServiceJobKind::Request)
	{
		const FName Id = JobRequestId;
		AActor* Requester = JobRequester.Get();
		AbortJob();
		Publish(ServiceTags::Event_Service_RequestCompleted, Requester, Id, 0.f);
		OnRequestFinished.Broadcast(Id, Requester, false);
	}
	AbortJob();
	StopSpeaking();
	ClearSpeech();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	State = EServiceAutomatonState::Off;
	bTurning = false;
	ApplyLights();
	if (Profile && Profile->PowerDownSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Profile->PowerDownSound, GetAutomatonLocation());
	}
	UE_LOG(LogServiceAutomata, Verbose, TEXT("%s: powered down"), *GetNameSafe(GetOwner()));
	Publish(ServiceTags::Event_Service_PoweredDown, nullptr);
	OnPowerChanged.Broadcast(false);
	UpdateTickEnabled();
}

void UServiceAutomatonComponent::PowerUp()
{
	State = EServiceAutomatonState::Rebooting;
	ApplyLights();
	if (Profile && Profile->RebootSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Profile->RebootSound, GetAutomatonLocation());
	}
	const float Delay = Profile ? Profile->RebootSeconds : 2.f;
	if (UWorld* World = GetWorld())
	{
		if (Delay > 0.f)
		{
			World->GetTimerManager().SetTimer(RebootTimer, this, &UServiceAutomatonComponent::FinishReboot, Delay, false);
		}
		else
		{
			FinishReboot();
		}
	}
	UpdateTickEnabled();
}

void UServiceAutomatonComponent::FinishReboot()
{
	if (State != EServiceAutomatonState::Rebooting)
	{
		return;
	}
	State = EServiceAutomatonState::Idle;
	const bool bRollMalfunction = !bCleanReboot;
	bCleanReboot = false;
	if (bMalfunctioning)
	{
		// Still broken from before the cut: restart its noise and its end.
		bMalfunctioning = false;
		StartMalfunction(-1.f);
	}
	else if (Profile && bRollMalfunction && FMath::FRand() < Profile->MalfunctionChanceOnReboot)
	{
		StartMalfunction(-1.f);
	}
	else if (Profile)
	{
		SayRandom(Profile->Voice.Reboot);
	}
	ApplyLights();
	Publish(ServiceTags::Event_Service_PoweredUp, nullptr);
	OnPowerChanged.Broadcast(true);
	ScheduleIdle();
	ScheduleChatter();
	ScheduleMalfunctionRoll();
	UpdateTickEnabled();
}

void UServiceAutomatonComponent::ApplyLights()
{
	const bool bOn = IsPowered();
	const FLinearColor Color = !Profile ? FLinearColor::White
		: (bMalfunctioning ? Profile->MalfunctionLightColor : Profile->LightColor);
	for (const TPair<TWeakObjectPtr<ULightComponent>, float>& Pair : StatusLights)
	{
		if (ULightComponent* Light = Pair.Key.Get())
		{
			Light->SetVisibility(bOn);
			Light->SetLightColor(Color);
			Light->SetIntensity(State == EServiceAutomatonState::Rebooting ? Pair.Value * 0.3f : Pair.Value);
		}
	}
}

// --- Malfunction ------------------------------------------------------------------------------

void UServiceAutomatonComponent::StartMalfunction(float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || !IsPowered())
	{
		// Remembered: it comes back broken.
		bMalfunctioning = true;
		SaveState();
		return;
	}
	const bool bWasMalfunctioning = bMalfunctioning;
	bMalfunctioning = true;

	float Duration = Seconds;
	if (Duration < 0.f)
	{
		Duration = Profile ? FMath::FRandRange(Profile->MalfunctionDuration.X, FMath::Max(Profile->MalfunctionDuration.X, Profile->MalfunctionDuration.Y)) : 60.f;
	}
	FTimerManager& Timers = World->GetTimerManager();
	Timers.ClearTimer(MalfunctionEndTimer);
	if (Duration > 0.f)
	{
		Timers.SetTimer(MalfunctionEndTimer, this, &UServiceAutomatonComponent::EndMalfunction, Duration, false);
	}
	if (Profile && Profile->NoiseLoudness > 0.f)
	{
		Timers.SetTimer(MalfunctionNoiseTimer, this, &UServiceAutomatonComponent::MalfunctionNoise, Profile->NoiseInterval, true, FMath::FRandRange(0.5f, 2.f));
	}
	ApplyLights();

	if (!bWasMalfunctioning)
	{
		UE_LOG(LogServiceAutomata, Log, TEXT("%s: malfunction (%.0f s)"), *GetNameSafe(GetOwner()), Duration);
		SaveState();
		Publish(ServiceTags::Event_Service_Malfunction, nullptr, NAME_None, Duration);
		if (Profile)
		{
			for (const FGameplayTag& Extra : Profile->MalfunctionEvents)
			{
				Publish(Extra, nullptr, NAME_None, Duration);
			}
			SayRandom(Profile->Voice.Malfunction);
		}
		OnMalfunctionChanged.Broadcast(true);
		// Idle routines become the malfunction routines.
		if (JobKind == EServiceJobKind::Routine)
		{
			AbortJob();
			State = EServiceAutomatonState::Idle;
			ScheduleIdle(0.5f);
		}
	}
}

void UServiceAutomatonComponent::EndMalfunction()
{
	if (!bMalfunctioning)
	{
		return;
	}
	bMalfunctioning = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MalfunctionEndTimer);
		World->GetTimerManager().ClearTimer(MalfunctionNoiseTimer);
	}
	ApplyLights();
	SaveState();
	Publish(ServiceTags::Event_Service_MalfunctionEnded, nullptr);
	OnMalfunctionChanged.Broadcast(false);
	if (JobKind == EServiceJobKind::Routine)
	{
		AbortJob();
		State = EServiceAutomatonState::Idle;
		ScheduleIdle();
	}
}

void UServiceAutomatonComponent::Reboot()
{
	EndMalfunction();
	if (!IsPowered())
	{
		return;
	}
	// Short shutdown, then a normal start (no new malfunction roll).
	AbortJob();
	StopSpeaking();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	bCleanReboot = true;
	PowerUp();
}

void UServiceAutomatonComponent::MalfunctionNoise()
{
	if (!Profile || !bMalfunctioning || !IsPowered())
	{
		return;
	}
	const FVector Location = GetAutomatonLocation();
	if (Profile->MalfunctionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Profile->MalfunctionSound, Location, FMath::FRandRange(0.8f, 1.f), FMath::FRandRange(0.8f, 1.15f));
	}
	UAISense_Hearing::ReportNoiseEvent(this, Location, Profile->NoiseLoudness, GetOwner(), Profile->NoiseRange, Profile->NoiseTag);
}

void UServiceAutomatonComponent::ScheduleMalfunctionRoll()
{
	UWorld* World = GetWorld();
	if (World && Profile && Profile->MalfunctionChancePerMinute > 0.f)
	{
		World->GetTimerManager().SetTimer(MalfunctionRollTimer, this, &UServiceAutomatonComponent::RollMalfunction, 60.f, true);
	}
}

void UServiceAutomatonComponent::RollMalfunction()
{
	if (Profile && IsPowered() && !bMalfunctioning && FMath::FRand() < Profile->MalfunctionChancePerMinute)
	{
		StartMalfunction(-1.f);
	}
}
