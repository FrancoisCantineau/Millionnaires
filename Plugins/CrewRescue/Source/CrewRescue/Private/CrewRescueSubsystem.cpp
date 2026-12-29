#include "CrewRescueSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "StructUtils/InstancedStruct.h"

void UCrewRescueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("CrewRescue"), this);
	}
}

FName UCrewRescueSubsystem::GetAssignedSite(FName CrewId) const
{
	const FName* Found = Data.SiteAssignments.Find(CrewId);
	return Found ? *Found : NAME_None;
}

FName UCrewRescueSubsystem::GetKeyContainer(FName SiteId) const
{
	const FName* Found = Data.KeyPlacements.Find(SiteId);
	return Found ? *Found : NAME_None;
}

void UCrewRescueSubsystem::ResetRun(bool bAlsoRecruited)
{
	Data.SiteAssignments.Reset();
	Data.KeyPlacements.Reset();
	Data.Found.Reset();
	Data.Taken.Reset();
	if (bAlsoRecruited)
	{
		Data.Recruited.Reset();
		Data.Arrived.Reset();
	}
}

FInstancedStruct UCrewRescueSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void UCrewRescueSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FCrewRescueSaveData* Saved = InState.GetPtr<FCrewRescueSaveData>())
	{
		Data = *Saved;
		OnRestored.Broadcast();
	}
}
