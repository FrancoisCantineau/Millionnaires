#pragma once

#include "NativeGameplayTags.h"

/**
 * Event bus contract of Sabotage. Sender = the site (or null when the act happens where no site is
 * loaded), Location = where. The culprit is never named in an event before the case is solved.
 *  - Event.Sabotage.CaseStarted      a new investigation (Name = the case asset name)
 *  - Event.Sabotage.Preparing        the culprit is at work: AdditionalTags = act tag + zone,
 *                                    Magnitude = seconds before the act, Name = act id ("Act0")
 *  - Event.Sabotage.Committed        the act happens (same details): a bridge turns it into a
 *                                    real problem (power cut, locked doors...)
 *  - Event.Sabotage.Interrupted      the player reached the site in time: no act, traits revealed
 *  - Event.Sabotage.Revealed         a trait of the culprit is now known: AdditionalTags = trait,
 *                                    Name = source (Clue, CaughtInAct, Document, Other)
 *  - Event.Sabotage.Testimony        someone made a statement: Name = speaker, AdditionalTags =
 *                                    claimed trait (it may be a lie: nothing in the event says so)
 *  - Event.Sabotage.Solved           right accusation: Name = the culprit
 *  - Event.Sabotage.WrongAccusation  wrong accusation: Name = the accused
 * Listened to (looked up by name, optional): the knowledge event of Project Settings > Sabotage
 * (default Event.Knowledge.Learned): a learned tag under Sabotage.Hint reveals one trait.
 */
namespace SabotageTags
{
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_CaseStarted);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_Preparing);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_Committed);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_Interrupted);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_Revealed);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_Testimony);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_Solved);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Sabotage_WrongAccusation);

	/** Kinds of acts (add yours under it: Sabotage.Act.Doors, Sabotage.Act.Water...). */
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_Act);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_Act_Power);

	/** Traits a suspect can have and a clue can reveal (add yours under it). */
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_Trait);

	/** Kinds of suspects. */
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_SuspectKind);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_SuspectKind_Person);
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_SuspectKind_Machine);

	/** Knowledge tag: learning it (a document, a log) reveals one more trait of the culprit. */
	SABOTAGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sabotage_Hint);
}
