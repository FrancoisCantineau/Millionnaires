#include "NeedsNoise.h"

#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "NeedComponent.h"
#include "NeedsTags.h"
#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Need_Growl, "Event.Need.Growl", "A hungry stomach is heard. Magnitude: loudness.");

namespace NeedsNoisePrivate
{
	constexpr float CheckSeconds = 2.f;
}

UNeedsNoiseSettings::UNeedsNoiseSettings()
{
	FNeedNoise Famished;
	Famished.StageTag = TAG_Need_Hunger_Famished;
	Noises.Add(Famished);

	FNeedNoise Starving;
	Starving.StageTag = TAG_Need_Hunger_Starving;
	Starving.Interval = FVector2D(25.f, 60.f);
	Starving.Loudness = 0.55f;
	Noises.Add(Starving);
}

bool UNeedsNoiseSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UNeedsNoiseSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(CheckTimer, this, &UNeedsNoiseSubsystem::Check, NeedsNoisePrivate::CheckSeconds, /*bLoop*/ true);
}

void UNeedsNoiseSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimer);
	}
	Super::Deinitialize();
}

void UNeedsNoiseSubsystem::Check()
{
	const APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const FNeedNoise* Noise = nullptr;
	if (Pawn)
	{
		TInlineComponentArray<UNeedComponent*> Needs(Pawn);
		for (const FNeedNoise& Candidate : GetDefault<UNeedsNoiseSettings>()->Noises)
		{
			for (const UNeedComponent* Need : Needs)
			{
				if (Candidate.StageTag.IsValid() && Need->IsInStage(Candidate.StageTag) && (!Noise || Candidate.Loudness > Noise->Loudness))
				{
					Noise = &Candidate;
				}
			}
		}
	}
	if (!Noise)
	{
		CurrentStage = FGameplayTag();
		return;
	}
	if (Noise->StageTag != CurrentStage)
	{
		CurrentStage = Noise->StageTag;
		SecondsLeft = FMath::FRandRange(Noise->Interval.X, Noise->Interval.Y);
		return;
	}
	SecondsLeft -= NeedsNoisePrivate::CheckSeconds;
	if (SecondsLeft > 0.f)
	{
		return;
	}
	SecondsLeft = FMath::FRandRange(Noise->Interval.X, Noise->Interval.Y);
	UAISense_Hearing::ReportNoiseEvent(this, Pawn->GetActorLocation(), Noise->Loudness, Pawn, 0.f, TEXT("Stomach"));
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(Pawn))
	{
		Bus->PublishEventWithDetails(TAG_Event_Need_Growl, Pawn, FGameplayTagContainer(), Noise->Loudness, NAME_None, Pawn);
	}
}
