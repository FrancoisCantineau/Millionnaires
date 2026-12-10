#include "IntercomTags.h"

namespace IntercomTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Intercom_Call_Incoming, "Event.Intercom.Call.Incoming", "A call rings at the intercom consoles (Magnitude = call id, Name = caller id).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Intercom_Call_Answered, "Event.Intercom.Call.Answered", "The player picked up an intercom call.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Intercom_Call_Question, "Event.Intercom.Call.Question", "The player asked a question on the intercom (question in AdditionalTags).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Intercom_Call_Ended, "Event.Intercom.Call.Ended", "An intercom call is over.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Intercom_Call_Missed, "Event.Intercom.Call.Missed", "Nobody answered an intercom call.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Question_Where, "Intercom.Question.Where", "Where are you?");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Question_Who, "Intercom.Question.Who", "Who is with you?");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Question_Personal, "Intercom.Question.Personal", "A question only the real person can answer.");
}
