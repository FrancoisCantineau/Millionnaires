#include "UI/QuestJournalEntryWidget.h"
#include "Components/TextBlock.h"
#include "Text/GameTextSettings.h"

void UQuestJournalEntryWidget::SetEntry(const FQuestJournalEntry& InEntry)
{
	Entry = InEntry;

	if (TitleText)
	{
		TitleText->SetText(Entry.Title);
	}
	if (DescriptionText)
	{
		DescriptionText->SetText(Entry.Description);
	}
	if (QuestTypeText)
	{
		QuestTypeText->SetText(Entry.QuestType == EQuestType::Main ? GameText::Get(TEXT("Quest.Main"), NSLOCTEXT("QuestSystem", "Main", "Main Quest")) : GameText::Get(TEXT("Quest.Side"), NSLOCTEXT("QuestSystem", "Side", "Side Quest")));
	}

	OnEntrySet();
}
