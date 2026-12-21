#include "OrganicGrowthTypes.h"

float FGrowthStageThresholds::GetThreshold(EGrowthStage Stage) const
{
	switch (Stage)
	{
	case EGrowthStage::Spores:    return Spores;
	case EGrowthStage::Creeping:  return Creeping;
	case EGrowthStage::Overgrown: return Overgrown;
	case EGrowthStage::Consumed:  return Consumed;
	default:                      return 0.f;
	}
}

EGrowthStage FGrowthStageThresholds::GetStage(float Level) const
{
	if (Level >= Consumed)  { return EGrowthStage::Consumed; }
	if (Level >= Overgrown) { return EGrowthStage::Overgrown; }
	if (Level >= Creeping)  { return EGrowthStage::Creeping; }
	if (Level >= Spores && Level > 0.f) { return EGrowthStage::Spores; }
	return EGrowthStage::None;
}
