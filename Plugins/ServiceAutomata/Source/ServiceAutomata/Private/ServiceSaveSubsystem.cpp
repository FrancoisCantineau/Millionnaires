#include "ServiceSaveSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "StructUtils/InstancedStruct.h"

void UServiceSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("ServiceAutomata"), this);
	}
}

UServiceSaveSubsystem* UServiceSaveSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UServiceSaveSubsystem>() : nullptr;
}

bool UServiceSaveSubsystem::FindAutomaton(FName Id, FServiceAutomatonSave& OutState) const
{
	if (const FServiceAutomatonSave* Found = Automata.Find(Id))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

void UServiceSaveSubsystem::StoreAutomaton(FName Id, const FServiceAutomatonSave& InState)
{
	if (!Id.IsNone())
	{
		Automata.Add(Id, InState);
	}
}

void UServiceSaveSubsystem::SetMessCleaned(FName MessId, bool bCleaned)
{
	if (MessId.IsNone())
	{
		return;
	}
	if (bCleaned)
	{
		CleanedMesses.Add(MessId);
	}
	else
	{
		CleanedMesses.Remove(MessId);
	}
}

void UServiceSaveSubsystem::ResetAll()
{
	Automata.Reset();
	CleanedMesses.Reset();
	OnRestored.Broadcast();
}

FInstancedStruct UServiceSaveSubsystem::CaptureState_Implementation() const
{
	FServiceSaveData Data;
	Data.Automata = Automata;
	Data.CleanedMesses = CleanedMesses;
	return FInstancedStruct::Make(Data);
}

void UServiceSaveSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FServiceSaveData* Data = InState.GetPtr<FServiceSaveData>())
	{
		Automata = Data->Automata;
		CleanedMesses = Data->CleanedMesses;
		OnRestored.Broadcast();
	}
}
