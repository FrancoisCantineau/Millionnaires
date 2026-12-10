#include "ShopSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "StructUtils/InstancedStruct.h"

void UShopSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("Shops"), this);
	}
}

bool UShopSubsystem::FindKiosk(FName KioskId, FShopKioskState& OutState) const
{
	if (const FShopKioskState* Found = Kiosks.Find(KioskId))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

void UShopSubsystem::StoreKiosk(FName KioskId, const FShopKioskState& State)
{
	if (!KioskId.IsNone())
	{
		Kiosks.Add(KioskId, State);
	}
}

void UShopSubsystem::ResetAllKiosks()
{
	Kiosks.Reset();
	OnShopsRestored.Broadcast();
}

FInstancedStruct UShopSubsystem::CaptureState_Implementation() const
{
	FShopSaveData Data;
	Data.Kiosks = Kiosks;
	return FInstancedStruct::Make(Data);
}

void UShopSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FShopSaveData* Data = InState.GetPtr<FShopSaveData>())
	{
		Kiosks = Data->Kiosks;
		OnShopsRestored.Broadcast();
	}
}
