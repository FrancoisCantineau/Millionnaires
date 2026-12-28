#include "TerminalDefinition.h"

#include "TerminalSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "Terminals"

const FTerminalPage* UTerminalDefinition::FindPage(FName Id) const
{
	return Pages.FindByPredicate([Id](const FTerminalPage& Page) { return Page.Id == Id; });
}

const FTerminalDocument* UTerminalDefinition::FindDocument(FName Id) const
{
	return Documents.FindByPredicate([Id](const FTerminalDocument& Doc) { return Doc.Id == Id; });
}

const FTerminalAccount* UTerminalDefinition::FindAccountByName(const FString& UserName) const
{
	const FString Wanted = UserName.TrimStartAndEnd();
	return Accounts.FindByPredicate([&Wanted](const FTerminalAccount& Account)
	{
		return Account.UserName.TrimStartAndEnd().Equals(Wanted, ESearchCase::IgnoreCase);
	});
}

const FTerminalAccount* UTerminalDefinition::FindAccount(FName Id) const
{
	return Accounts.FindByPredicate([Id](const FTerminalAccount& Account) { return Account.Id == Id; });
}

FName UTerminalDefinition::GetStartPageId() const
{
	if (!StartPage.IsNone() && FindPage(StartPage))
	{
		return StartPage;
	}
	return Pages.Num() > 0 ? Pages[0].Id : NAME_None;
}

const FTerminalTheme& UTerminalDefinition::GetTheme() const
{
	return bOverrideTheme ? Theme : UTerminalSettings::Get()->DefaultTheme;
}

#if WITH_EDITOR
EDataValidationResult UTerminalDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	auto Error = [&Context, &Result](const FText& Text)
	{
		Context.AddError(Text);
		Result = EDataValidationResult::Invalid;
	};

	if (Pages.Num() == 0)
	{
		Error(LOCTEXT("NoPage", "A terminal needs at least one page."));
	}

	TSet<FName> Seen;
	for (const FTerminalPage& Page : Pages)
	{
		if (Page.Id.IsNone() || Seen.Contains(Page.Id))
		{
			Error(FText::Format(LOCTEXT("BadPageId", "Page id '{0}' is empty or used twice."), FText::FromName(Page.Id)));
		}
		Seen.Add(Page.Id);
	}
	Seen.Reset();
	for (const FTerminalDocument& Doc : Documents)
	{
		if (Doc.Id.IsNone() || Seen.Contains(Doc.Id))
		{
			Error(FText::Format(LOCTEXT("BadDocId", "Document id '{0}' is empty or used twice."), FText::FromName(Doc.Id)));
		}
		Seen.Add(Doc.Id);
	}

	for (const FTerminalPage& Page : Pages)
	{
		for (const FTerminalEntry& Entry : Page.Entries)
		{
			if (Entry.Kind == ETerminalEntryKind::Page && !FindPage(Entry.Target))
			{
				Error(FText::Format(LOCTEXT("MissingPage", "Page '{0}': entry '{1}' opens page '{2}', which does not exist."),
					FText::FromName(Page.Id), Entry.Label, FText::FromName(Entry.Target)));
			}
			if (Entry.Kind == ETerminalEntryKind::Document && !FindDocument(Entry.Target))
			{
				Error(FText::Format(LOCTEXT("MissingDoc", "Page '{0}': entry '{1}' opens document '{2}', which does not exist."),
					FText::FromName(Page.Id), Entry.Label, FText::FromName(Entry.Target)));
			}
			if ((Entry.Kind == ETerminalEntryKind::Command || Entry.Kind == ETerminalEntryKind::List) && !Entry.Command.Command.IsValid())
			{
				Error(FText::Format(LOCTEXT("NoCommand", "Page '{0}': command entry '{1}' has no command tag."),
					FText::FromName(Page.Id), Entry.Label));
			}
			if (Entry.Kind == ETerminalEntryKind::Login && Accounts.Num() == 0)
			{
				Context.AddWarning(FText::Format(LOCTEXT("NoAccounts", "Page '{0}': a Login entry but no account."), FText::FromName(Page.Id)));
			}
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
