#include "PlayerRecoveryMissionBridge.h"

#include "CrewMemberComponent.h"
#include "CrewRelaySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "MissionDefinition.h"
#include "MissionRunSubsystem.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "PlayerRecoveryMissionBridge"

namespace PlayerRecoveryMissionPrivate
{
	static constexpr float CheckInterval = 0.5f;
	/** After the first words of the one taking over. */
	static constexpr float AnnounceDelay = 6.f;
	/** A loaded save puts the bodies back a moment after the mission. */
	static constexpr float MissingGrace = 3.f;
}

bool UPlayerRecoveryMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPlayerRecoveryMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld);
	UMissionRunSubsystem* Missions = GetMissions();
	if (!Relay || !Missions)
	{
		return;
	}
	BodyHandle = Relay->OnBodyAdded.AddUObject(this, &UPlayerRecoveryMissionBridge::HandleBodyAdded);
	Missions->DescribeReturnHold.BindUObject(this, &UPlayerRecoveryMissionBridge::DescribeHold);
	InWorld.GetTimerManager().SetTimer(CheckTimer, FTimerDelegate::CreateUObject(this, &UPlayerRecoveryMissionBridge::CheckLog), PlayerRecoveryMissionPrivate::CheckInterval, true);
}

void UPlayerRecoveryMissionBridge::Deinitialize()
{
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(GetWorld()))
	{
		Relay->OnBodyAdded.Remove(BodyHandle);
	}
	if (UMissionRunSubsystem* Missions = GetMissions())
	{
		Missions->DescribeReturnHold.Unbind();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
	}
	Super::Deinitialize();
}

UMissionRunSubsystem* UPlayerRecoveryMissionBridge::GetMissions() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
}

const UCrewMemberComponent* UPlayerRecoveryMissionBridge::FindDowned(FName CrewId) const
{
	if (const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this))
	{
		for (const AActor* Body : Relay->GetDownedBodies())
		{
			const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
			if (Crew && Crew->CrewId == CrewId && Crew->IsDown())
			{
				return Crew;
			}
		}
	}
	return nullptr;
}

void UPlayerRecoveryMissionBridge::HandleBodyAdded(AActor* Body, bool bRestored)
{
	UMissionRunSubsystem* Missions = GetMissions();
	const UCrewMemberComponent* Crew = UCrewMemberComponent::Find(Body);
	// Someone who fell before reaching the log did not have it: it stays where it is.
	if (bRestored || !Missions || !Crew || Crew->CrewId.IsNone() || Missions->GetState() != EMissionRunState::Returning
		|| !Missions->GetReturnHolder().IsNone() || !GetDefault<URepairLogSettings>()->bLogStaysOnBody)
	{
		return;
	}
	Waiting = NAME_None; // the same person may fall twice
	Missions->SetReturnHolder(Crew->CrewId);
}

bool UPlayerRecoveryMissionBridge::DescribeHold(FName Holder, FMissionReturnHold& OutHold) const
{
	if (!GetDefault<URepairLogSettings>()->bLogStaysOnBody)
	{
		return false;
	}
	// Body not found: CheckLog ends the wait in a moment. Until then it still holds, because a save being
	// loaded may put the player back in the control room before the bodies.
	const UCrewMemberComponent* Crew = FindDowned(Holder);
	if (Crew)
	{
		OutHold.Location = Crew->GetBodyLocation();
	}
	OutHold.Text = FText::Format(GameText::Get(TEXT("Crew.RepairLog.Fetch"), LOCTEXT("Fetch", "Get the repair log from {0}")),
		!Crew || Crew->DisplayName.IsEmpty() ? FText::FromName(Holder) : Crew->DisplayName);
	return true;
}

void UPlayerRecoveryMissionBridge::CheckLog()
{
	using namespace PlayerRecoveryMissionPrivate;

	UMissionRunSubsystem* Missions = GetMissions();
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(this);
	const FName Holder = Missions ? Missions->GetReturnHolder() : NAME_None;
	if (Holder != Waiting)
	{
		Waiting = Holder;
		WaitedSeconds = MissingSeconds = 0.f;
		bAnnounced = false;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (Holder.IsNone() || !Relay || Relay->IsRelayInProgress() || !Player)
	{
		return;
	}
	WaitedSeconds += CheckInterval;

	const URepairLogSettings* Settings = GetDefault<URepairLogSettings>();
	const UCrewMemberComponent* Crew = FindDowned(Holder);
	if (!Crew)
	{
		MissingSeconds += CheckInterval;
		if (MissingSeconds >= MissingGrace)
		{
			Missions->SetReturnHolder(NAME_None);
		}
		return;
	}
	MissingSeconds = 0.f;

	if (FVector::DistSquared(Crew->GetBodyLocation(), Player->GetActorLocation()) <= FMath::Square(Settings->FetchDistance))
	{
		Say(*Missions, GameText::Get(TEXT("Crew.RepairLog.Found"), LOCTEXT("Found", "Repair log recovered. Come back to the control room.")));
		Missions->SetReturnHolder(NAME_None);
	}
	else if (!Settings->bLogStaysOnBody)
	{
		Missions->SetReturnHolder(NAME_None);
	}
	else if (WaitedSeconds >= Settings->GiveUpSeconds)
	{
		Say(*Missions, GameText::Get(TEXT("Crew.RepairLog.GiveUp"), LOCTEXT("GiveUp", "I have checked the repair myself. The log is no longer needed.")));
		Missions->SetReturnHolder(NAME_None);
	}
	else if (!bAnnounced && WaitedSeconds >= AnnounceDelay)
	{
		bAnnounced = true;
		Say(*Missions, FText::Format(GameText::Get(TEXT("Crew.RepairLog.Left"), LOCTEXT("Left", "The repair holds, but its log stayed with {0}. I cannot close the mission without it.")),
			Crew->DisplayName.IsEmpty() ? FText::FromName(Holder) : Crew->DisplayName));
	}
}

void UPlayerRecoveryMissionBridge::Say(UMissionRunSubsystem& Missions, const FText& Line) const
{
	FMissionCue Cue;
	Cue.Subtitle = Line;
	Missions.PlayCue(Missions.GetActiveMission(), Cue);
}

#undef LOCTEXT_NAMESPACE
