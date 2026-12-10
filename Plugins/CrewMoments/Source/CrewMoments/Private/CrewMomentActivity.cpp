#include "CrewMomentActivity.h"

#include "CrewMomentItemFragments.h"
#include "CrewMomentSpot.h"
#include "CrewMomentsSubsystem.h"
#include "CrewMomentsTags.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "ItemDefinition.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "CrewMoments"

namespace CrewMomentsPrivate
{
	/** Every distinct item the actor carries having fragment T. */
	template <typename T>
	TArray<UItemDefinition*> CarriedWith(const AActor* Actor)
	{
		TArray<UItemDefinition*> Result;
		for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
		{
			for (const FInventorySlot& Slot : Inventory->GetSlots())
			{
				if (!Slot.IsEmpty() && Slot.ItemDef && Slot.ItemDef->FindFragment<T>())
				{
					Result.AddUnique(Slot.ItemDef);
				}
			}
		}
		return Result;
	}

	static void RemoveOne(AActor* Actor, UItemDefinition* Item)
	{
		for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
		{
			if (Inventory->RemoveItem(Item, 1) > 0)
			{
				return;
			}
		}
	}

	static FText NoCrew()
	{
		return GameText::Get(TEXT("CrewMoments.NoCrew"), LOCTEXT("NoCrew", "Nobody is awake"));
	}
}

// --- Base -------------------------------------------------------------------------------------

UCrewMomentsSubsystem* UCrewMomentActivity::GetMoments(const UObject* WorldContext) const
{
	return UCrewMomentsSubsystem::Get(WorldContext);
}

bool UCrewMomentActivity::IsOnCooldown(const UObject* WorldContext) const
{
	const UCrewMomentsSubsystem* Moments = GetMoments(WorldContext);
	return Moments && CooldownHours > 0.f && Moments->IsOnCooldown(GetContextTag());
}

FText UCrewMomentActivity::CooldownSuffix(const FText& Prompt)
{
	return FText::Format(GameText::Get(TEXT("CrewMoments.Cooldown"), LOCTEXT("Cooldown", "{0} (not long ago)")), Prompt);
}

// --- Meal -------------------------------------------------------------------------------------

FGameplayTag UCrewMomentActivity_Meal::GetDefaultContext() const
{
	return CrewMomentsTags::Moment_Meal;
}

UCrewMomentActivity_Meal::UCrewMomentActivity_Meal()
{
	CooldownHours = 8.f;
	ReliefPerMember01 = 0.12f;
}

FGameplayTag UCrewMomentActivity_Meal::GetResource() const
{
	return Resource.IsValid() ? Resource : FGameplayTag::RequestGameplayTag(TEXT("Resource.Food"), /*ErrorIfNotFound*/ false);
}

FText UCrewMomentActivity_Meal::GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const
{
	const UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	const ICrewMomentsCrew* Crew = Moments ? Moments->GetCrew() : nullptr;
	const int32 Members = Moments ? Moments->GetAwakeCrew().Num() : 0;
	if (!Crew || Members < MinMembers)
	{
		return CrewMomentsPrivate::NoCrew();
	}
	const float Cost = GetCost(Members);
	const float Stock = Crew->GetStock(GetResource());
	if (Stock + KINDA_SMALL_NUMBER < Cost)
	{
		return FText::Format(GameText::Get(TEXT("CrewMoments.Meal.NoFood"), LOCTEXT("NoFood", "Not enough food ({0} / {1})")),
			FText::AsNumber(FMath::FloorToInt(Stock)), FText::AsNumber(FMath::CeilToInt(Cost)));
	}
	return FText::GetEmpty();
}

FText UCrewMomentActivity_Meal::GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const
{
	const UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	const int32 Members = Moments ? Moments->GetAwakeCrew().Num() : 0;
	const FText Prompt = FText::Format(GameText::Get(TEXT("CrewMoments.Meal.Prompt"), LOCTEXT("MealPrompt", "Share a meal with the crew ({0} rations)")),
		FText::AsNumber(FMath::CeilToInt(GetCost(Members))));
	const FText Reason = GetUnavailableReason(Player, Spot);
	if (!Reason.IsEmpty())
	{
		return Reason;
	}
	return IsOnCooldown(Spot) ? CooldownSuffix(Prompt) : Prompt;
}

bool UCrewMomentActivity_Meal::Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out)
{
	UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	ICrewMomentsCrew* Crew = Moments ? Moments->GetCrew() : nullptr;
	if (!Crew || !GetUnavailableReason(Player, Spot).IsEmpty() || IsOnCooldown(Spot))
	{
		return false;
	}
	const TArray<FCrewMomentMember> Table = Moments->GetAwakeCrew();
	if (!Crew->TakeStock(GetResource(), GetCost(Table.Num())))
	{
		return false;
	}
	const float Relief = ReliefPerMember01 + TogethernessBonus01 * static_cast<float>(FMath::Max(0, Table.Num() - MinMembers));
	for (const FCrewMomentMember& Member : Table)
	{
		Out.Participants.Add(Member.Id);
		Out.Relief.Add(Member.Id, Relief);
	}
	Out.SceneContexts.AddTag(GetContextTag());
	return true;
}

// --- Music ------------------------------------------------------------------------------------

FGameplayTag UCrewMomentActivity_Music::GetDefaultContext() const
{
	return CrewMomentsTags::Moment_Music;
}

UCrewMomentActivity_Music::UCrewMomentActivity_Music()
{
	CooldownHours = 4.f;
	ReliefPerMember01 = 0.06f;
}

UItemDefinition* UCrewMomentActivity_Music::PickRecord(AActor* Player, bool& bOutNew) const
{
	bOutNew = false;
	const UCrewMomentsSubsystem* Moments = GetMoments(Player);
	const TArray<UItemDefinition*> Collection = Moments ? Moments->GetRecords() : TArray<UItemDefinition*>();
	for (UItemDefinition* Carried : CrewMomentsPrivate::CarriedWith<UCrewRecordFragment>(Player))
	{
		if (!Collection.Contains(Carried))
		{
			bOutNew = true;
			return Carried;
		}
	}
	return Collection.Num() > 0 ? Collection[NextIndex % Collection.Num()] : nullptr;
}

FText UCrewMomentActivity_Music::GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const
{
	bool bNew = false;
	if (!PickRecord(Player, bNew))
	{
		return GameText::Get(TEXT("CrewMoments.Music.None"), LOCTEXT("NoRecord", "Record player (no record)"));
	}
	return FText::GetEmpty();
}

FText UCrewMomentActivity_Music::GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const
{
	bool bNew = false;
	const UItemDefinition* Record = PickRecord(Player, bNew);
	if (!Record)
	{
		return GetUnavailableReason(Player, Spot);
	}
	const UCrewRecordFragment* Fragment = Record->FindFragment<UCrewRecordFragment>();
	const FText Title = Fragment && !Fragment->Title.IsEmpty() ? Fragment->Title : Record->DisplayName;
	const FText Prompt = bNew
		? FText::Format(GameText::Get(TEXT("CrewMoments.Music.Add"), LOCTEXT("AddRecord", "Put on {0} (new record)")), Title)
		: FText::Format(GameText::Get(TEXT("CrewMoments.Music.Play"), LOCTEXT("PlayRecord", "Put on {0}")), Title);
	return IsOnCooldown(Spot) ? CooldownSuffix(Prompt) : Prompt;
}

bool UCrewMomentActivity_Music::Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out)
{
	UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	bool bNew = false;
	UItemDefinition* Record = PickRecord(Player, bNew);
	const UCrewRecordFragment* Fragment = Record ? Record->FindFragment<UCrewRecordFragment>() : nullptr;
	if (!Moments || !Fragment)
	{
		return false;
	}
	if (bNew)
	{
		// Into the collection for good: it stays by the record player.
		CrewMomentsPrivate::RemoveOne(Player, Record);
		Moments->AddRecord(Record);
		NextIndex = Moments->GetRecords().IndexOfByKey(Record) + 1;
	}
	else
	{
		++NextIndex;
	}
	Out.Music = Fragment->Music;
	Out.bCounts = !IsOnCooldown(Spot);
	if (!Out.bCounts)
	{
		return true;
	}
	for (const FCrewMomentMember& Member : Moments->GetAwakeCrew())
	{
		Out.Participants.Add(Member.Id);
		Out.Relief.Add(Member.Id, ReliefPerMember01 + (Fragment->FavouriteOf.Contains(Member.Id) ? Fragment->FavouriteRelief01 : 0.f));
		if (Out.FocusMember.IsNone() && Fragment->FavouriteOf.Contains(Member.Id))
		{
			Out.FocusMember = Member.Id;
		}
	}
	Out.SceneContexts.AddTag(GetContextTag());
	if (Fragment->SceneContext.IsValid())
	{
		Out.SceneContexts.AddTag(Fragment->SceneContext);
	}
	return true;
}

// --- Keepsake ---------------------------------------------------------------------------------

FGameplayTag UCrewMomentActivity_Keepsake::GetDefaultContext() const
{
	return CrewMomentsTags::Moment_Keepsake;
}

UCrewMomentActivity_Keepsake::UCrewMomentActivity_Keepsake()
{
	CooldownHours = 0.f;
}

UItemDefinition* UCrewMomentActivity_Keepsake::FindKeepsake(AActor* Player, bool& bOutOwnerHere) const
{
	bOutOwnerHere = false;
	const UCrewMomentsSubsystem* Moments = GetMoments(Player);
	const TArray<FCrewMomentMember> Awake = Moments ? Moments->GetAwakeCrew() : TArray<FCrewMomentMember>();
	UItemDefinition* First = nullptr;
	for (UItemDefinition* Item : CrewMomentsPrivate::CarriedWith<UCrewKeepsakeFragment>(Player))
	{
		const FName Owner = Item->FindFragment<UCrewKeepsakeFragment>()->OwnerId;
		if (Awake.ContainsByPredicate([Owner](const FCrewMomentMember& M) { return M.Id == Owner; }))
		{
			bOutOwnerHere = true;
			return Item;
		}
		First = First ? First : Item;
	}
	return First;
}

FText UCrewMomentActivity_Keepsake::GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const
{
	bool bOwnerHere = false;
	const UItemDefinition* Item = FindKeepsake(Player, bOwnerHere);
	if (!Item)
	{
		return GameText::Get(TEXT("CrewMoments.Keepsake.None"), LOCTEXT("NoKeepsake", "Crew lockers"));
	}
	if (!bOwnerHere)
	{
		const UCrewMomentsSubsystem* Moments = GetMoments(Spot);
		FCrewMomentMember Owner;
		const FName OwnerId = Item->FindFragment<UCrewKeepsakeFragment>()->OwnerId;
		const FText OwnerName = Moments && Moments->FindMember(OwnerId, Owner) ? Owner.Name : FText::FromName(OwnerId);
		return FText::Format(GameText::Get(TEXT("CrewMoments.Keepsake.Absent"), LOCTEXT("OwnerAbsent", "{0}: {1} is not here")), Item->DisplayName, OwnerName);
	}
	return FText::GetEmpty();
}

FText UCrewMomentActivity_Keepsake::GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const
{
	const FText Reason = GetUnavailableReason(Player, Spot);
	if (!Reason.IsEmpty())
	{
		return Reason;
	}
	bool bOwnerHere = false;
	const UItemDefinition* Item = FindKeepsake(Player, bOwnerHere);
	FCrewMomentMember Owner;
	const UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	if (Moments)
	{
		Moments->FindMember(Item->FindFragment<UCrewKeepsakeFragment>()->OwnerId, Owner);
	}
	return FText::Format(GameText::Get(TEXT("CrewMoments.Keepsake.Give"), LOCTEXT("GiveBack", "Give {0} back to {1}")), Item->DisplayName, Owner.Name);
}

bool UCrewMomentActivity_Keepsake::Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out)
{
	UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	bool bOwnerHere = false;
	UItemDefinition* Item = FindKeepsake(Player, bOwnerHere);
	if (!Moments || !Item || !bOwnerHere)
	{
		return false;
	}
	const UCrewKeepsakeFragment* Fragment = Item->FindFragment<UCrewKeepsakeFragment>();
	CrewMomentsPrivate::RemoveOne(Player, Item);
	for (const FCrewMomentMember& Member : Moments->GetAwakeCrew())
	{
		Out.Participants.Add(Member.Id);
		Out.Relief.Add(Member.Id, Member.Id == Fragment->OwnerId ? Fragment->OwnerRelief01 : Fragment->OthersRelief01);
	}
	Out.FocusMember = Fragment->OwnerId;
	Out.SceneContexts.AddTag(GetContextTag());
	if (Fragment->SceneContext.IsValid())
	{
		Out.SceneContexts.AddTag(Fragment->SceneContext);
	}
	return true;
}

// --- Rest -------------------------------------------------------------------------------------

FGameplayTag UCrewMomentActivity_Rest::GetDefaultContext() const
{
	return CrewMomentsTags::Moment_Rest;
}

UCrewMomentActivity_Rest::UCrewMomentActivity_Rest()
{
	CooldownHours = 0.f;
	ReliefPerMember01 = 0.1f;
}

bool UCrewMomentActivity_Rest::PickSleeper(const UObject* WorldContext, FCrewMomentMember& OutMember) const
{
	const UCrewMomentsSubsystem* Moments = GetMoments(WorldContext);
	if (!Moments)
	{
		return false;
	}
	if (!OwnerId.IsNone())
	{
		return Moments->FindMember(OwnerId, OutMember);
	}
	float Worst = -1.f;
	for (const FCrewMomentMember& Member : Moments->GetAwakeCrew())
	{
		if (Member.Stress01 + Member.Fatigue01 > Worst)
		{
			Worst = Member.Stress01 + Member.Fatigue01;
			OutMember = Member;
		}
	}
	return Worst >= 0.f;
}

FText UCrewMomentActivity_Rest::GetUnavailableReason(AActor* Player, const ACrewMomentSpot* Spot) const
{
	FCrewMomentMember Sleeper;
	if (!PickSleeper(Spot, Sleeper))
	{
		return CrewMomentsPrivate::NoCrew();
	}
	if (!Sleeper.bAwake)
	{
		return FText::Format(GameText::Get(TEXT("CrewMoments.Rest.Asleep"), LOCTEXT("Asleep", "{0} is asleep")), Sleeper.Name);
	}
	return FText::GetEmpty();
}

FText UCrewMomentActivity_Rest::GetPrompt(AActor* Player, const ACrewMomentSpot* Spot) const
{
	const FText Reason = GetUnavailableReason(Player, Spot);
	if (!Reason.IsEmpty())
	{
		return Reason;
	}
	FCrewMomentMember Sleeper;
	PickSleeper(Spot, Sleeper);
	return FText::Format(GameText::Get(TEXT("CrewMoments.Rest.Prompt"), LOCTEXT("RestPrompt", "Let {0} sleep ({1} h)")), Sleeper.Name, FText::AsNumber(FMath::RoundToInt(Hours)));
}

bool UCrewMomentActivity_Rest::Run(AActor* Player, ACrewMomentSpot* Spot, FCrewMomentOutcome& Out)
{
	UCrewMomentsSubsystem* Moments = GetMoments(Spot);
	ICrewMomentsCrew* Crew = Moments ? Moments->GetCrew() : nullptr;
	FCrewMomentMember Sleeper;
	if (!Crew || !GetUnavailableReason(Player, Spot).IsEmpty() || !PickSleeper(Spot, Sleeper))
	{
		return false;
	}
	// The scene (a word before sleeping) is said before the provider puts them to bed.
	Out.Participants.Add(Sleeper.Id);
	Out.Relief.Add(Sleeper.Id, ReliefPerMember01);
	Out.FocusMember = Sleeper.Id;
	Out.SceneContexts.AddTag(GetContextTag());
	return Crew->SendToRest(Sleeper.Id, Hours);
}

#undef LOCTEXT_NAMESPACE
