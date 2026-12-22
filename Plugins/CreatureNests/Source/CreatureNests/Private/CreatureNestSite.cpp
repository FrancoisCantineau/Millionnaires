#include "CreatureNestSite.h"

#include "CreatureNestActor.h"
#include "CreatureNestDefinition.h"
#include "CreatureNestSubsystem.h"
#include "CreatureNestsLog.h"

#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"

ACreatureNestSite::ACreatureNestSite()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite")))
	{
		Sprite->SetupAttachment(RootComponent);
		Sprite->bIsScreenSizeScaled = true;
	}
#endif
}

FName ACreatureNestSite::GetSiteId() const
{
	if (!SiteId.IsNone())
	{
		return SiteId;
	}
	if (CachedId.IsNone())
	{
		// Level package short name + actor name: stable for actors placed in a level.
		const ULevel* Level = GetLevel();
		const FString LevelName = Level && Level->GetOutermost() ? FPackageName::GetShortName(Level->GetOutermost()->GetName()) : TEXT("Level");
		CachedId = FName(*FString::Printf(TEXT("%s.%s"), *LevelName, *GetName()));
	}
	return CachedId;
}

FGameplayTag ACreatureNestSite::GetZone() const
{
	if (ZoneTag.IsValid())
	{
		return ZoneTag;
	}
	if (!bZoneResolved)
	{
		if (const UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
		{
			ResolvedZone = Nests->ResolveZoneAt(GetActorLocation());
			bZoneResolved = ResolvedZone.IsValid();
		}
	}
	return ResolvedZone;
}

bool ACreatureNestSite::AcceptsDefinition(const UCreatureNestDefinition* Definition) const
{
	if (!Definition)
	{
		return false;
	}
	return AcceptedKinds.IsEmpty() || (Definition->Kind.IsValid() && Definition->Kind.MatchesAny(AcceptedKinds));
}

FVector ACreatureNestSite::GetCreatureSpawnLocation() const
{
	return GetActorTransform().TransformPosition(CreatureSpawnOffset);
}

void ACreatureNestSite::BeginPlay()
{
	Super::BeginPlay();
	if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
	{
		Nests->RegisterSite(this);
	}
	else
	{
		UE_LOG(LogCreatureNests, Warning, TEXT("%s: no nest subsystem (is the CreatureNests plugin enabled?)."), *GetName());
	}
}

void ACreatureNestSite::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCreatureNestSubsystem* Nests = UCreatureNestSubsystem::Get(this))
	{
		Nests->UnregisterSite(this);
	}
	if (ACreatureNestActor* Actor = NestActor.Get())
	{
		Actor->Destroy();
	}
	NestActor.Reset();
	HostedNest.Invalidate();
	Super::EndPlay(EndPlayReason);
}

void ACreatureNestSite::ShowNest(const FCreatureNestState& Nest)
{
	UWorld* World = GetWorld();
	if (!World || !Nest.Definition)
	{
		return;
	}
	ACreatureNestActor* Actor = NestActor.Get();
	if (Actor && (HostedNest != Nest.Id || Actor->IsDying()))
	{
		if (!Actor->IsDying())
		{
			Actor->Destroy();
		}
		Actor = nullptr;
		NestActor.Reset();
	}
	HostedNest = Nest.Id;

	if (!Actor)
	{
		UClass* ActorClass = Nest.Definition->NestActorClass.IsNull() ? nullptr : Nest.Definition->NestActorClass.LoadSynchronous();
		if (!ActorClass)
		{
			ActorClass = ACreatureNestActor::StaticClass();
		}
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Actor = World->SpawnActor<ACreatureNestActor>(ActorClass, GetActorTransform(), Params);
		if (!Actor)
		{
			UE_LOG(LogCreatureNests, Warning, TEXT("%s: could not spawn the nest actor."), *GetName());
			return;
		}
		NestActor = Actor;
		Actor->InitNest(this, Nest);
	}
	Actor->ApplyState(Nest);
}

void ACreatureNestSite::ClearNest(bool bKilled, FGameplayTag DamageKind)
{
	if (ACreatureNestActor* Actor = NestActor.Get())
	{
		if (bKilled)
		{
			Actor->NotifyKilled(DamageKind); // plays its death, removes itself
		}
		else
		{
			Actor->Destroy();
		}
	}
	NestActor.Reset();
	HostedNest.Invalidate();
}
