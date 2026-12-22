#include "CreatureNestDefinition.h"

#include "CreatureNestsTags.h"

UCreatureNestDefinition::UCreatureNestDefinition()
{
	// Fire and explosives are the answer; bullets barely scratch it.
	FCreatureNestResistance Fire;
	Fire.DamageKind = CreatureNestsTags::Damage_Fire;
	Fire.Multiplier = 2.5f;
	Resistances.Add(Fire);

	FCreatureNestResistance Explosion;
	Explosion.DamageKind = CreatureNestsTags::Damage_Explosion;
	Explosion.Multiplier = 2.f;
	Resistances.Add(Explosion);

	FCreatureNestResistance Impact;
	Impact.DamageKind = CreatureNestsTags::Damage_Impact;
	Impact.Multiplier = 0.25f;
	Resistances.Add(Impact);
}

float UCreatureNestDefinition::GetDamageMultiplier(FGameplayTag DamageKind) const
{
	// Most specific entry wins (Nest.Damage.Fire.Chemical falls back on Nest.Damage.Fire).
	const FCreatureNestResistance* Best = nullptr;
	for (const FCreatureNestResistance& Entry : Resistances)
	{
		if (Entry.DamageKind.IsValid() && DamageKind.MatchesTag(Entry.DamageKind)
			&& (!Best || Entry.DamageKind.MatchesTag(Best->DamageKind)))
		{
			Best = &Entry;
		}
	}
	return Best ? Best->Multiplier : DefaultDamageMultiplier;
}

float UCreatureNestDefinition::GetMaxHealth(float Growth01) const
{
	return FMath::Lerp(MaxHealthSeed, MaxHealthMature, FMath::Clamp(Growth01, 0.f, 1.f));
}

float UCreatureNestDefinition::GetPressure(ECreatureNestStage Stage) const
{
	switch (Stage)
	{
	case ECreatureNestStage::Seed: return PressureSeed;
	case ECreatureNestStage::Growing: return PressureGrowing;
	case ECreatureNestStage::Mature: return PressureMature;
	default: return 0.f;
	}
}

ECreatureNestStage UCreatureNestDefinition::GetStageForGrowth(float Growth01) const
{
	if (Growth01 >= 1.f)
	{
		return ECreatureNestStage::Mature;
	}
	return Growth01 >= GrowingFrom ? ECreatureNestStage::Growing : ECreatureNestStage::Seed;
}

FText UCreatureNestDefinition::GetDisplayNameOrDefault() const
{
	return DisplayName.IsEmpty() ? FText::FromName(GetFName()) : DisplayName;
}
