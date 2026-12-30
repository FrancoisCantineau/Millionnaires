#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

/** Stats a talent can multiply, and the two contexts every member can be in. Games may add their own under Crew.Stat. */
namespace CrewTalentsTags
{
	/** Bigger = faster at repairing, handling, working. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_WorkSpeed);
	/** Bigger = quicker on the way. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_TravelSpeed);
	/** Bigger = carries more. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Carry);
	/** Bigger = shots closer to where they are aimed. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Aim);
	/** Bigger = reloads faster. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_ReloadSpeed);
	/** Bigger = gets more out of a medkit. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_Healing);
	/** Smaller = tougher. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_DamageTaken);
	/** Smaller = calmer. */
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Stat_StressTaken);

	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Context_Alone);
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Context_Team);

	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_LevelUp);
	CREWTALENTS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crew_Hurt);
}
