#include "IntercomSettings.h"

#include "IntercomTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "IntercomSettings"

UIntercomSettings::UIntercomSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Intercom");
}

TArray<FIntercomQuestion> UIntercomSettings::GetQuestions() const
{
	TArray<FIntercomQuestion> Result;
	for (const FIntercomQuestion& Question : Questions)
	{
		if (Question.Question.IsValid())
		{
			Result.Add(Question);
		}
	}
	if (Result.Num() == 0)
	{
		// Native tags: valid here at runtime even though the settings CDO was built before them.
		for (const FGameplayTag& Tag : { IntercomTags::Question_Where.GetTag(), IntercomTags::Question_Who.GetTag(), IntercomTags::Question_Personal.GetTag() })
		{
			FIntercomQuestion& Default = Result.AddDefaulted_GetRef();
			Default.Question = Tag;
		}
	}
	return Result;
}

FText UIntercomSettings::GetQuestionLabel(const FIntercomQuestion& Question)
{
	if (!Question.Label.IsEmpty())
	{
		return Question.Label;
	}
	FString Last = Question.Question.ToString();
	int32 Dot = INDEX_NONE;
	if (Last.FindLastChar(TEXT('.'), Dot))
	{
		Last.RightChopInline(Dot + 1);
	}
	FText Default = FText::FromString(Last);
	if (Question.Question == IntercomTags::Question_Where)
	{
		Default = LOCTEXT("Where", "Where are you?");
	}
	else if (Question.Question == IntercomTags::Question_Who)
	{
		Default = LOCTEXT("Who", "Who is with you?");
	}
	else if (Question.Question == IntercomTags::Question_Personal)
	{
		Default = LOCTEXT("Personal", "Prove it's you");
	}
	return GameText::Get(FName(*(TEXT("Intercom.Question.") + Last)), Default);
}

#undef LOCTEXT_NAMESPACE
