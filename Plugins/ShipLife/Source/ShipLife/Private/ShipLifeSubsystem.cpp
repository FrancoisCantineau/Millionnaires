#include "ShipLifeSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "StructUtils/InstancedStruct.h"

void UShipLifeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("ShipLife"), this);
	}
}

int32 UShipLifeSubsystem::GetOccurrences(FName EventId) const
{
	const int32* Count = Data.Occurrences.Find(EventId);
	return Count ? *Count : 0;
}

void UShipLifeSubsystem::ResetRun(bool bAlsoDocuments)
{
	Data.Occurrences.Reset();
	if (bAlsoDocuments)
	{
		Data.DocumentsRead.Reset();
	}
}

FInstancedStruct UShipLifeSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(Data);
}

void UShipLifeSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FShipLifeSaveData* Saved = InState.GetPtr<FShipLifeSaveData>())
	{
		Data = *Saved;
	}
}
