#include "MissionShopBridge.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "ItemDefinition.h"
#include "MissionPaySettings.h"
#include "ShipMissionTags.h"
#include "TimerManager.h"
#include "WalletLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogMissionPay, Log, All);

bool UMissionShopBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionShopBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	SaveEntry.Start(*this, TEXT("MissionPay"));
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		TWeakObjectPtr<UMissionShopBridge> WeakThis(this);
		RewardHandle = Bus->SubscribeNative(TAG_Event_Mission_Reward, this, [WeakThis](const FEventContext& Context)
		{
			UMissionShopBridge* Self = WeakThis.Get();
			const int32 Money = FMath::RoundToInt(Context.Magnitude);
			if (Self && Money > 0)
			{
				Self->Unpaid += Money;
				Self->PayNow();
			}
		});
	}
}

void UMissionShopBridge::Deinitialize()
{
	SaveEntry.Stop();
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(TAG_Event_Mission_Reward, RewardHandle);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RetryTimer);
	}
	Super::Deinitialize();
}

FInstancedStruct UMissionShopBridge::CaptureState_Implementation() const
{
	FMissionPaySaveData Data;
	Data.Unpaid = Unpaid;
	return FInstancedStruct::Make(Data);
}

void UMissionShopBridge::RestoreState_Implementation(const FInstancedStruct& InState)
{
	const FMissionPaySaveData* Data = InState.GetPtr<FMissionPaySaveData>();
	UWorld* World = GetWorld();
	if (!Data || !World)
	{
		return;
	}
	Unpaid = Data->Unpaid;
	World->GetTimerManager().ClearTimer(RetryTimer);
	if (Unpaid > 0)
	{
		// Not now: the player's pockets may be restored after this.
		World->GetTimerManager().SetTimer(RetryTimer, FTimerDelegate::CreateUObject(this, &UMissionShopBridge::PayNow), 3.f, false);
	}
}

void UMissionShopBridge::PayNow()
{
	UWorld* World = GetWorld();
	UItemDefinition* Currency = GetDefault<UMissionPaySettings>()->CurrencyItem.LoadSynchronous();
	if (!World || Unpaid <= 0)
	{
		return;
	}
	const int32 UnitValue = UWalletLibrary::GetUnitValue(Currency, FGameplayTag());
	if (!Currency || UnitValue <= 0)
	{
		UE_LOG(LogMissionPay, Warning, TEXT("Mission reward of %d not paid: no Currency Item in Project Settings > Mission Pay."), Unpaid);
		Unpaid = 0;
		return;
	}
	const APlayerController* PC = World->GetFirstPlayerController();
	if (APawn* Pawn = PC ? PC->GetPawn() : nullptr)
	{
		Unpaid -= UWalletLibrary::Give(Pawn, Unpaid, Currency);
	}
	if (Unpaid < UnitValue)
	{
		Unpaid = 0; // less than one coin
		return;
	}
	World->GetTimerManager().SetTimer(RetryTimer, FTimerDelegate::CreateUObject(this, &UMissionShopBridge::PayNow), 3.f, false);
}
