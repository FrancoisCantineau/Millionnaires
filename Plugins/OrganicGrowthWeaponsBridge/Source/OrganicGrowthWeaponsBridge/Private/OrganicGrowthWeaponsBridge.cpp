#include "OrganicGrowthWeaponsBridge.h"

#include "OrganicGrowthLibrary.h"
#include "OrganicGrowthTags.h"
#include "WeaponSystemTags.h"
#include "Weapons/Components/WeaponDurabilityComponent.h"

#include "Event/GameplayEventBus.h"

#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"

UOrganicGrowthWeaponsSettings::UOrganicGrowthWeaponsSettings()
{
	KindMapping.Add(WeaponSystemTags::Damage_Kind_Blade.GetTag(), OrganicGrowthTags::Growth_Damage_Cut.GetTag());
	KindMapping.Add(WeaponSystemTags::Damage_Kind_Fire.GetTag(), OrganicGrowthTags::Growth_Damage_Burn.GetTag());
	KindMapping.Add(WeaponSystemTags::Damage_Kind_Blunt.GetTag(), OrganicGrowthTags::Growth_Damage_Blunt.GetTag());
	KindMapping.Add(WeaponSystemTags::Damage_Kind_Pierce.GetTag(), OrganicGrowthTags::Growth_Damage_Pierce.GetTag());
	KindMapping.Add(WeaponSystemTags::Damage_Kind_Explosive.GetTag(), OrganicGrowthTags::Growth_Damage_Burn.GetTag());
	DefaultMeleeKind = OrganicGrowthTags::Growth_Damage_Cut;
	DefaultRangedKind = OrganicGrowthTags::Growth_Damage_Pierce;
}

void UOrganicGrowthWeaponsBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UGameplayEventBus* Bus = Collection.InitializeDependency<UGameplayEventBus>();
	Super::Initialize(Collection);
	if (Bus)
	{
		HitHandle = Bus->SubscribeNative(WeaponSystemTags::Event_Weapon_Hit, this,
			[this](const FEventContext& Context) { HandleWeaponHit(Context); });
	}
}

void UOrganicGrowthWeaponsBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = GetGameInstance() ? GetGameInstance()->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		Bus->Unsubscribe(WeaponSystemTags::Event_Weapon_Hit, HitHandle);
	}
	Super::Deinitialize();
}

FGameplayTag UOrganicGrowthWeaponsBridge::ResolveKind(const FGameplayTagContainer& WeaponTags) const
{
	const UOrganicGrowthWeaponsSettings* Settings = GetDefault<UOrganicGrowthWeaponsSettings>();
	for (const FGameplayTag& Tag : WeaponTags)
	{
		if (const FGameplayTag* Mapped = Settings->KindMapping.Find(Tag))
		{
			return *Mapped;
		}
	}
	return WeaponTags.HasTagExact(WeaponSystemTags::Weapon_Type_Melee) ? Settings->DefaultMeleeKind : Settings->DefaultRangedKind;
}

void UOrganicGrowthWeaponsBridge::HandleWeaponHit(const FEventContext& Context)
{
	AActor* Target = Cast<AActor>(Context.Payload.Get());
	if (!Target || !UOrganicGrowthLibrary::IsGrowth(Target))
	{
		return;
	}
	const UOrganicGrowthWeaponsSettings* Settings = GetDefault<UOrganicGrowthWeaponsSettings>();
	const FGameplayTag Kind = ResolveKind(Context.AdditionalTags);
	const float Taken = UOrganicGrowthLibrary::ApplyGrowthDamage(Target, Context.Magnitude * Settings->DamageScale, Kind, Context.Instigator.Get());

	// Cutting through sap and fibres dulls the blade.
	AActor* Weapon = Context.Sender.Get();
	if (Taken > 0.f && Weapon && Settings->WearPerCut > 0.f && Kind.MatchesTag(OrganicGrowthTags::Growth_Damage_Cut))
	{
		if (UWeaponDurabilityComponent* Durability = Weapon->FindComponentByClass<UWeaponDurabilityComponent>())
		{
			Durability->Wear(Settings->WearPerCut);
		}
	}
}
