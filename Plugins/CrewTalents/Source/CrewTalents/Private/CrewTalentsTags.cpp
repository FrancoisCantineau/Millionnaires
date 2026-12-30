#include "CrewTalentsTags.h"

namespace CrewTalentsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_WorkSpeed, "Crew.Stat.WorkSpeed", "Bigger = repairs and works faster.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_TravelSpeed, "Crew.Stat.TravelSpeed", "Bigger = quicker on the way.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Carry, "Crew.Stat.Carry", "Bigger = carries more.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Aim, "Crew.Stat.Aim", "Bigger = shoots straighter.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_ReloadSpeed, "Crew.Stat.ReloadSpeed", "Bigger = reloads faster.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_Healing, "Crew.Stat.Healing", "Bigger = heals more with the same medkit.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_DamageTaken, "Crew.Stat.DamageTaken", "Smaller = tougher.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Stat_StressTaken, "Crew.Stat.StressTaken", "Smaller = calmer.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Context_Alone, "Crew.Context.Alone", "Nobody else on this job.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Context_Team, "Crew.Context.Team", "At least one other member on this job.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_LevelUp, "Event.Crew.LevelUp", "A member got better at their job (Name = member, Magnitude = level).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crew_Hurt, "Event.Crew.Hurt", "A member got an injury that lasts (Name = member).");
}
