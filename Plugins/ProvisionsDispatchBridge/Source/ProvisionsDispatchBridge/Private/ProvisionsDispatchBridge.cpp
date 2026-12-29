#include "ProvisionsDispatchBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Dispatch/Core/DispatchTags.h"
#include "ProvisionsSettings.h"
#include "ProvisionsSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "ProvisionsDispatchBridge"

namespace ProvisionsDispatchBridgePrivate
{
	const FName Source(TEXT("Provisions"));
}

void UProvisionsDispatchBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UProvisionsSubsystem* Food = Collection.InitializeDependency<UProvisionsSubsystem>();
	UDispatchSubsystem* Dispatch = Collection.InitializeDependency<UDispatchSubsystem>();
	Super::Initialize(Collection);

	Provisions = Food;
	BoundDispatch = Dispatch;
	if (!Food || !Dispatch)
	{
		return;
	}
	Food->OnRationsChanged.AddDynamic(this, &UProvisionsDispatchBridge::HandleRationsChanged);
	Food->OnCrewHungerChanged.AddDynamic(this, &UProvisionsDispatchBridge::HandleHungerChanged);
	Food->OnRestored.AddDynamic(this, &UProvisionsDispatchBridge::HandleRestored);
	SpoilHandle = Food->OnSpoilStep.AddUObject(this, &UProvisionsDispatchBridge::HandleSpoilStep);
	Dispatch->OnUpkeepApplied.AddDynamic(this, &UProvisionsDispatchBridge::HandleUpkeep);

	TWeakObjectPtr<UDispatchSubsystem> WeakDispatch(Dispatch);
	Food->StockQuery.BindWeakLambda(this, [WeakDispatch](FGameplayTag Resource)
	{
		return WeakDispatch.IsValid() ? WeakDispatch->GetStockpileAmount(Resource) : -1.f;
	});
	Food->DaysLeftQuery.BindWeakLambda(this, [WeakDispatch]()
	{
		return WeakDispatch.IsValid() ? WeakDispatch->GetDaysOfSupply(UProvisionsSettings::Get()->FoodResource) : -1.f;
	});
	RefreshModifiers();
}

void UProvisionsDispatchBridge::Deinitialize()
{
	if (UProvisionsSubsystem* Food = Provisions.Get())
	{
		Food->OnRationsChanged.RemoveDynamic(this, &UProvisionsDispatchBridge::HandleRationsChanged);
		Food->OnCrewHungerChanged.RemoveDynamic(this, &UProvisionsDispatchBridge::HandleHungerChanged);
		Food->OnRestored.RemoveDynamic(this, &UProvisionsDispatchBridge::HandleRestored);
		Food->OnSpoilStep.Remove(SpoilHandle);
		Food->StockQuery.Unbind();
		Food->DaysLeftQuery.Unbind();
	}
	if (UDispatchSubsystem* Dispatch = BoundDispatch.Get())
	{
		Dispatch->OnUpkeepApplied.RemoveDynamic(this, &UProvisionsDispatchBridge::HandleUpkeep);
		Dispatch->SetUpkeepMultiplier(ProvisionsDispatchBridgePrivate::Source, UProvisionsSettings::Get()->FoodResource, 1.f);
		Dispatch->SetCrewSuccessModifier(ProvisionsDispatchBridgePrivate::Source, 0.f, FText::GetEmpty());
	}
	Provisions.Reset();
	BoundDispatch.Reset();
	Super::Deinitialize();
}

void UProvisionsDispatchBridge::HandleRationsChanged(ERationLevel /*NewLevel*/)
{
	RefreshModifiers();
}

void UProvisionsDispatchBridge::HandleHungerChanged(float /*Hunger01*/, ECrewHungerStage /*Stage*/)
{
	RefreshModifiers();
}

void UProvisionsDispatchBridge::HandleRestored()
{
	SpoiledSinceLog = 0.f;
	RefreshModifiers();
}

void UProvisionsDispatchBridge::RefreshModifiers()
{
	const UProvisionsSubsystem* Food = Provisions.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Food || !Dispatch)
	{
		return;
	}
	Dispatch->SetUpkeepMultiplier(ProvisionsDispatchBridgePrivate::Source, UProvisionsSettings::Get()->FoodResource, UProvisionsSubsystem::GetPortion(Food->GetRations()));
	Dispatch->SetCrewSuccessModifier(ProvisionsDispatchBridgePrivate::Source,
		-GetDefault<UProvisionsDispatchSettings>()->SuccessLossStarved * Food->GetCrewHunger01(),
		GameText::Get(TEXT("ProvisionsDispatch.Term"), LOCTEXT("Term", "Hunger")));
}

void UProvisionsDispatchBridge::HandleUpkeep(FGameplayTag Resource, float FullNeed, float Got)
{
	UProvisionsSubsystem* Food = Provisions.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	const FGameplayTag FoodTag = UProvisionsSettings::Get()->FoodResource;
	if (!Food || !Dispatch || !FoodTag.IsValid() || FullNeed <= 0.f || !Resource.MatchesTag(FoodTag))
	{
		return;
	}
	const float Eaten = Got / FullNeed;
	Food->ReportDay(Eaten);

	const UProvisionsDispatchSettings* Settings = GetDefault<UProvisionsDispatchSettings>();
	float Stress = Settings->StressPerDayStarved * Food->GetCrewHunger01();
	if (Eaten >= UProvisionsSettings::Get()->EnoughPortion && Settings->TreatResource.IsValid() && Dispatch->GetStockpileAmount(Settings->TreatResource) >= 1.f)
	{
		Stress -= Settings->TreatStressRelief;
	}
	// Those out on a mission feel it too: every member, not only the ones on board.
	for (const FDispatchAgentState& Agent : Dispatch->GetCrew())
	{
		if (Agent.IsInCrew() && !FMath::IsNearlyZero(Stress))
		{
			Dispatch->AddAgentStress(Agent.AgentId, Stress);
		}
	}
}

void UProvisionsDispatchBridge::HandleSpoilStep(float Days)
{
	UProvisionsSubsystem* Food = Provisions.Get();
	UDispatchSubsystem* Dispatch = BoundDispatch.Get();
	if (!Food || !Dispatch)
	{
		return;
	}
	const bool bCold = Food->IsCold(GetDefault<UProvisionsDispatchSettings>()->StoreZone);
	for (const TPair<FGameplayTag, float>& Pair : Dispatch->GetStockpile())
	{
		FGameplayTag Becomes;
		float Units = 0.f;
		const float Lost = Food->GetSpoiled(Pair.Key, Pair.Value, bCold, Days, Becomes, Units);
		if (Lost <= 0.f)
		{
			continue;
		}
		Dispatch->TakeFromStockpile(Pair.Key, Lost);
		if (Units > 0.f)
		{
			Dispatch->AddToStockpile(Becomes, Units);
		}
		Food->ReportSpoiled(Pair.Key, Lost);
		SpoiledSinceLog += Lost;
	}
	if (SpoiledSinceLog >= 1.f)
	{
		const int32 Units = FMath::FloorToInt(SpoiledSinceLog);
		SpoiledSinceLog -= Units;
		Dispatch->AddLog(FGuid(), NAME_None, FText::Format(GameText::Get(TEXT("ProvisionsDispatch.Log.Spoiled"),
			LOCTEXT("Log.Spoiled", "Stores: {0} ration(s) went bad.")), FText::AsNumber(Units)), DispatchTags::Log_System);
	}
}

#undef LOCTEXT_NAMESPACE
