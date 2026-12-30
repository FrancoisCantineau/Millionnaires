#include "ApexCreatureAIBridge.h"

#include "ApexCreatureDefinition.h"
#include "ApexCreatureSubsystem.h"
#include "Behaviors/CreatureBehaviors_Core.h"
#include "Behaviors/CreatureBehaviors_Stalker.h"
#include "Combat/Damages/DamageStatic.h"
#include "CombatCoreTags.h"
#include "Core/GameplayEventContext.h"
#include "CreatureAITags.h"
#include "CreatureBrainComponent.h"
#include "CreatureSpotFinder.h"
#include "Director/CreatureDirectorSubsystem.h"
#include "Event/GameplayEventBus.h"
#include "FunctionLibrary/HealthLibrary.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffect.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace ApexCreatureAIBridgePrivate
{
	const FName Source(TEXT("ApexCreature"));
	constexpr float RefreshInterval = 0.5f;
	/** Far more than any body has: clamped to its maximum. */
	constexpr float FullHeal = 100000.f;
	/** A radial blast at its edge still does this share of its damage. */
	constexpr float EdgeShare = 0.25f;
}

bool UApexCreatureAIBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UApexCreatureAIBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UApexCreatureSubsystem* Subsystem = UApexCreatureSubsystem::Get(&InWorld);
	if (!Subsystem)
	{
		return;
	}
	Apex = Subsystem;
	PhaseHandle = Subsystem->OnPhaseChangedNative.AddUObject(this, &UApexCreatureAIBridge::HandlePhase);
	DamageHandle = UDamageStatic::OnDamageApplied.AddUObject(this, &UApexCreatureAIBridge::HandleDamage);

	TWeakObjectPtr<UApexCreatureAIBridge> WeakThis(this);
	Subsystem->SetAppearResolver([WeakThis](UWorld& World, APawn& Player, FVector& OutFeet)
	{
		const UApexCreatureAIBridge* Self = WeakThis.Get();
		return Self && Self->FindAppearSpot(World, Player, OutFeet);
	});
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		AttackHandle = Bus->SubscribeNative(CreatureAITags::Event_Threat_Attack, this, [WeakThis](const FEventContext& Context)
		{
			if (UApexCreatureAIBridge* Self = WeakThis.Get())
			{
				Self->HandleAttack(Context);
			}
		});
	}
	InWorld.GetTimerManager().SetTimer(RefreshTimer, FTimerDelegate::CreateUObject(this, &UApexCreatureAIBridge::Refresh),
		ApexCreatureAIBridgePrivate::RefreshInterval, true);
}

void UApexCreatureAIBridge::Deinitialize()
{
	if (UApexCreatureSubsystem* Subsystem = Apex.Get())
	{
		Subsystem->OnPhaseChangedNative.Remove(PhaseHandle);
		Subsystem->SetAppearResolver(nullptr);
	}
	UDamageStatic::OnDamageApplied.Remove(DamageHandle);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
		if (UGameplayEventBus* Bus = UGameplayEventBus::Get(World); Bus && AttackHandle.IsValid())
		{
			Bus->Unsubscribe(CreatureAITags::Event_Threat_Attack, AttackHandle);
		}
	}
	AttackHandle.Reset();
	Cowed.Reset();
	Apex.Reset();
	Super::Deinitialize();
}

bool UApexCreatureAIBridge::FindAppearSpot(UWorld& World, APawn& Player, FVector& OutFeet) const
{
	const UApexCreatureSubsystem* Subsystem = Apex.Get();
	const UApexCreatureDefinition* Definition = Subsystem ? Subsystem->GetDefinition() : nullptr;
	if (!Definition)
	{
		return false;
	}
	FCreatureSpotQuery Query;
	Query.Center = Player.GetActorLocation();
	Query.Viewer = &Player;
	Query.Querier = &Player; // the path is checked from the player: it must be able to come
	Query.MinDistance = static_cast<float>(FMath::Min(Definition->AppearDistance.X, Definition->AppearDistance.Y));
	Query.MaxDistance = static_cast<float>(FMath::Max(Definition->AppearDistance.X, Definition->AppearDistance.Y));
	Query.MaxPathLength = Query.MaxDistance * 2.5f;
	Query.Rings = 5;
	Query.PointsPerRing = 16;
	Query.bMustBeHidden = true;
	Query.bHiddenByWallsOnly = true; // its glow would show it anywhere in view
	Query.bMustBeDark = false;
	Query.WeightNearQuerier = 0.f;
	Query.WeightDarkness = 0.f;
	Query.WeightCover = 0.3f;
	Query.RandomWeight = 1.f;
	FCreatureSpot Spot;
	if (!UCreatureSpotFinder::FindSpot(&World, Query, Spot))
	{
		return false;
	}
	OutFeet = Spot.Location;
	return true;
}

void UApexCreatureAIBridge::HandlePhase(EApexPhase OldPhase, EApexPhase NewPhase)
{
	if (NewPhase == EApexPhase::Manifested)
	{
		APawn* Pawn = Apex.IsValid() ? Apex->GetApexPawn() : nullptr;
		if (UGameplayEventBus* Bus = Pawn ? UGameplayEventBus::Get(Pawn) : nullptr)
		{
			Bus->Broadcast(CreatureAITags::Event_Threat_Spawned,
				FEventContext::Make(CreatureAITags::Event_Threat_Spawned, Pawn, UGameplayStatics::GetPlayerPawn(Pawn, 0)));
		}
	}
	Refresh();
}

void UApexCreatureAIBridge::Refresh()
{
	UApexCreatureSubsystem* Subsystem = Apex.Get();
	UWorld* World = GetWorld();
	if (!Subsystem || !World)
	{
		return;
	}
	const EApexPhase Phase = Subsystem->GetPhase();
	APawn* Pawn = Subsystem->GetApexPawn();
	const bool bClose = Phase == EApexPhase::Near || Phase == EApexPhase::Manifested || Phase == EApexPhase::Leaving;

	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(World))
	{
		Director->SetAggressionBoost(ApexCreatureAIBridgePrivate::Source, bClose ? AggressionBoost : 0.f);
	}
	if (!bClose)
	{
		ReleaseAll();
		return;
	}
	const AActor* Center = Pawn ? static_cast<const AActor*>(Pawn) : UGameplayStatics::GetPlayerPawn(World, 0);
	if (Center)
	{
		Cow(Center->GetActorLocation(), Pawn);
	}

	if (Pawn && Phase == EApexPhase::Manifested)
	{
		const UAbilitySystemComponent* Abilities = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
		if (Abilities && Abilities->HasMatchingGameplayTag(CombatCoreTags::State_Dead))
		{
			// More damage at once than its body can take.
			Subsystem->EndVisit(EApexOutcome::Repelled);
		}
		else
		{
			UHealthLibrary::ModifyHealth(Pawn, ApexCreatureAIBridgePrivate::FullHeal); // only its will wears down
		}
	}
}

void UApexCreatureAIBridge::Cow(const FVector& Center, const APawn* ApexPawn)
{
	const UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this);
	if (!Director || CowRadius <= 0.f)
	{
		return;
	}
	static const TArray<TSubclassOf<UCreatureBehavior>> Quieted = {
		UCreatureBehavior_Attack::StaticClass(), UCreatureBehavior_Hunt::StaticClass(),
		UCreatureBehavior_InvestigateNoise::StaticClass(), UCreatureBehavior_Flank::StaticClass(),
		UCreatureBehavior_Watch::StaticClass(), UCreatureBehavior_Lure::StaticClass() };

	TSet<TWeakObjectPtr<UCreatureBehavior>> Kept;
	for (const UCreatureBrainComponent* Brain : Director->GetBrains())
	{
		const APawn* Pawn = Brain ? Brain->GetPawn() : nullptr;
		if (!Pawn || Pawn == ApexPawn || FVector::Dist(Pawn->GetActorLocation(), Center) > CowRadius)
		{
			continue;
		}
		for (const TSubclassOf<UCreatureBehavior>& Class : Quieted)
		{
			UCreatureBehavior* Behavior = Brain->FindBehavior(Class);
			if (!Behavior)
			{
				continue;
			}
			if (Cowed.Contains(Behavior))
			{
				Kept.Add(Behavior);
			}
			else if (Behavior->bEnabled)
			{
				Behavior->bEnabled = false;
				Kept.Add(Behavior);
			}
		}
	}
	for (const TWeakObjectPtr<UCreatureBehavior>& Weak : Cowed)
	{
		if (UCreatureBehavior* Behavior = Weak.Get(); Behavior && !Kept.Contains(Weak))
		{
			Behavior->bEnabled = true; // far enough now
		}
	}
	Cowed = MoveTemp(Kept);
}

void UApexCreatureAIBridge::ReleaseAll()
{
	for (const TWeakObjectPtr<UCreatureBehavior>& Weak : Cowed)
	{
		if (UCreatureBehavior* Behavior = Weak.Get())
		{
			Behavior->bEnabled = true;
		}
	}
	Cowed.Reset();
}

void UApexCreatureAIBridge::HandleAttack(const FEventContext& Context)
{
	UApexCreatureSubsystem* Subsystem = Apex.Get();
	const APawn* Pawn = Subsystem ? Subsystem->GetApexPawn() : nullptr;
	if (Pawn && Pawn->GetWorld() == GetWorld() && Context.Sender.Get() == Pawn)
	{
		Subsystem->NotifyTouched(Cast<AActor>(Context.Instigator.Get()));
	}
}

float UApexCreatureAIBridge::ReadDamage(const FDamageData& DamageData) const
{
	if (DamageData.DamageSpec.IsValid() && DamageData.DamageSpec.Data.IsValid() && !DamageTag.IsNone())
	{
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(DamageTag, /*ErrorIfNotFound*/ false);
		if (Tag.IsValid())
		{
			const float Value = DamageData.DamageSpec.Data->GetSetByCallerMagnitude(Tag, /*WarnIfNotFound*/ false, 0.f);
			if (!FMath::IsNearlyZero(Value))
			{
				return FMath::Abs(Value);
			}
		}
	}
	return FallbackDamage;
}

void UApexCreatureAIBridge::HandleDamage(const FDamageData& DamageData, AActor* Target, const FVector& Point, bool bRadial)
{
	UApexCreatureSubsystem* Subsystem = Apex.Get();
	APawn* Pawn = Subsystem ? Subsystem->GetApexPawn() : nullptr;
	// The delegate is static: only blows dealt in this world count.
	if (!Pawn || Pawn->GetWorld() != GetWorld() || (DamageData.SourceActor && DamageData.SourceActor->GetWorld() != GetWorld())
		|| DamageData.SourceActor == Pawn)
	{
		return;
	}
	float Damage = 0.f;
	if (bRadial)
	{
		const float Distance = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Point));
		if (DamageData.Radius > 0.f && Distance <= DamageData.Radius)
		{
			Damage = ReadDamage(DamageData) * FMath::Lerp(1.f, ApexCreatureAIBridgePrivate::EdgeShare, Distance / DamageData.Radius);
		}
	}
	else if (Target && (Target == Pawn || Target->GetOwner() == Pawn))
	{
		Damage = ReadDamage(DamageData);
	}
	if (Damage > 0.f)
	{
		Subsystem->Repel(Damage / FMath::Max(RepelDamage, 1.f));
	}
}
