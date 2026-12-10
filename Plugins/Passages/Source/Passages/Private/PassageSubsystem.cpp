#include "PassageSubsystem.h"

#include "Core/GameplayEventContext.h"
#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "HAL/IConsoleManager.h"
#include "PassageBase.h"
#include "PassagesLog.h"
#include "PassagesTags.h"
#include "StructUtils/InstancedStruct.h"

// --- Lifetime -----------------------------------------------------------------------------------

void UPassageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);

	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Passages"), this);
	}
	if (Bus)
	{
		TWeakObjectPtr<UPassageSubsystem> WeakThis(this);
		OpenRequestHandle = Bus->SubscribeNative(PassagesTags::Event_Passage_OpenRequested, this, [WeakThis](const FEventContext& Context)
		{
			if (UPassageSubsystem* Self = WeakThis.Get())
			{
				Self->HandleOpenRequested(Context);
			}
		});
	}
}

void UPassageSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UGameplayEventBus* Bus = GI->GetSubsystem<UGameplayEventBus>())
		{
			Bus->Unsubscribe(PassagesTags::Event_Passage_OpenRequested, OpenRequestHandle);
		}
	}
	Passages.Reset();
	Super::Deinitialize();
}

UPassageSubsystem* UPassageSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPassageSubsystem>() : nullptr;
}

// --- Live passages ------------------------------------------------------------------------------

void UPassageSubsystem::RegisterPassage(APassageBase* Passage)
{
	if (!Passage)
	{
		return;
	}
	Passages.RemoveAll([](const TWeakObjectPtr<APassageBase>& Entry) { return !Entry.IsValid(); });
	Passages.AddUnique(Passage);
	OnPassagesListChanged.Broadcast();
}

void UPassageSubsystem::UnregisterPassage(APassageBase* Passage)
{
	Passages.RemoveAll([Passage](const TWeakObjectPtr<APassageBase>& Entry) { return !Entry.IsValid() || Entry.Get() == Passage; });
	OnPassagesListChanged.Broadcast();
}

void UPassageSubsystem::NotifyPassageChanged(APassageBase* Passage)
{
	OnPassageChanged.Broadcast(Passage);
}

TArray<APassageBase*> UPassageSubsystem::GetPassages() const
{
	TArray<APassageBase*> Result;
	Result.Reserve(Passages.Num());
	for (const TWeakObjectPtr<APassageBase>& Entry : Passages)
	{
		if (APassageBase* Passage = Entry.Get())
		{
			Result.Add(Passage);
		}
	}
	return Result;
}

APassageBase* UPassageSubsystem::FindPassage(FName PassageId) const
{
	if (PassageId.IsNone())
	{
		return nullptr;
	}
	for (const TWeakObjectPtr<APassageBase>& Entry : Passages)
	{
		APassageBase* Passage = Entry.Get();
		if (Passage && Passage->GetPersistentId() == PassageId)
		{
			return Passage;
		}
	}
	return nullptr;
}

int32 UPassageSubsystem::OpenPassages(FGameplayTag LinkTag, FName PassageId, bool bInstant)
{
	int32 Count = 0;
	for (APassageBase* Passage : GetPassages())
	{
		const bool bByTag = LinkTag.IsValid() && Passage->LinkTag == LinkTag;
		const bool bById = !PassageId.IsNone() && Passage->GetPersistentId() == PassageId;
		if (bByTag || bById)
		{
			Passage->ForceOpen(bInstant);
			++Count;
		}
	}
	return Count;
}

void UPassageSubsystem::HandleOpenRequested(const FEventContext& Context)
{
	if (!Context.Name.IsNone())
	{
		// Remembered even when that passage is in a level that is not loaded.
		MarkOpened(Context.Name);
		OpenPassages(FGameplayTag(), Context.Name, false);
	}
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		OpenPassages(Tag, NAME_None, false);
	}
}

// --- Opened for good ----------------------------------------------------------------------------

void UPassageSubsystem::MarkOpened(FName PassageId)
{
	if (!PassageId.IsNone())
	{
		OpenedPassages.Add(PassageId);
	}
}

void UPassageSubsystem::MarkClosed(FName PassageId)
{
	OpenedPassages.Remove(PassageId);
}

void UPassageSubsystem::ResetPassages()
{
	OpenedPassages.Reset();
	OnPassagesRestored.Broadcast();
}

FInstancedStruct UPassageSubsystem::CaptureState_Implementation() const
{
	FPassagesSaveData Data;
	Data.OpenedPassages = OpenedPassages.Array();
	return FInstancedStruct::Make(Data);
}

void UPassageSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FPassagesSaveData* Data = InState.GetPtr<FPassagesSaveData>())
	{
		OpenedPassages = TSet<FName>(Data->OpenedPassages);
		OnPassagesRestored.Broadcast();
	}
}

// --- Sealing ------------------------------------------------------------------------------------

void UPassageSubsystem::SealZone(FGameplayTag InZone, int32 InFloor, FGameplayTag Reason)
{
	FPassageSeal Seal;
	Seal.Zone = InZone;
	Seal.Floor = InFloor;
	Seal.Reason = Reason.IsValid() ? Reason : PassagesTags::Passage_Seal_Manual;
	if (!Seals.Contains(Seal))
	{
		Seals.Add(Seal);
		UE_LOG(LogPassages, Log, TEXT("Seal %s floor %d (%s)"), *InZone.ToString(), InFloor, *Seal.Reason.ToString());
		OnSealsChanged.Broadcast();
	}
}

void UPassageSubsystem::UnsealZone(FGameplayTag InZone, int32 InFloor, FGameplayTag Reason)
{
	const int32 Removed = Seals.RemoveAll([&](const FPassageSeal& Seal)
	{
		return Seal.Zone == InZone && Seal.Floor == InFloor && (!Reason.IsValid() || Seal.Reason == Reason);
	});
	if (Removed > 0)
	{
		OnSealsChanged.Broadcast();
	}
}

void UPassageSubsystem::SetSealsForReason(FGameplayTag Reason, const TArray<FPassageSeal>& NewSeals)
{
	TArray<FPassageSeal> Next = Seals.FilterByPredicate([&](const FPassageSeal& Seal) { return Seal.Reason != Reason; });
	for (FPassageSeal Seal : NewSeals)
	{
		Seal.Reason = Reason;
		Next.AddUnique(Seal);
	}

	// Same orders in any order = no change: do not wake every bulkhead.
	bool bSame = Next.Num() == Seals.Num();
	for (int32 i = 0; bSame && i < Next.Num(); ++i)
	{
		bSame = Seals.Contains(Next[i]);
	}
	if (!bSame)
	{
		Seals = MoveTemp(Next);
		OnSealsChanged.Broadcast();
	}
}

void UPassageSubsystem::ClearSeals(FGameplayTag Reason)
{
	const int32 Removed = Seals.RemoveAll([&](const FPassageSeal& Seal)
	{
		return !Reason.IsValid() || Seal.Reason.MatchesTag(Reason);
	});
	if (Removed > 0)
	{
		OnSealsChanged.Broadcast();
	}
}

bool UPassageSubsystem::IsSealed(FGameplayTag InZone, int32 InFloor, const FGameplayTagContainer& AcceptedReasons, FGameplayTag& OutReason) const
{
	for (const FPassageSeal& Seal : Seals)
	{
		// The order reaches this zone if it is ship-wide or a parent of (or equal to) the zone.
		const bool bZone = !Seal.Zone.IsValid() || (InZone.IsValid() && InZone.MatchesTag(Seal.Zone));
		const bool bFloor = Seal.Floor < 0 || InFloor < 0 || Seal.Floor == InFloor;
		const bool bReason = AcceptedReasons.IsEmpty() || Seal.Reason.MatchesAny(AcceptedReasons);
		if (bZone && bFloor && bReason)
		{
			OutReason = Seal.Reason;
			return true;
		}
	}
	OutReason = FGameplayTag();
	return false;
}

// --- Console ------------------------------------------------------------------------------------

namespace PassagesConsole
{
	static UPassageSubsystem* GetSubsystem(UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UPassageSubsystem>() : nullptr;
	}

	static FGameplayTag TagFromArg(const TArray<FString>& Args, int32 Index)
	{
		return Args.IsValidIndex(Index) ? FGameplayTag::RequestGameplayTag(FName(*Args[Index]), false) : FGameplayTag();
	}

	static FAutoConsoleCommandWithWorldAndArgs ListCommand(
		TEXT("passage.list"),
		TEXT("Lists the loaded passages, their state, and the seal orders."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UPassageSubsystem* Passages = GetSubsystem(World);
			if (!Passages)
			{
				return;
			}
			for (const APassageBase* Passage : Passages->GetPassages())
			{
				UE_LOG(LogPassages, Display, TEXT("%s  [%s]  zone %s floor %d  passable %d  powered %d"),
					*Passage->GetPersistentId().ToString(), *UEnum::GetValueAsString(Passage->GetPassageKind()),
					*Passage->Zone.ToString(), Passage->Floor, Passage->IsPassable() ? 1 : 0, Passage->IsPowered() ? 1 : 0);
			}
			for (const FPassageSeal& Seal : Passages->GetSeals())
			{
				UE_LOG(LogPassages, Display, TEXT("Seal: zone %s floor %d reason %s"), *Seal.Zone.ToString(), Seal.Floor, *Seal.Reason.ToString());
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs SealCommand(
		TEXT("passage.seal"),
		TEXT("passage.seal [Zone] [Floor]: closes the bulkheads of a zone (none = everywhere)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPassageSubsystem* Passages = GetSubsystem(World))
			{
				const int32 InFloor = Args.IsValidIndex(1) ? FCString::Atoi(*Args[1]) : -1;
				Passages->SealZone(TagFromArg(Args, 0), InFloor, FGameplayTag());
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs UnsealCommand(
		TEXT("passage.unseal"),
		TEXT("passage.unseal: lifts the manual seal orders (given by passage.seal or scripts)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPassageSubsystem* Passages = GetSubsystem(World))
			{
				Passages->ClearSeals(PassagesTags::Passage_Seal_Manual);
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs OpenCommand(
		TEXT("passage.open"),
		TEXT("passage.open <PassageId or LinkTag>: opens hatches for good."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UPassageSubsystem* Passages = GetSubsystem(World);
			if (!Passages || !Args.IsValidIndex(0))
			{
				return;
			}
			const FName Id(*Args[0]);
			Passages->MarkOpened(Id);
			Passages->OpenPassages(TagFromArg(Args, 0), Id, false);
		}));
}
