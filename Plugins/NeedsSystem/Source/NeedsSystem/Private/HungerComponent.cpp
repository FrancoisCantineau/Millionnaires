#include "HungerComponent.h"

#include "NeedsSystemModule.h"
#include "NeedsTags.h"
#include "Text/GameTextSettings.h"

UHungerComponent::UHungerComponent()
{
	NeedTag = TAG_Need_Hunger;
	DisplayName = GameText::Get(TEXT("HUD.Need.Hunger"), NSLOCTEXT("Needs", "Hunger", "Hunger"));
	DecayPerGameHour = 2.f;

	FNeedStage Hungry;
	Hungry.StageTag = TAG_Need_Hunger_Hungry;
	Hungry.DisplayName = GameText::Get(TEXT("HUD.NeedStage.Hungry"), NSLOCTEXT("Needs", "Hungry", "Hungry"));
	Hungry.BelowRatio = 0.5f;
	Stages.Add(Hungry);

	FNeedStage Famished;
	Famished.StageTag = TAG_Need_Hunger_Famished;
	Famished.DisplayName = GameText::Get(TEXT("HUD.NeedStage.Famished"), NSLOCTEXT("Needs", "Famished", "Famished"));
	Famished.BelowRatio = 0.2f;
	Stages.Add(Famished);

	FNeedStage Starving;
	Starving.StageTag = TAG_Need_Hunger_Starving;
	Starving.DisplayName = GameText::Get(TEXT("HUD.NeedStage.Starving"), NSLOCTEXT("Needs", "Starving", "Starving"));
	Starving.BelowRatio = 0.f;
	Stages.Add(Starving);
}

void UHungerComponent::BeginPlay()
{
	Super::BeginPlay();
	bIsStarving = GetValue() <= StarvingThreshold;
	OnSatietyChanged.Broadcast(GetValue(), GetMaxValue());
}

void UHungerComponent::HandleValueChanged()
{
	OnSatietyChanged.Broadcast(GetValue(), GetMaxValue());
	UpdateStarving();
}

void UHungerComponent::UpdateStarving()
{
	const bool bNowStarving = GetValue() <= StarvingThreshold;
	if (bNowStarving != bIsStarving)
	{
		bIsStarving = bNowStarving;
		UE_LOG(LogNeeds, Log, TEXT("[Hunger] '%s' starving=%d"), *GetNameSafe(GetOwner()), bIsStarving ? 1 : 0);
		OnStarvingChanged.Broadcast(bIsStarving);
	}
}
