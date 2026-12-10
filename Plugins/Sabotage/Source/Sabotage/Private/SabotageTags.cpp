#include "SabotageTags.h"

namespace SabotageTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_CaseStarted, "Event.Sabotage.CaseStarted", "A new sabotage investigation started.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_Preparing, "Event.Sabotage.Preparing", "The culprit prepares an act (act tag + zone in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_Committed, "Event.Sabotage.Committed", "A sabotage act happens (act tag + zone in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_Interrupted, "Event.Sabotage.Interrupted", "The culprit was caught in the act.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_Revealed, "Event.Sabotage.Revealed", "A trait of the culprit is known (trait in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_Testimony, "Event.Sabotage.Testimony", "A statement about the culprit (Name = speaker), maybe a lie.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_Solved, "Event.Sabotage.Solved", "The culprit was rightly accused (Name = culprit).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Sabotage_WrongAccusation, "Event.Sabotage.WrongAccusation", "An innocent was accused (Name = accused).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_Act, "Sabotage.Act", "Kinds of sabotage acts.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_Act_Power, "Sabotage.Act.Power", "Cuts the power of the site's zone.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_Trait, "Sabotage.Trait", "Traits of suspects, revealed by clues.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_SuspectKind, "Sabotage.SuspectKind", "Kinds of suspects.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_SuspectKind_Person, "Sabotage.SuspectKind.Person", "A person (passenger, crew member).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_SuspectKind_Machine, "Sabotage.SuspectKind.Machine", "A machine (the ship's AI, a robot).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sabotage_Hint, "Sabotage.Hint", "Knowledge: learning it reveals one more trait of the culprit.");
}
