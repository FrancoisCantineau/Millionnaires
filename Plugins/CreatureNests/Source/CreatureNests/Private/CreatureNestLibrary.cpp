#include "CreatureNestLibrary.h"

#include "CreatureNestActor.h"
#include "CreatureNestSubsystem.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"

int32 UCreatureNestLibrary::DamageNestsInRadius(const UObject* WorldContextObject, FVector Origin, float Radius, float Amount, FGameplayTag DamageKind,
	AActor* Instigator, bool bFalloff, bool bNeedSight)
{
	UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(WorldContextObject);
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!Nests || !World || Radius <= 0.f || Amount <= 0.f)
	{
		return 0;
	}
	int32 Hits = 0;
	for (ACreatureNestActor* Nest : Nests->GetNestActorsInRadius(Origin, Radius))
	{
		const FVector Point = Nest->GetSensePoint();
		if (bNeedSight)
		{
			FCollisionQueryParams Params(SCENE_QUERY_STAT(NestHazardSight), false, Instigator);
			Params.AddIgnoredActor(Nest);
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Origin, Point, ECC_Visibility, Params))
			{
				continue;
			}
		}
		const float Alpha = bFalloff ? FMath::Clamp(FVector::Dist(Origin, Nest->GetActorLocation()) / Radius, 0.f, 1.f) : 0.f;
		const float Damage = Amount * FMath::Lerp(1.f, 0.25f, Alpha);
		// Hits on a nest dying from an earlier hit of this loop are ignored by the subsystem.
		Nests->DamageNest(Nest->GetNestId(), Damage, DamageKind, Instigator, Point);
		++Hits;
	}
	return Hits;
}
