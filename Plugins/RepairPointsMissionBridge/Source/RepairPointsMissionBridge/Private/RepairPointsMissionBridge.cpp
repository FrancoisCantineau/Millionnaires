#include "RepairPointsMissionBridge.h"

#include "MissionObjectiveComponent.h"
#include "RepairPointComponent.h"
#include "RepairPointsSubsystem.h"
#include "RepairRecipe.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "RepairPointsMission"

namespace RepairPointsMissionPrivate
{
	static const FName Source(TEXT("Mission"));
	static const FName NoteSource(TEXT("Parts"));
	constexpr float NotesSeconds = 2.f;
}

bool URepairPointsMissionBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URepairPointsMissionBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UMissionRunSubsystem* Missions = InWorld.GetSubsystem<UMissionRunSubsystem>())
	{
		Missions->OnMissionStateChanged.AddDynamic(this, &URepairPointsMissionBridge::HandleMissionStateChanged);
		Missions->OnObjectiveCompleted.AddDynamic(this, &URepairPointsMissionBridge::HandleObjectiveCompleted);
	}
	if (URepairPointsSubsystem* Points = InWorld.GetSubsystem<URepairPointsSubsystem>())
	{
		RegisteredHandle = Points->OnPointRegistered.AddUObject(this, &URepairPointsMissionBridge::HandlePointRegistered);
		RepairedHandle = Points->OnPointRepaired.AddUObject(this, &URepairPointsMissionBridge::HandlePointRepaired);
	}
	InWorld.GetTimerManager().SetTimer(NotesTimer, FTimerDelegate::CreateUObject(this, &URepairPointsMissionBridge::RefreshNotes),
		RepairPointsMissionPrivate::NotesSeconds, true, 0.4f);
	RefreshAll();
}

void URepairPointsMissionBridge::Deinitialize()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(NotesTimer);
	}
	const UWorld* World = GetWorld();
	if (UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr)
	{
		Missions->OnMissionStateChanged.RemoveDynamic(this, &URepairPointsMissionBridge::HandleMissionStateChanged);
		Missions->OnObjectiveCompleted.RemoveDynamic(this, &URepairPointsMissionBridge::HandleObjectiveCompleted);
	}
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->OnPointRegistered.Remove(RegisteredHandle);
		Points->OnPointRepaired.Remove(RepairedHandle);
	}
	Super::Deinitialize();
}

UMissionObjectiveComponent* URepairPointsMissionBridge::FindObjective(const URepairPointComponent* Point)
{
	const AActor* Owner = Point ? Point->GetOwner() : nullptr;
	if (!Owner)
	{
		return nullptr;
	}
	// Several of each on one actor (a cabinet with three relays): the tags pair them.
	TArray<UMissionObjectiveComponent*> Objectives;
	Owner->GetComponents(Objectives);
	for (UMissionObjectiveComponent* Objective : Objectives)
	{
		if (Objective->ObjectiveTag == Point->RepairTag)
		{
			return Objective;
		}
	}
	return Objectives.Num() == 1 && !Point->RepairTag.IsValid() ? Objectives[0] : nullptr;
}

void URepairPointsMissionBridge::HandleMissionStateChanged(UMissionDefinition* /*Mission*/, EMissionRunState /*NewState*/)
{
	RefreshAll();
}

void URepairPointsMissionBridge::HandleObjectiveCompleted(UMissionDefinition* /*Mission*/, FGameplayTag /*ObjectiveTag*/)
{
	RefreshAll();
}

void URepairPointsMissionBridge::HandlePointRegistered(URepairPointComponent* Point)
{
	RefreshPoint(Point);
}

void URepairPointsMissionBridge::HandlePointRepaired(URepairPointComponent* Point, AActor* /*Worker*/)
{
	if (UMissionObjectiveComponent* Objective = FindObjective(Point))
	{
		Objective->CompleteObjective();
	}
}

void URepairPointsMissionBridge::RefreshAll()
{
	if (const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		for (URepairPointComponent* Point : Points->GetPoints())
		{
			RefreshPoint(Point);
		}
	}
}

void URepairPointsMissionBridge::RefreshPoint(URepairPointComponent* Point)
{
	if (const UMissionObjectiveComponent* Objective = FindObjective(Point))
	{
		Point->SetNeeded(RepairPointsMissionPrivate::Source, Objective->IsPending());
	}
}

void URepairPointsMissionBridge::RefreshNotes()
{
	UWorld* World = GetWorld();
	UMissionRunSubsystem* Missions = World ? World->GetSubsystem<UMissionRunSubsystem>() : nullptr;
	const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(World);
	if (!Missions || !Points || !Points->ArePartsCounted())
	{
		return;
	}
	TArray<UMissionDefinition*> OnBoard = Missions->GetOfferedMissions();
	if (Missions->IsMissionRunning())
	{
		OnBoard.Add(Missions->GetActiveMission());
	}
	for (const TWeakObjectPtr<UMissionDefinition>& Old : Noted)
	{
		if (Old.IsValid() && !OnBoard.Contains(Old.Get()))
		{
			Missions->SetMissionNote(Old.Get(), RepairPointsMissionPrivate::NoteSource, FText::GetEmpty(), {});
		}
	}
	Noted.Reset();

	const APlayerController* Controller = World->GetFirstPlayerController();
	const APawn* Player = Controller ? Controller->GetPawn() : nullptr;
	for (UMissionDefinition* Mission : OnBoard)
	{
		// The same part may be asked by several repairs: one line with the total.
		TArray<FRepairPart> Needed;
		const bool bRunning = Missions->IsMissionRunning() && Missions->GetActiveMission() == Mission;
		for (const FGameplayTag& Objective : Mission->GetRequiredObjectives())
		{
			const URepairRecipe* Recipe = bRunning && Missions->IsObjectiveCompleted(Objective) ? nullptr : Points->FindRecipe(Objective);
			if (!Recipe)
			{
				continue;
			}
			for (const FRepairPart& Part : Recipe->Parts)
			{
				if (FRepairPart* Same = Needed.FindByPredicate([&Part](const FRepairPart& Other) { return Other.Item == Part.Item; }))
				{
					Same->Count += Part.Count;
				}
				else
				{
					Needed.Add(Part);
				}
			}
		}
		TArray<FText> Lines;
		for (const FRepairPart& Part : Needed)
		{
			Lines.Add(FText::Format(GameText::Get(TEXT("RepairPointsMission.Bring"), LOCTEXT("Bring", "BRING: {0} x {1} (on you: {2})")),
				FText::AsNumber(Part.Count), Part.Name, FText::AsNumber(Points->GetPartCount(Player, Part))));
		}
		Missions->SetMissionNote(Mission, RepairPointsMissionPrivate::NoteSource, FText::GetEmpty(), Lines);
		Noted.Add(Mission);
	}
}

#undef LOCTEXT_NAMESPACE
