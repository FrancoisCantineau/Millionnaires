#include "Weapons/WeaponHitEvents.h"

#include "Weapons/WeaponBase.h"
#include "Weapons/Data/WeaponData.h"
#include "WeaponSystemTags.h"

#include "Event/GameplayEventBus.h"

#include "Engine/World.h"

void WeaponHitEvents::PublishHit(const AWeaponBase* Weapon, AActor* Target, const FVector& ImpactPoint)
{
	if (!Weapon || !Target)
	{
		return;
	}
	UGameplayEventBus* Bus = UGameplayEventBus::Get(Weapon);
	if (!Bus)
	{
		return;
	}
	FEventContext Context;
	Context.EventTag = WeaponSystemTags::Event_Weapon_Hit;
	Context.Sender = const_cast<AWeaponBase*>(Weapon);
	Context.Instigator = Weapon->GetOwner() ? Weapon->GetOwner() : const_cast<AWeaponBase*>(Weapon);
	Context.Payload = Target;
	Context.Location = ImpactPoint;
	Context.WorldTimeSeconds = Weapon->GetWorld() ? Weapon->GetWorld()->GetTimeSeconds() : 0.0;
	if (const UWeaponData* Data = Weapon->WeaponData)
	{
		Context.Magnitude = Data->BaseDamage;
		Context.Name = Data->GetFName();
		Context.AdditionalTags.AppendTags(Data->DamageKinds);
		Context.AdditionalTags.AddTag(Data->WeaponType == EWeaponType::Melee ? WeaponSystemTags::Weapon_Type_Melee : WeaponSystemTags::Weapon_Type_Ranged);
	}
	Bus->Broadcast(WeaponSystemTags::Event_Weapon_Hit, Context);
}
