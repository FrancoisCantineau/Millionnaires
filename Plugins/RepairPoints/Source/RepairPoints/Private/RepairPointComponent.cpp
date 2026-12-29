#include "RepairPointComponent.h"

#include "RepairPointsSubsystem.h"
#include "RepairPointsTags.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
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
	ApplyRecipe();
	if (bStartsBroken)
	{
		SetNeeded(RepairPointsPrivate::StartsBrokenSource, true);
	}
	if (URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
	{
		Points->RegisterPoint(this);
	}
}

void URepairPointComponent::ApplyRecipe()
{
	if (!Recipe)
	{
		if (const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this))
		{
			Recipe = Points->FindRecipe(RepairTag);
		}
	}
	if (!Recipe)
	{
		return;
	}
	if (RepairPrompt.IsEmpty())
	{
		RepairPrompt = Recipe->Prompt;
	}
	RepairSeconds = Recipe->RepairSeconds;
	NoiseLoudness = Recipe->NoiseLoudness;
	Parts = Recipe->Parts;
	bMakeshiftAllowed = Recipe->bMakeshiftAllowed;
	MakeshiftTimeFactor = Recipe->MakeshiftTimeFactor;
	HoldGroup = Recipe->HoldGroup;
	HoldSeconds = Recipe->HoldSeconds;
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
		SetHoldLeft(0.f);
		SetComponentTickEnabled(false);
	}
	Progress01 = 0.f;
	bPartsPaid = false;
	OnBrokenChanged.Broadcast(IsBroken());
}

FRepairWorkState URepairPointComponent::GetWorkState() const
{
	FRepairWorkState State;
	State.Progress01 = Progress01;
	State.bPartsPaid = bPartsPaid;
	State.HoldLeft = HoldLeft;
	State.bStartNeeded = NeededBy.Contains(RepairPointsPrivate::StartsBrokenSource);
	return State;
}

void URepairPointComponent::RestoreStartNeeded(bool bNeeded)
{
	if (bStartsBroken)
	{
		SetNeeded(RepairPointsPrivate::StartsBrokenSource, bNeeded);
	}
}

void URepairPointComponent::RestoreWork(const FRepairWorkState& State)
{
	if (!IsBroken())
	{
		return;
	}
	StopRepair();
	Progress01 = FMath::Clamp(State.Progress01, 0.f, 1.f);
	bPartsPaid = State.bPartsPaid;
	SetHoldLeft(State.HoldLeft);
	SetComponentTickEnabled(IsHeld() || (ProgressLossPerSecond > 0.f && Progress01 > 0.f));
	OnRepairProgress.Broadcast(false, Progress01);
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
	if (!IsBroken() || IsHeld())
	{
		return FText::GetEmpty(); // nothing to do: no prompt
	}
	if (IsRepairing())
	{
		return GameText::Get(TEXT("Repair.Prompt.Stop"), LOCTEXT("PromptStop", "Stop"));
	}
	const FText Prompt = RepairPrompt.IsEmpty() ? GameText::Get(TEXT("Repair.Prompt.Start"), LOCTEXT("PromptStart", "Repair")) : RepairPrompt;
	const int32 Percent = FMath::FloorToInt(Progress01 * 100.f);
	const FText Line = Percent > 0
		? FText::Format(GameText::Get(TEXT("Repair.Prompt.Resume"), LOCTEXT("PromptResume", "{0} ({1}%)")), Prompt, FText::AsNumber(Percent))
		: Prompt;

	const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this);
	if (Parts.IsEmpty() || bPartsPaid || !Points || !Points->ArePartsCounted())
	{
		return Line;
	}
	// The contract does not say who looks: the local player.
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	const APawn* Player = Controller ? Controller->GetPawn() : nullptr;
	const bool bHasAll = Points->HasParts(Player, Parts);
	TArray<FText> Names;
	for (const FRepairPart& Part : Parts)
	{
		const int32 Missing = bHasAll ? Part.Count : Part.Count - Points->GetPartCount(Player, Part);
		if (Missing > 0)
		{
			Names.Add(FText::Format(GameText::Get(TEXT("Repair.Part"), LOCTEXT("Part", "{0} x {1}")), FText::AsNumber(Missing), Part.Name));
		}
	}
	const FText List = FText::Join(LOCTEXT("PartSeparator", ", "), Names);
	if (bHasAll)
	{
		return FText::Format(GameText::Get(TEXT("Repair.Prompt.WithParts"), LOCTEXT("PromptWithParts", "{0} [{1}]")), Line, List);
	}
	return bMakeshiftAllowed
		? FText::Format(GameText::Get(TEXT("Repair.Prompt.Makeshift"), LOCTEXT("PromptMakeshift", "{0}: patch it up, it won't last [missing: {1}]")), Line, List)
		: FText::Format(GameText::Get(TEXT("Repair.Prompt.Missing"), LOCTEXT("PromptMissing", "{0} [missing: {1}]")), Line, List);
}

bool URepairPointComponent::WorkerHasParts(const AActor* InWorker) const
{
	const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this);
	return Parts.IsEmpty() || bPartsPaid || !Points || Points->HasParts(InWorker, Parts);
}

bool URepairPointComponent::StartRepair(AActor* InWorker)
{
	if (!InWorker || !IsBroken() || IsHeld())
	{
		return false;
	}
	bMakeshift = !WorkerHasParts(InWorker);
	if (bMakeshift && !bMakeshiftAllowed)
	{
		return false;
	}
	Worker = InWorker;
	const APawn* WorkerPawn = Cast<APawn>(InWorker);
	bWorkerWasControlled = WorkerPawn && WorkerPawn->GetController();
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
	if (!IsBroken() || IsHeld())
	{
		return;
	}
	// The parts go in at the end: letting go halfway costs none. A script (no worker) needs none.
	URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this);
	bMakeshift = false;
	if (InWorker && Points && !bPartsPaid && !Parts.IsEmpty())
	{
		bPartsPaid = Points->UseParts(InWorker, Parts);
		bMakeshift = !bPartsPaid;
		if (bMakeshift && !bMakeshiftAllowed)
		{
			StopRepair(); // the parts were dropped on the way
			return;
		}
	}

	TArray<URepairPointComponent*> Others;
	if (HoldSeconds > 0.f && !IsGroupHolding(Others))
	{
		Worker.Reset();
		StopLoop();
		Progress01 = 1.f;
		OnRepairProgress.Broadcast(false, 1.f);
		SetHoldLeft(HoldSeconds);
		SetComponentTickEnabled(true);
		Publish(RepairPointsTags::Event_Repair_Held, InWorker);
		return;
	}
	// The last one: they all count now.
	TArray<TWeakObjectPtr<URepairPointComponent>> Group;
	Group.Add(this);
	for (URepairPointComponent* Other : Others)
	{
		Group.Add(Other);
	}
	for (const TWeakObjectPtr<URepairPointComponent>& Point : Group)
	{
		if (Point.IsValid() && Point->IsBroken()) // a listener may have ended it already
		{
			Point->CompleteRepair(InWorker);
		}
	}
}

bool URepairPointComponent::IsGroupHolding(TArray<URepairPointComponent*>& OutOthers) const
{
	const URepairPointsSubsystem* Points = URepairPointsSubsystem::Get(this);
	if (!HoldGroup.IsValid() || !Points)
	{
		return true;
	}
	for (URepairPointComponent* Point : Points->GetPoints())
	{
		if (Point == this || Point->HoldGroup != HoldGroup || !Point->IsBroken())
		{
			continue;
		}
		if (!Point->IsHeld())
		{
			return false;
		}
		OutOthers.Add(Point);
	}
	return true;
}

void URepairPointComponent::SetHoldLeft(float Seconds)
{
	const bool bWasHeld = IsHeld();
	HoldLeft = FMath::Max(0.f, Seconds);
	if (bWasHeld != IsHeld())
	{
		OnHeldChanged.Broadcast(IsHeld());
	}
}

void URepairPointComponent::CompleteRepair(AActor* InWorker)
{
	const bool bWasMakeshift = bMakeshift;
	Worker.Reset();
	StopLoop();
	SetHoldLeft(0.f);
	SetComponentTickEnabled(false);
	Progress01 = 0.f;
	bMakeshift = false;
	bPartsPaid = false;
	NeededBy.Reset();

	// Before Done: whoever closes the job must know it will not last.
	if (bWasMakeshift)
	{
		Publish(RepairPointsTags::Event_Repair_Makeshift, InWorker);
	}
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

	if (IsHeld())
	{
		SetHoldLeft(HoldLeft - DeltaTime);
		if (!IsHeld())
		{
			Progress01 = 0.f;
			SetComponentTickEnabled(false);
			Publish(RepairPointsTags::Event_Repair_Slipped, nullptr);
		}
		return;
	}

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
	// Down for good: the body stays there, another crew member has taken over.
	const APawn* HandsPawn = Cast<APawn>(Hands);
	const bool bLeftBehind = bWorkerWasControlled && HandsPawn && !HandsPawn->GetController();
	if (Away > Reach || bLeftBehind)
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

	const URepairPointsSubsystem* Repairs = URepairPointsSubsystem::Get(this);
	const float WorkSpeed = Repairs ? Repairs->GetWorkSpeed(Hands) : 1.f;
	Progress01 = FMath::Min(1.f, Progress01 + DeltaTime * WorkSpeed / FMath::Max(0.1f, RepairSeconds * (bMakeshift ? FMath::Max(1.f, MakeshiftTimeFactor) : 1.f)));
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
