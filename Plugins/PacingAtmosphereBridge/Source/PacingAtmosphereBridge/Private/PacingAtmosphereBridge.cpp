#include "PacingAtmosphereBridge.h"

#include "AmbienceDirectorSubsystem.h"
#include "Engine/World.h"
#include "PacingDirectorSubsystem.h"
#include "TensionSubsystem.h"

namespace PacingAtmosphereBridgePrivate
{
	const FName Source(TEXT("Pacing"));

	EAtmospherePacingPhase ToAtmosphere(EPacingPhase Phase)
	{
		switch (Phase)
		{
		case EPacingPhase::Rising: return EAtmospherePacingPhase::BuildUp;
		case EPacingPhase::Crest:  return EAtmospherePacingPhase::Peak;
		default:                   return EAtmospherePacingPhase::Relax;
		}
	}
}

bool UPacingAtmosphereBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPacingAtmosphereBridge::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPacingAtmosphereBridge, STATGROUP_Tickables);
}

void UPacingAtmosphereBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPacingDirectorSubsystem* Pacing = Collection.InitializeDependency<UPacingDirectorSubsystem>();
	UTensionSubsystem* Fear = Collection.InitializeDependency<UTensionSubsystem>();
	Super::Initialize(Collection);
	if (!Pacing || !Fear)
	{
		return;
	}
	Director = Pacing;
	Tension = Fear;
	NudgeHandle = Pacing->OnNudge.AddUObject(this, &UPacingAtmosphereBridge::HandleNudge);
}

void UPacingAtmosphereBridge::Deinitialize()
{
	if (UPacingDirectorSubsystem* Pacing = Director.Get())
	{
		Pacing->OnNudge.Remove(NudgeHandle);
	}
	if (UTensionSubsystem* Fear = Tension.Get())
	{
		Fear->ClearSustained(PacingAtmosphereBridgePrivate::Source);
		Fear->SetExternalPacing(false);
	}
	Director.Reset();
	Tension.Reset();
	Super::Deinitialize();
}

void UPacingAtmosphereBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UPacingDirectorSubsystem* Pacing = Director.Get();
	UTensionSubsystem* Fear = Tension.Get();
	if (!Pacing || !Fear)
	{
		return;
	}
	Fear->SetExternalPacing(Pacing->IsEnabled());
	if (!Pacing->IsEnabled())
	{
		Fear->ClearSustained(PacingAtmosphereBridgePrivate::Source);
		return;
	}
	// Without what this bridge put in it, or the rise would feed itself.
	const float Measured = Fear->GetTension() - Fear->GetSustained(PacingAtmosphereBridgePrivate::Source);
	Pacing->SetMeasuredIntensity(Measured);
	Fear->SetSustained(PacingAtmosphereBridgePrivate::Source, Pacing->IsInRefuge() ? 0.f : RiseUnease * Pacing->GetRise01());
	Fear->ForcePhase(PacingAtmosphereBridgePrivate::ToAtmosphere(Pacing->GetPhase()));
}

void UPacingAtmosphereBridge::HandleNudge(int32 Level, bool& bHandled)
{
	const UPacingDirectorSubsystem* Pacing = Director.Get();
	UAmbienceDirectorSubsystem* Ambience = UAmbienceDirectorSubsystem::Get(GetWorld());
	if (!bHandled && Ambience && Pacing && !Pacing->IsInRefuge())
	{
		bHandled = Ambience->TriggerRandomScare();
	}
}
