#include "LootSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "ItemDefinition.h"
#include "LootSystemLog.h"
#include "StructUtils/InstancedStruct.h"

void ULootSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	if (Registry)
	{
		// Key must stay unique project-wide.
		Registry->RegisterGlobalSaveable(TEXT("Loot"), this);
	}
}

void ULootSubsystem::Deinitialize()
{
	Providers.Reset();
	Super::Deinitialize();
}

// --- Zone provider ----------------------------------------------------------------------------

void ULootSubsystem::RegisterZoneProvider(UObject* Provider, int32 Priority)
{
	if (!Provider || !Provider->Implements<ULootZoneProvider>())
	{
		UE_LOG(LogLoot, Warning, TEXT("RegisterZoneProvider: %s does not implement ILootZoneProvider."), *GetNameSafe(Provider));
		return;
	}
	UnregisterZoneProvider(Provider);

	FProviderEntry& Entry = Providers.AddDefaulted_GetRef();
	Entry.Object = Provider;
	Entry.Priority = Priority;
	Providers.StableSort([](const FProviderEntry& A, const FProviderEntry& B) { return A.Priority > B.Priority; });
	UE_LOG(LogLoot, Log, TEXT("Loot zone provider registered: %s (priority %d)."), *GetNameSafe(Provider), Priority);
}

void ULootSubsystem::UnregisterZoneProvider(UObject* Provider)
{
	Providers.RemoveAll([Provider](const FProviderEntry& Entry) { return !Entry.Object.IsValid() || Entry.Object.Get() == Provider; });
}

UObject* ULootSubsystem::GetZoneProvider() const
{
	for (const FProviderEntry& Entry : Providers)
	{
		if (UObject* Object = Entry.Object.Get())
		{
			return Object;
		}
	}
	return nullptr;
}

// --- Container memory -------------------------------------------------------------------------

bool ULootSubsystem::FindContainerState(FName ContainerId, FLootContainerState& OutState) const
{
	if (const FLootContainerState* Found = Containers.Find(ContainerId))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

void ULootSubsystem::StoreContainerState(FName ContainerId, const FLootContainerState& State)
{
	if (!ContainerId.IsNone())
	{
		Containers.Add(ContainerId, State);
	}
}

void ULootSubsystem::ResetAllContainers()
{
	Containers.Reset();
	Injections.Reset();
	OnLootStateRestored.Broadcast();
}

int32 ULootSubsystem::GetOpenedContainerCount() const
{
	int32 Count = 0;
	for (const TPair<FName, FLootContainerState>& Pair : Containers)
	{
		Count += Pair.Value.bOpened ? 1 : 0;
	}
	return Count;
}

// --- Injection --------------------------------------------------------------------------------

void ULootSubsystem::InjectItem(FName ContainerId, UItemDefinition* Item, int32 Quantity)
{
	if (ContainerId.IsNone() || !Item || Quantity <= 0)
	{
		return;
	}
	FLootSavedStack& Stack = Injections.FindOrAdd(ContainerId).Stacks.AddDefaulted_GetRef();
	Stack.Item = FSoftObjectPath(Item);
	Stack.Quantity = Quantity;
	OnInjectionAdded.Broadcast(ContainerId);
}

TArray<FLootSavedStack> ULootSubsystem::ConsumeInjections(FName ContainerId)
{
	FLootSavedStackList Removed;
	Injections.RemoveAndCopyValue(ContainerId, Removed);
	return Removed.Stacks;
}

// --- Save -------------------------------------------------------------------------------------

FInstancedStruct ULootSubsystem::CaptureState_Implementation() const
{
	FLootSaveData Data;
	Data.Containers = Containers;
	Data.Injections = Injections;
	return FInstancedStruct::Make(Data);
}

void ULootSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FLootSaveData* Data = InState.GetPtr<FLootSaveData>())
	{
		Containers = Data->Containers;
		Injections = Data->Injections;
		OnLootStateRestored.Broadcast();
	}
}
