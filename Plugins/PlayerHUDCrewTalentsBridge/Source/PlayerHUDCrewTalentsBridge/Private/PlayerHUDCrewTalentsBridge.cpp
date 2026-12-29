#include "PlayerHUDCrewTalentsBridge.h"

#include "CrewTalentsSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "PlayerHUDSubsystem.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PlayerHUDCrewTalentsBridge"

namespace PlayerHUDCrewTalentsPrivate
{
	const FName WhoNotice(TEXT("CrewTalents"));
	const FName FearNotice(TEXT("CrewTalentsFear"));
	constexpr float WhoSeconds = 9.f;
	constexpr float FearSeconds = 5.f;
	constexpr double QuietSeconds = 180.0;
}

void UPlayerHUDCrewTalentsBridge::GatherHUD(UPlayerHUDSubsystem& HUD, APawn& Pawn)
{
	using namespace PlayerHUDCrewTalentsPrivate;
	const UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(&Pawn);
	const FName Member = Talents ? Talents->GetControlled() : NAME_None;
	if (Member.IsNone())
	{
		return;
	}
	const TArray<const FCrewTalent*> Known = Talents->GetTalents(Member);
	const FGameplayTagContainer& Where = Talents->GetSurroundings();

	if (Member != Shown)
	{
		// Not at the very start of the game: the player knows who they are.
		const bool bTell = !Shown.IsNone();
		Shown = Member;
		Awake.Reset();
		QuietUntil.Reset();
		if (bTell && Known.Num() > 0)
		{
			TArray<FText> Names;
			for (const FCrewTalent* Talent : Known)
			{
				Names.Add(Talent->Name);
			}
			FHUDNotice Notice;
			Notice.Id = WhoNotice;
			Notice.Text = FText::Format(GameText::Get(TEXT("HUD.CrewTalents.Who"), LOCTEXT("Who", "Level {0}: {1}")),
				FText::AsNumber(Talents->GetLevel(Member)), FText::Join(FText::FromString(TEXT(", ")), Names));
			HUD.ShowNotice(Notice, WhoSeconds);
		}
	}

	const double Now = Pawn.GetWorld()->GetTimeSeconds();
	TSet<FName> StillAwake;
	for (const FCrewTalent* Talent : Known)
	{
		// What is always there was told once; only what the place changes is news.
		if (!Talent->IsWeakness() || Talent->Context.IsEmpty() || !Talent->Applies(Where) || Talent->Effects.IsEmpty())
		{
			continue;
		}
		StillAwake.Add(Talent->Id);
		if (!Awake.Contains(Talent->Id) && Now >= QuietUntil.FindRef(Talent->Id))
		{
			QuietUntil.Add(Talent->Id, Now + QuietSeconds);
			FHUDNotice Notice;
			Notice.Id = FearNotice;
			Notice.Text = FText::Format(LOCTEXT("Fear", "{0}. {1}"), Talent->Name, Talent->Description);
			Notice.Alert = EHUDAlert::Low;
			HUD.ShowNotice(Notice, FearSeconds);
		}
	}
	Awake = MoveTemp(StillAwake);
}

#undef LOCTEXT_NAMESPACE
