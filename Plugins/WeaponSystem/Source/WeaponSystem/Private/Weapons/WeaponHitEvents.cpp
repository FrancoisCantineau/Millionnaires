#include "Weapons/WeaponHitEvents.h"

#include "Weapons/WeaponBase.h"
#include "Weapons/Data/WeaponData.h"
#include "WeaponSystemTags.h"

#include "Event/GameplayEventBus.h"

#include "Engine/World.h"

namespace WeaponHitEventsPrivate
{
	FEventContext MakeContext(const AWeaponBase& Weapon, const FGameplayTag& EventTag)
	{
		AWeaponBase* Sender = const_cast<AWeaponBase*>(&Weapon);
		FEventContext Context;
		Context.EventTag = EventTag;
		Context.Sender = Sender;
		Context.Instigator = Weapon.GetOwner() ? Weapon.GetOwner() : Sender;
		Context.Location = Weapon.GetActorLocation();
		Context.WorldTimeSeconds = Weapon.GetWorld() ? Weapon.GetWorld()->GetTimeSeconds() : 0.0;
		if (const UWeaponData* Data = Weapon.WeaponData)
		{
			Context.Name = Data->GetFName();
			Context.AdditionalTags.AppendTags(Data->DamageKinds);
			Context.AdditionalTags.AddTag(Data->WeaponType == EWeaponType::Melee ? WeaponSystemTags::Weapon_Type_Melee : WeaponSystemTags::Weapon_Type_Ranged);
		}
		return Context;
	}
}

void WeaponHitEvents::PublishHit(const AWeaponBase* Weapon, AActor* Target, const FVector& ImpactPoint, float Damage)
{
	UGameplayEventBus* Bus = Weapon && Target ? UGameplayEventBus::Get(Weapon) : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context = WeaponHitEventsPrivate::MakeContext(*Weapon, WeaponSystemTags::Event_Weapon_Hit);
	Context.Payload = Target;
	Context.Location = ImpactPoint;
	Context.Magnitude = Damage >= 0.f ? Damage : (Weapon->WeaponData ? Weapon->WeaponData->BaseDamage : 0.f);
	Bus->Broadcast(WeaponSystemTags::Event_Weapon_Hit, Context);
}

void WeaponHitEvents::PublishState(const AWeaponBase* Weapon, const FGameplayTag& EventTag, float Magnitude)
{
	UGameplayEventBus* Bus = Weapon ? UGameplayEventBus::Get(Weapon) : nullptr;
	if (!Bus || !EventTag.IsValid())
	{
		return;
	}
	FEventContext Context = WeaponHitEventsPrivate::MakeContext(*Weapon, EventTag);
	Context.Payload = const_cast<AWeaponBase*>(Weapon);
	Context.Magnitude = Magnitude;
	Bus->Broadcast(EventTag, Context);
}
