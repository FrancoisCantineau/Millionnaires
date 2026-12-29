#include "PacingCreatureBridge.h"

#include "Director/CreatureDirectorSubsystem.h"
#include "Engine/World.h"
#include "PacingDirectorSubsystem.h"

namespace PacingCreatureBridgePrivate
{
	const FName Source(TEXT("Pacing"));
	/** Every change is told to all creatures: by steps, not every frame. */
	constexpr float Step = 0.05f;
}

bool UPacingCreatureBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPacingCreatureBridge::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPacingCreatureBridge, STATGROUP_Tickables);
}

void UPacingCreatureBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPacingDirectorSubsystem* Pacing = Collection.InitializeDependency<UPacingDirectorSubsystem>();
	Super::Initialize(Collection);
	if (Pacing)
	{
		Director = Pacing;
		NudgeHandle = Pacing->OnNudge.AddUObject(this, &UPacingCreatureBridge::HandleNudge);
	}
}

void UPacingCreatureBridge::Deinitialize()
{
	if (UPacingDirectorSubsystem* Pacing = Director.Get())
	{
		Pacing->OnNudge.Remove(NudgeHandle);
	}
	Director.Reset();
	Super::Deinitialize();
}

void UPacingCreatureBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UPacingDirectorSubsystem* Pacing = Director.Get();
	UCreatureDirectorSubsystem* Creatures = UCreatureDirectorSubsystem::Get(GetWorld());
	if (!Pacing || !Creatures)
	{
		return;
	}
	NudgeLeft = Pacing->GetPhase() == EPacingPhase::Rising ? FMath::Max(0.f, NudgeLeft - DeltaTime) : 0.f;
	const float Wanted = !Pacing->IsEnabled() ? 0.f : RiseBoost * Pacing->GetRise01() + (NudgeLeft > 0.f ? NudgeBoost : 0.f) - StrainRelief * Pacing->GetStrain();
	const float Stepped = FMath::RoundToFloat(Wanted / PacingCreatureBridgePrivate::Step) * PacingCreatureBridgePrivate::Step;
	if (!FMath::IsNearlyEqual(Stepped, Applied))
	{
		Applied = Stepped;
		Creatures->SetAggressionBoost(PacingCreatureBridgePrivate::Source, Applied);
	}
}

void UPacingCreatureBridge::HandleNudge(int32 Level, bool& bHandled)
{
	// Not "handled": bolder creatures may still do nothing, a sound is welcome too.
	const UPacingDirectorSubsystem* Pacing = Director.Get();
	if (Level >= NudgeFromLevel && Pacing && !Pacing->IsInRefuge())
	{
		NudgeLeft = NudgeBoostSeconds;
	}
}
