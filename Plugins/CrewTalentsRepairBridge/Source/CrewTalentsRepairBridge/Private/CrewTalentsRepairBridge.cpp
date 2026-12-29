#include "CrewTalentsRepairBridge.h"

#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "RepairPointsSubsystem.h"

bool UCrewTalentsRepairBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewTalentsRepairBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (URepairPointsSubsystem* Repairs = URepairPointsSubsystem::Get(&InWorld))
	{
		Repairs->WorkSpeed.BindWeakLambda(this, [](const AActor* Worker)
		{
			return UCrewTalentsSubsystem::PawnStat(Worker, CrewTalentsTags::Stat_WorkSpeed);
		});
		RepairedHandle = Repairs->OnPointRepaired.AddUObject(this, &UCrewTalentsRepairBridge::HandleRepaired);
	}
}

void UCrewTalentsRepairBridge::Deinitialize()
{
	if (URepairPointsSubsystem* Repairs = URepairPointsSubsystem::Get(GetWorld()))
	{
		Repairs->WorkSpeed.Unbind();
		Repairs->OnPointRepaired.Remove(RepairedHandle);
	}
	Super::Deinitialize();
}

void UCrewTalentsRepairBridge::HandleRepaired(URepairPointComponent* /*Point*/, AActor* Worker)
{
	const APawn* Pawn = Cast<APawn>(Worker);
	UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(GetWorld());
	if (Talents && Pawn && Pawn->IsPlayerControlled())
	{
		Talents->AddExperience(Talents->GetControlled(), ExperiencePerRepair);
	}
}
