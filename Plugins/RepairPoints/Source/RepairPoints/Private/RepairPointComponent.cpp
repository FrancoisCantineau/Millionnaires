#include "RepairPointComponent.h"

#include "RepairPointsSubsystem.h"
#include "RepairPointsTags.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "RepairPoints"

namespace RepairPointsPrivate
{
	static const FName StartsBrokenSource(TEXT("StartsBroken"));
}

URepairPointComponent::URepairPointComponent()
{
	InitBoxExtent(FVector(20.f, 40.f, 60.f));
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);

	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void URepairPointComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bStartsBroken)
	{
		SetNeeded(RepairPointsPrivate::StartsBrokenSource, true);
	}
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->RegisterPoint(this);
	}
}

void URepairPointComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Worker.Reset();
	StopLoop();
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->UnregisterPoint(this);
	}
	Super::EndPlay(EndPlayReason);
}

void URepairPointComponent::SetNeeded(FName Source, bool bNeeded)
{
	const bool bWasBroken = IsBroken();
	if (bNeeded)
	{
		NeededBy.Add(Source);
	}
	else
	{
		NeededBy.Remove(Source);
	}
	if (bWasBroken == IsBroken())
	{
		return;
	}
	if (!IsBroken())
	{
		// Fixed another way (a Dispatch team): nothing left to do here.
		StopRepair();
		SetComponentTickEnabled(false);
	}
	Progress01 = 0.f;
	OnBrokenChanged.Broadcast(IsBroken());
}

void URepairPointComponent::Interact_Implementation(AActor* Interactor)
{
	if (IsRepairing())
	{
		StopRepair();
	}
	else
	{
		StartRepair(Interactor);
	}
}

FText URepairPointComponent::GetInteractionDisplayName_Implementation() const
{
	if (!IsBroken())
	{
		return FText::GetEmpty(); // nothing to do: no prompt
	}
	if (IsRepairing())
	{
		return GameText::Get(TEXT("Repair.Prompt.Stop"), LOCTEXT("PromptStop", "Stop"));
	}
	const FText Prompt = RepairPrompt.IsEmpty() ? GameText::Get(TEXT("Repair.Prompt.Start"), LOCTEXT("PromptStart", "Repair")) : RepairPrompt;
	const int32 Percent = FMath::FloorToInt(Progress01 * 100.f);
	return Percent > 0
		? FText::Format(GameText::Get(TEXT("Repair.Prompt.Resume"), LOCTEXT("PromptResume", "{0} ({1}%)")), Prompt, FText::AsNumber(Percent))
		: Prompt;
}

bool URepairPointComponent::StartRepair(AActor* InWorker)
{
	if (!InWorker || !IsBroken())
	{
		return false;
	}
	Worker = InWorker;
	NoiseCountdown = 0.f;
	SetComponentTickEnabled(true);
	StopLoop();
	if (WorkLoopSound)
	{
		LoopAudio = UGameplayStatics::SpawnSoundAttached(WorkLoopSound, this);
	}
	Publish(RepairPointsTags::Event_Repair_Started, InWorker);
	OnRepairProgress.Broadcast(true, Progress01);
	return true;
}

void URepairPointComponent::StopRepair()
{
	AActor* Stopped = Worker.Get();
	Worker.Reset();
	StopLoop();
	SetComponentTickEnabled(ProgressLossPerSecond > 0.f && Progress01 > 0.f);
	if (Stopped)
	{
		Publish(RepairPointsTags::Event_Repair_Paused, Stopped);
		OnRepairProgress.Broadcast(false, Progress01);
	}
}

void URepairPointComponent::FinishRepair(AActor* InWorker)
{
	if (!IsBroken())
	{
		return;
	}
	Worker.Reset();
	StopLoop();
	SetComponentTickEnabled(false);
	Progress01 = 0.f;
	NeededBy.Reset();

	if (DoneSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DoneSound, GetComponentLocation());
	}
	OnRepairProgress.Broadcast(false, 1.f);
	OnBrokenChanged.Broadcast(false);
	OnRepaired.Broadcast(InWorker);
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->OnPointRepaired.Broadcast(this, InWorker);
	}
	Publish(RepairPointsTags::Event_Repair_Done, InWorker);
}

void URepairPointComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Hands = Worker.Get();
	if (!Hands)
	{
		// Nobody on it (or the worker is gone: died, destroyed).
		StopLoop();
		Progress01 = FMath::Max(0.f, Progress01 - ProgressLossPerSecond * DeltaTime);
		if (ProgressLossPerSecond <= 0.f || Progress01 <= 0.f)
		{
			SetComponentTickEnabled(false);
		}
		return;
	}

	FVector Closest;
	const float Distance = GetClosestPointOnCollision(Hands->GetActorLocation(), Closest);
	const float Away = Distance >= 0.f ? Distance : FVector::Dist(Hands->GetActorLocation(), GetComponentLocation());
	if (Away > Reach)
	{
		StopRepair();
		return;
	}

	// Metal on metal: whatever lives nearby hears it.
	NoiseCountdown -= DeltaTime;
	if (NoiseCountdown <= 0.f && NoiseLoudness > 0.f)
	{
		NoiseCountdown = NoiseInterval;
		UAISense_Hearing::ReportNoiseEvent(this, GetComponentLocation(), NoiseLoudness, Hands, 0.f, TEXT("Repair"));
	}

	Progress01 = FMath::Min(1.f, Progress01 + DeltaTime / FMath::Max(0.1f, RepairSeconds));
	if (Progress01 >= 1.f)
	{
		FinishRepair(Hands);
		return;
	}
	OnRepairProgress.Broadcast(true, Progress01);
}

void URepairPointComponent::StopLoop()
{
	if (LoopAudio)
	{
		LoopAudio->Stop();
		LoopAudio = nullptr;
	}
}

void URepairPointComponent::Publish(const FGameplayTag& EventTag, AActor* InWorker) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		FGameplayTagContainer Tags;
		for (const FGameplayTag& Tag : { RepairTag, ProblemTag, Zone })
		{
			if (Tag.IsValid())
			{
				Tags.AddTag(Tag);
			}
		}
		Bus->PublishEventWithDetails(EventTag, GetOwner(), Tags, EventTag == RepairPointsTags::Event_Repair_Done ? 1.f : Progress01, NAME_None, InWorker);
	}
}

#undef LOCTEXT_NAMESPACE
