#include "CreatureCombatBridge.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Combat/Damages/DamageStatic.h"
#include "CombatCoreTags.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBehaviors_Wounded.h"
#include "CreatureBrainComponent.h"
#include "CreatureComponent.h"
#include "FunctionLibrary/HealthLibrary.h"

#include "Engine/World.h"
#include "NativeGameplayTags.h"
#include "GameFramework/Pawn.h"

// Declared here too: the kinds are those of WeaponSystem, which this bridge does not need.
UE_DEFINE_GAMEPLAY_TAG_STATIC(CreatureCombat_Blade, "Damage.Kind.Blade");
UE_DEFINE_GAMEPLAY_TAG_STATIC(CreatureCombat_Blunt, "Damage.Kind.Blunt");
UE_DEFINE_GAMEPLAY_TAG_STATIC(CreatureCombat_Fire, "Damage.Kind.Fire");
UE_DEFINE_GAMEPLAY_TAG_STATIC(CreatureCombat_Pierce, "Damage.Kind.Pierce");
UE_DEFINE_GAMEPLAY_TAG_STATIC(CreatureCombat_Explosive, "Damage.Kind.Explosive");

UCreatureCombatSettings::UCreatureCombatSettings()
{
	const FGameplayTag Blade = CreatureCombat_Blade;
	const FGameplayTag Blunt = CreatureCombat_Blunt;
	const FGameplayTag Fire = CreatureCombat_Fire;
	const FGameplayTag Pierce = CreatureCombat_Pierce;
	const FGameplayTag Explosive = CreatureCombat_Explosive;

	// Frozen in the light it is as hard as stone: bullets glance off, a heavy tool shatters it.
	FCreatureCombatRule& Lightbound = Rules.Add(CreatureAITags::Archetype_Lightbound);
	Lightbound.FrozenDamageKinds = {{Pierce, 0.25f}, {Blade, 0.4f}, {Blunt, 2.5f}, {Explosive, 1.5f}};
	Lightbound.FleeHealth01 = 0.f;

	// The elite: a blade in the back hurts it, it fears fire, and it always gets away once.
	FCreatureCombatRule& Stalker = Rules.Add(CreatureAITags::Archetype_Stalker);
	Stalker.DamageKinds = {{Pierce, 0.7f}, {Blade, 1.4f}, {Fire, 1.8f}};
	Stalker.StaggerDamage = 60.f;
	Stalker.FleeHealth01 = 0.5f;
	Stalker.FleeTime = 40.f;

	// Blind and thick-skinned: blasts and blows shake it.
	FCreatureCombatRule& Listener = Rules.Add(CreatureAITags::Archetype_Listener);
	Listener.DamageKinds = {{Blunt, 1.4f}, {Explosive, 1.8f}, {Blade, 0.8f}};
	Listener.StaggerDamage = 35.f;
	Listener.FleeHealth01 = 0.25f;

	// Frail, never stays to fight.
	FCreatureCombatRule& Mimic = Rules.Add(CreatureAITags::Archetype_Mimic);
	Mimic.DamageKinds = {{Pierce, 1.3f}, {Fire, 1.5f}};
	Mimic.StaggerDamage = 25.f;
	Mimic.FleeHealth01 = 0.6f;

	// Weapons slow it down, no more.
	FCreatureCombatRule& Signature = Rules.Add(CreatureAITags::Archetype_Signature);
	Signature.DamageKinds = {{Pierce, 0.35f}, {Blade, 0.35f}, {Blunt, 0.35f}, {Fire, 0.7f}, {Explosive, 0.7f}};
	Signature.StaggerDamage = 45.f;
	Signature.StaggerTime = 1.5f;
	Signature.StaggerCooldown = 8.f;
	Signature.FleeHealth01 = 0.f;
}

bool UCreatureCombatBridge::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UCreatureCombatBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ModifyHandle = UDamageStatic::OnModifyDamage.AddUObject(this, &UCreatureCombatBridge::HandleModifyDamage);
	DamagedHandle = UDamageStatic::OnActorDamaged.AddUObject(this, &UCreatureCombatBridge::HandleDamaged);
}

void UCreatureCombatBridge::Deinitialize()
{
	UDamageStatic::OnModifyDamage.Remove(ModifyHandle);
	UDamageStatic::OnActorDamaged.Remove(DamagedHandle);
	for (TPair<TWeakObjectPtr<AActor>, FTracked>& Pair : Tracked)
	{
		if (UAbilitySystemComponent* AbilitySystem = Pair.Value.AbilitySystem.Get())
		{
			AbilitySystem->RegisterGameplayTagEvent(CombatCoreTags::State_Dead, EGameplayTagEventType::NewOrRemoved).Remove(Pair.Value.DeathHandle);
		}
	}
	Tracked.Reset();
	Super::Deinitialize();
}

UCreatureBrainComponent* UCreatureCombatBridge::FindBrain(AActor* Target) const
{
	// The damage events are global: only this world's creatures.
	const UCreatureComponent* Creature = Target && Target->GetWorld() == GetWorld() ? UCreatureComponent::FindCreatureComponent(Target) : nullptr;
	UCreatureBrainComponent* Brain = Creature ? Creature->GetBrain() : nullptr;
	return Brain && Brain->IsRunning() ? Brain : nullptr;
}

const FCreatureCombatRule* UCreatureCombatBridge::FindRule(const UCreatureBrainComponent& Brain) const
{
	const UCreatureArchetype* Archetype = Brain.GetArchetype();
	return Archetype ? GetDefault<UCreatureCombatSettings>()->Rules.Find(Archetype->ArchetypeTag) : nullptr;
}

UCreatureCombatBridge::FTracked& UCreatureCombatBridge::Track(AActor* Target)
{
	if (FTracked* Found = Tracked.Find(Target))
	{
		return *Found;
	}
	for (auto It = Tracked.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid())
		{
			It.RemoveCurrent();
		}
	}
	FTracked& Entry = Tracked.Add(Target);
	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target))
	{
		Entry.AbilitySystem = AbilitySystem;
		Entry.DeathHandle = AbilitySystem->RegisterGameplayTagEvent(CombatCoreTags::State_Dead, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UCreatureCombatBridge::HandleDeadTag, TWeakObjectPtr<AActor>(Target));
	}
	return Entry;
}

void UCreatureCombatBridge::HandleModifyDamage(const FDamageData& DamageData, AActor* Target, float& Multiplier)
{
	const UCreatureBrainComponent* Brain = FindBrain(Target);
	const FCreatureCombatRule* Rule = Brain ? FindRule(*Brain) : nullptr;
	if (!Rule)
	{
		return;
	}
	Track(Target); // before the blow: it may be the last
	const bool bFrozen = Brain->HasStateTag(CreatureAITags::State_Frozen) && !Rule->FrozenDamageKinds.IsEmpty();
	for (const TPair<FGameplayTag, float>& Kind : bFrozen ? Rule->FrozenDamageKinds : Rule->DamageKinds)
	{
		if (DamageData.DamageKinds.HasTag(Kind.Key))
		{
			Multiplier *= FMath::Max(Kind.Value, 0.f);
		}
	}
}

void UCreatureCombatBridge::HandleDamaged(const FDamageData& DamageData, AActor* Target, float Amount, const FVector& Point)
{
	UCreatureBrainComponent* Brain = FindBrain(Target); // null once dead
	const FCreatureCombatRule* Rule = Brain ? FindRule(*Brain) : nullptr;
	if (!Rule || Amount <= 0.f)
	{
		return;
	}
	if (const AActor* Source = DamageData.SourceActor; Source && Source != Target)
	{
		Brain->NotifyAttackedFrom(Source->GetActorLocation());
	}

	FTracked& Entry = Track(Target);
	const float Time = GetWorld()->GetTimeSeconds();
	Entry.RecentDamage = Time - Entry.LastHitTime <= GetDefault<UCreatureCombatSettings>()->StaggerWindow ? Entry.RecentDamage + Amount : Amount;
	Entry.LastHitTime = Time;

	float Health = 0.f;
	float MaxHealth = 0.f;
	if (Rule->FleeHealth01 > 0.f && !Entry.bFled && UHealthLibrary::GetHealth(Target, Health, MaxHealth)
		&& Health > 0.f && Health <= MaxHealth * Rule->FleeHealth01)
	{
		if (UCreatureBehavior_FleeWounded* Flee = Cast<UCreatureBehavior_FleeWounded>(Brain->FindOrAddBehavior(UCreatureBehavior_FleeWounded::StaticClass())))
		{
			Entry.bFled = true;
			Flee->Flee(Rule->FleeTime);
			Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Wounded);
		}
	}
	if (Rule->StaggerDamage > 0.f && Entry.RecentDamage >= Rule->StaggerDamage && Time >= Entry.NextStaggerTime
		&& !Brain->HasStateTag(CreatureAITags::State_Frozen))
	{
		if (UCreatureBehavior_Stagger* Stagger = Cast<UCreatureBehavior_Stagger>(Brain->FindOrAddBehavior(UCreatureBehavior_Stagger::StaticClass())))
		{
			Entry.RecentDamage = 0.f;
			Entry.NextStaggerTime = Time + Rule->StaggerTime + Rule->StaggerCooldown;
			Stagger->Stagger(Rule->StaggerTime);
		}
	}
}

void UCreatureCombatBridge::HandleDeadTag(const FGameplayTag Tag, int32 Count, TWeakObjectPtr<AActor> Target)
{
	const UCreatureComponent* Creature = UCreatureComponent::FindCreatureComponent(Target.Get());
	UCreatureBrainComponent* Brain = Creature ? Creature->GetBrain() : nullptr;
	if (!Brain)
	{
		return;
	}
	if (Count > 0 && Brain->IsRunning())
	{
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Killed);
		Brain->StopBrain();
	}
	else if (Count == 0 && !Brain->IsRunning())
	{
		Brain->StartBrain(Creature->Archetype); // brought back to life by something else
	}
}
