#include "CreatureNestsLightSenseBridge.h"

#include "CreatureNestActor.h"
#include "CreatureNestDefinition.h"
#include "CreatureNestSubsystem.h"
#include "CreatureNestsTags.h"
#include "LightSenseSubsystem.h"

#include "Engine/World.h"
#include "TimerManager.h"

namespace CreatureNestsLightSenseBridgePrivate
{
	const FName GrowthSource(TEXT("LightSense"));
}

bool UCreatureNestsLightSenseBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCreatureNestsLightSenseBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(MeasureTimer, FTimerDelegate::CreateUObject(this, &UCreatureNestsLightSenseBridge::Measure),
		FMath::Max(Interval, 0.1f), true);
}

void UCreatureNestsLightSenseBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MeasureTimer);
		if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(World))
		{
			for (const FGuid& Id : SlowedNests)
			{
				Nests->SetNestGrowthModifier(Id, CreatureNestsLightSenseBridgePrivate::GrowthSource, 1.f);
			}
		}
	}
	SlowedNests.Reset();
	Super::Deinitialize();
}

void UCreatureNestsLightSenseBridge::Measure()
{
	UWorld* World = GetWorld();
	UCreatureNestSubsystem* Nests = World ? UCreatureNestSubsystem::Get(World) : nullptr;
	const ULightSenseSubsystem* Light = World ? World->GetSubsystem<ULightSenseSubsystem>() : nullptr;
	if (!Nests || !Light)
	{
		return;
	}
	const float Step = FMath::Max(Interval, 0.1f);
	TSet<FGuid> Slowed;
	for (ACreatureNestActor* Nest : Nests->GetNestActors())
	{
		const UCreatureNestDefinition* Definition = Nest ? Nest->GetDefinition() : nullptr;
		if (!Definition || Definition->LightHarmLux <= 0.f)
		{
			continue;
		}
		const TArray<const AActor*> Ignored = { Nest };
		const float Lux = Light->SampleLocation(Nest->GetSensePoint(), Ignored).Illuminance * LuxScale;
		const FGuid Id = Nest->GetNestId();
		if (Lux < Definition->LightHarmLux)
		{
			continue;
		}
		Slowed.Add(Id);
		Nests->SetNestGrowthModifier(Id, CreatureNestsLightSenseBridgePrivate::GrowthSource, Definition->LitGrowthMultiplier);
		const float Ratio = FMath::Min(Lux / Definition->LightHarmLux, MaxLightRatio);
		// May kill it: the actor is not used after this call.
		Nests->DamageNest(Id, Definition->LightDamagePerSecond * Ratio * Step, CreatureNestsTags::Damage_Light, nullptr, Nest->GetSensePoint());
	}
	for (const FGuid& Id : SlowedNests)
	{
		if (!Slowed.Contains(Id))
		{
			Nests->SetNestGrowthModifier(Id, CreatureNestsLightSenseBridgePrivate::GrowthSource, 1.f);
		}
	}
	SlowedNests = MoveTemp(Slowed);
}
