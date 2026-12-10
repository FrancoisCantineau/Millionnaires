#include "NeedComponent.h"

#include "Event/GameplayEventBus.h"
#include "NeedsSystemModule.h"
#include "NeedsTags.h"
#include "Time/GameClockSubsystem.h"


namespace NeedsPrivate
{
	/** Used when the clock is missing: game hours from real seconds with the default 30-minute day. */
	constexpr double FallbackRealSecondsPerGameHour = 1800.0 / 24.0;
}

UNeedComponent::UNeedComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Needs move slowly: no need to update every frame.
	PrimaryComponentTick.TickInterval = 0.5f;
}

void UNeedComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!bRestoredFromSave)
	{
		Value = MaxValue * StartingRatio;
	}
	StageIndex = ComputeStageIndex();

	if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		LastGameTime = Clock->GetGameTimeSeconds();
		Clock->OnTimeRebased.AddDynamic(this, &UNeedComponent::HandleClockRebased);
	}
	OnValueChanged.Broadcast(Value, MaxValue);
}

void UNeedComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		Clock->OnTimeRebased.RemoveDynamic(this, &UNeedComponent::HandleClockRebased);
	}
	Super::EndPlay(EndPlayReason);
}

void UNeedComponent::HandleClockRebased(double Delta)
{
	// SetGameTime (a load) is not time lived by the character.
	if (const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		LastGameTime = Clock->GetGameTimeSeconds();
	}
}

void UNeedComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	double GameHours = 0.0;
	if (const UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
	{
		const double Now = Clock->GetGameTimeSeconds();
		if (LastGameTime >= 0.0 && Now > LastGameTime)
		{
			GameHours = (Now - LastGameTime) / FMath::Max(1.0, Clock->HoursToGameSeconds(1.f));
		}
		LastGameTime = Now;
	}
	else
	{
		GameHours = DeltaTime / NeedsPrivate::FallbackRealSecondsPerGameHour;
	}

	if (!bDecayPaused && GameHours > 0.0 && Value > 0.f)
	{
		const float Loss = static_cast<float>(GetCurrentDecayPerGameHour() * GameHours);
		if (Loss > 0.f)
		{
			AddValue(-Loss);
		}
	}
}

float UNeedComponent::AddValue(float Amount)
{
	const float Previous = Value;
	SetValue(Value + Amount);
	return Value - Previous;
}

void UNeedComponent::SetValue(float NewValue)
{
	const float Clamped = FMath::Clamp(NewValue, 0.f, MaxValue);
	if (FMath::IsNearlyEqual(Clamped, Value))
	{
		return;
	}
	Value = Clamped;
	HandleValueChanged();
	OnValueChanged.Broadcast(Value, MaxValue);
	UpdateStage(true);
}

int32 UNeedComponent::ComputeStageIndex() const
{
	const float Ratio = GetRatio();
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Stages.Num(); ++Index)
	{
		// <= with a small tolerance so that "BelowRatio 0" means "empty".
		if (Ratio <= Stages[Index].BelowRatio + KINDA_SMALL_NUMBER
			&& (Best == INDEX_NONE || Stages[Index].BelowRatio < Stages[Best].BelowRatio))
		{
			Best = Index;
		}
	}
	return Best;
}

void UNeedComponent::UpdateStage(bool bBroadcast)
{
	const int32 NewIndex = ComputeStageIndex();
	if (NewIndex == StageIndex)
	{
		return;
	}
	const FGameplayTag OldStage = GetStage();
	StageIndex = NewIndex;
	const FGameplayTag NewStage = GetStage();

	UE_LOG(LogNeeds, Log, TEXT("[Need] '%s' %s: %s -> %s (%.0f%%)"), *GetNameSafe(GetOwner()), *NeedTag.ToString(),
		*OldStage.ToString(), *NewStage.ToString(), GetRatio() * 100.f);

	if (!bBroadcast)
	{
		return;
	}
	HandleStageChanged(NewStage, OldStage);
	OnStageChanged.Broadcast(NewStage, OldStage);

	if (bPublishOnEventBus)
	{
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
		{
			FGameplayTagContainer Tags;
			if (NeedTag.IsValid())
			{
				Tags.AddTag(NeedTag);
			}
			if (NewStage.IsValid())
			{
				Tags.AddTag(NewStage);
			}
			Bus->PublishEventWithDetails(TAG_Event_Need_StageChanged, GetOwner(), Tags, GetRatio(), NeedTag.GetTagName());
		}
	}
}

FGameplayTag UNeedComponent::GetStage() const
{
	return Stages.IsValidIndex(StageIndex) ? Stages[StageIndex].StageTag : FGameplayTag();
}

FText UNeedComponent::GetStageDisplayName() const
{
	return Stages.IsValidIndex(StageIndex) ? Stages[StageIndex].DisplayName : FText::GetEmpty();
}

bool UNeedComponent::IsInStage(FGameplayTag StageTag) const
{
	const FGameplayTag Current = GetStage();
	return Current.IsValid() && StageTag.IsValid() && Current.MatchesTag(StageTag);
}

void UNeedComponent::SetDecayModifier(FName Source, float Multiplier)
{
	if (!Source.IsNone())
	{
		DecayModifiers.Add(Source, FMath::Max(0.f, Multiplier));
	}
}

void UNeedComponent::RemoveDecayModifier(FName Source)
{
	DecayModifiers.Remove(Source);
}

float UNeedComponent::GetDecayMultiplier() const
{
	float Multiplier = 1.f;
	for (const TPair<FName, float>& Pair : DecayModifiers)
	{
		Multiplier *= Pair.Value;
	}
	return Multiplier;
}

float UNeedComponent::GetCurrentDecayPerGameHour() const
{
	return bDecayPaused ? 0.f : DecayPerGameHour * GetDecayMultiplier();
}

float UNeedComponent::GetGameHoursUntilEmpty() const
{
	const float Rate = GetCurrentDecayPerGameHour();
	return Rate > 0.f ? Value / Rate : -1.f;
}

FInstancedStruct UNeedComponent::CaptureState_Implementation() const
{
	FNeedSaveData Data;
	Data.Value = Value;
	return FInstancedStruct::Make(Data);
}

void UNeedComponent::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FNeedSaveData* Data = InState.GetPtr<FNeedSaveData>())
	{
		bRestoredFromSave = true;
		if (HasBegunPlay())
		{
			SetValue(Data->Value);
		}
		else
		{
			Value = FMath::Clamp(Data->Value, 0.f, MaxValue);
		}
	}
}
