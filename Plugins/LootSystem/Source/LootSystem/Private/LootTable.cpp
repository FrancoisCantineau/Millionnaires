#include "LootTable.h"

#include "ItemDefinition.h"
#include "LootSystemLog.h"

#define LOCTEXT_NAMESPACE "LootSystem"

namespace
{
	constexpr int32 MaxSubTableDepth = 6;

	bool EntryApplies(const FLootTableEntry& Entry, const FGameplayTagContainer& ContainerTags)
	{
		if (!Entry.Item && !Entry.SubTable)
		{
			return false;
		}
		return Entry.OnlyInContainers.IsEmpty() || ContainerTags.HasAny(Entry.OnlyInContainers);
	}

	int32 RollQuantity(int32 Min, int32 Max, FRandomStream& Stream)
	{
		Min = FMath::Max(1, Min);
		Max = FMath::Max(Min, Max);
		return Stream.RandRange(Min, Max);
	}
}

FRandomStream ULootLibrary::MakeStream(int32 Seed)
{
	FRandomStream Stream;
	if (Seed >= 0)
	{
		Stream.Initialize(Seed);
	}
	else
	{
		Stream.GenerateNewSeed();
	}
	return Stream;
}

void ULootLibrary::AddDrop(TArray<FLootDrop>& Drops, UItemDefinition* Item, int32 Quantity)
{
	if (!Item || Quantity <= 0)
	{
		return;
	}
	for (FLootDrop& Drop : Drops)
	{
		if (Drop.Item == Item)
		{
			Drop.Quantity += Quantity;
			return;
		}
	}
	FLootDrop& NewDrop = Drops.AddDefaulted_GetRef();
	NewDrop.Item = Item;
	NewDrop.Quantity = Quantity;
}

void ULootLibrary::RollTable(const ULootTable* Table, const FGameplayTagContainer& ContainerTags, FRandomStream& Stream, TArray<FLootDrop>& OutDrops, int32 Depth)
{
	if (!Table)
	{
		return;
	}
	if (Depth > MaxSubTableDepth)
	{
		UE_LOG(LogLoot, Warning, TEXT("Loot table %s: sub-tables nested too deep (loop?), stopped."), *Table->GetName());
		return;
	}

	auto GiveEntry = [&](const FLootTableEntry& Entry)
	{
		if (Entry.SubTable)
		{
			RollTable(Entry.SubTable, ContainerTags, Stream, OutDrops, Depth + 1);
		}
		else
		{
			AddDrop(OutDrops, Entry.Item, RollQuantity(Entry.MinQuantity, Entry.MaxQuantity, Stream));
		}
	};

	for (const FLootTableEntry& Entry : Table->Guaranteed)
	{
		if (EntryApplies(Entry, ContainerTags))
		{
			GiveEntry(Entry);
		}
	}

	// Lines usable in this container.
	TArray<int32> Usable;
	for (int32 Index = 0; Index < Table->Entries.Num(); ++Index)
	{
		const FLootTableEntry& Entry = Table->Entries[Index];
		if (Entry.Weight > 0.f && EntryApplies(Entry, ContainerTags))
		{
			Usable.Add(Index);
		}
	}

	const int32 MinRolls = FMath::Max(0, Table->MinRolls);
	const int32 Rolls = Stream.RandRange(MinRolls, FMath::Max(MinRolls, Table->MaxRolls));
	for (int32 Roll = 0; Roll < Rolls && Usable.Num() > 0; ++Roll)
	{
		float Total = FMath::Max(0.f, Table->EmptyWeight);
		for (const int32 Index : Usable)
		{
			Total += Table->Entries[Index].Weight;
		}
		if (Total <= 0.f)
		{
			break;
		}

		float Pick = Stream.FRandRange(0.f, Total);
		int32 Picked = INDEX_NONE;
		for (int32 UsableIndex = 0; UsableIndex < Usable.Num(); ++UsableIndex)
		{
			Pick -= Table->Entries[Usable[UsableIndex]].Weight;
			if (Pick <= 0.f)
			{
				Picked = UsableIndex;
				break;
			}
		}
		if (Picked == INDEX_NONE)
		{
			continue; // "nothing" won this pick
		}

		GiveEntry(Table->Entries[Usable[Picked]]);
		if (Table->bNoDuplicates)
		{
			Usable.RemoveAt(Picked);
		}
	}
}

void ULootLibrary::RollCandidateList(const TArray<FLootCandidate>& Candidates, int32 Rolls, float EmptyWeight, FRandomStream& Stream, TArray<FLootDrop>& OutDrops)
{
	float Total = FMath::Max(0.f, EmptyWeight);
	for (const FLootCandidate& Candidate : Candidates)
	{
		if (Candidate.Item && Candidate.Weight > 0.f)
		{
			Total += Candidate.Weight;
		}
	}
	if (Total <= 0.f)
	{
		return;
	}

	for (int32 Roll = 0; Roll < Rolls; ++Roll)
	{
		float Pick = Stream.FRandRange(0.f, Total);
		for (const FLootCandidate& Candidate : Candidates)
		{
			if (!Candidate.Item || Candidate.Weight <= 0.f)
			{
				continue;
			}
			Pick -= Candidate.Weight;
			if (Pick <= 0.f)
			{
				AddDrop(OutDrops, Candidate.Item, RollQuantity(Candidate.MinQuantity, Candidate.MaxQuantity, Stream));
				break;
			}
		}
	}
}

TArray<FLootDrop> ULootLibrary::RollLootTable(const ULootTable* Table, FGameplayTagContainer ContainerTags, int32 Seed)
{
	TArray<FLootDrop> Drops;
	FRandomStream Stream = MakeStream(Seed);
	RollTable(Table, ContainerTags, Stream, Drops);
	return Drops;
}

TArray<FLootDrop> ULootLibrary::RollCandidates(const TArray<FLootCandidate>& Candidates, int32 Rolls, float EmptyWeight, int32 Seed)
{
	TArray<FLootDrop> Drops;
	FRandomStream Stream = MakeStream(Seed);
	RollCandidateList(Candidates, Rolls, EmptyWeight, Stream, Drops);
	return Drops;
}

FText ULootLibrary::DescribeDrops(const TArray<FLootDrop>& Drops, int32 MaxShown)
{
	TArray<FText> Parts;
	int32 Hidden = 0;
	for (const FLootDrop& Drop : Drops)
	{
		if (!Drop.Item || Drop.Quantity <= 0)
		{
			continue;
		}
		if (Parts.Num() >= FMath::Max(1, MaxShown))
		{
			++Hidden;
			continue;
		}
		Parts.Add(Drop.Quantity > 1
			? FText::Format(LOCTEXT("DropWithQuantity", "{0} x{1}"), Drop.Item->DisplayName, FText::AsNumber(Drop.Quantity))
			: Drop.Item->DisplayName);
	}
	if (Hidden > 0)
	{
		Parts.Add(FText::Format(LOCTEXT("MoreDrops", "+{0}"), FText::AsNumber(Hidden)));
	}
	return FText::Join(LOCTEXT("DropSeparator", ", "), Parts);
}

#undef LOCTEXT_NAMESPACE
