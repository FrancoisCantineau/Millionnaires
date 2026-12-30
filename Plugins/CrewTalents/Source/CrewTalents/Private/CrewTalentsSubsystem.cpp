#include "CrewTalentsSubsystem.h"

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "CrewTalentsSettings.h"
#include "CrewTalentsTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Logging/LogMacros.h"
#include "StructUtils/InstancedStruct.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "CrewTalents"

DEFINE_LOG_CATEGORY_STATIC(LogCrewTalents, Log, All);

UCrewTalentsSubsystem* UCrewTalentsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UCrewTalentsSubsystem>() : nullptr;
}

void UCrewTalentsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UGlobalSaveableRegistrySubsystem* Registry = Collection.InitializeDependency<UGlobalSaveableRegistrySubsystem>();
	Super::Initialize(Collection);

	Book = GetDefault<UCrewTalentsSettings>()->Book.LoadSynchronous();
	if (!Book)
	{
		UE_LOG(LogCrewTalents, Log, TEXT("No talent book (Project Settings > Crew Talents): everybody is the same."));
	}
	if (Registry)
	{
		Registry->RegisterGlobalSaveable(TEXT("CrewTalents"), this);
	}
}

void UCrewTalentsSubsystem::SetBook(UCrewTalentBook* InBook)
{
	Book = InBook;
}

// ---- Who they are -------------------------------------------------------------------------------

const FCrewMemberRecord* UCrewTalentsSubsystem::FindRecord(FName MemberId) const
{
	return State.Members.FindByPredicate([MemberId](const FCrewMemberRecord& Record) { return Record.MemberId == MemberId; });
}

FCrewMemberRecord& UCrewTalentsSubsystem::FindOrAddRecord(FName MemberId)
{
	if (FCrewMemberRecord* Found = State.Members.FindByPredicate([MemberId](const FCrewMemberRecord& Record) { return Record.MemberId == MemberId; }))
	{
		return *Found;
	}
	FCrewMemberRecord& Added = State.Members.AddDefaulted_GetRef();
	Added.MemberId = MemberId;
	return Added;
}

TArray<const FCrewTalent*> UCrewTalentsSubsystem::GetTalents(FName MemberId) const
{
	TArray<const FCrewTalent*> Result;
	if (!Book || MemberId.IsNone())
	{
		return Result;
	}
	auto Add = [this, &Result](FName Id)
	{
		if (const FCrewTalent* Talent = Book->FindTalent(Id))
		{
			Result.Add(Talent);
		}
	};
	if (const FCrewMemberTalents* Member = Book->Members.FindByPredicate([MemberId](const FCrewMemberTalents& M) { return M.MemberId == MemberId; }))
	{
		for (const FName& Id : Member->Talents)
		{
			Add(Id);
		}
	}
	if (const FCrewMemberRecord* Record = FindRecord(MemberId))
	{
		for (const FCrewInjury& Injury : Record->Injuries)
		{
			Add(Injury.Talent);
		}
	}
	return Result;
}

FText UCrewTalentsSubsystem::GetJobName(FName MemberId) const
{
	for (const FCrewTalent* Talent : GetTalents(MemberId))
	{
		if (Talent->Kind == ECrewTalentKind::Job)
		{
			return Talent->Name;
		}
	}
	return FText::GetEmpty();
}

float UCrewTalentsSubsystem::GetStrength(const FCrewTalent& Talent, int32 Level) const
{
	const UCrewTalentsSettings* Settings = GetDefault<UCrewTalentsSettings>();
	const float Above = static_cast<float>(FMath::Max(0, Level - 1));
	switch (Talent.Kind)
	{
	case ECrewTalentKind::Job:
	case ECrewTalentKind::Talent:
		return 1.f + Settings->TalentGainPerLevel * Above;
	case ECrewTalentKind::Flaw:
	case ECrewTalentKind::Fear:
		return FMath::Max(0.f, 1.f - Settings->FlawReliefPerLevel * Above);
	default:
		return 1.f;
	}
}

float UCrewTalentsSubsystem::GetStat(FName MemberId, FGameplayTag Stat, const FGameplayTagContainer& Context) const
{
	const int32 Level = GetLevel(MemberId);
	float Result = 1.f;
	for (const FCrewTalent* Talent : GetTalents(MemberId))
	{
		if (!Talent->Applies(Context))
		{
			continue;
		}
		for (const FCrewStatEffect& Effect : Talent->Effects)
		{
			if (Effect.Stat == Stat && !Effect.bOnTeammates)
			{
				Result *= FMath::Max(0.05f, 1.f + (Effect.Multiplier - 1.f) * GetStrength(*Talent, Level));
			}
		}
	}
	return Result;
}

FGameplayTagContainer UCrewTalentsSubsystem::WithTeam(const FGameplayTagContainer& Context, const TArray<FName>& Team)
{
	FGameplayTagContainer Result = Context;
	Result.AddTag(Team.Num() > 1 ? CrewTalentsTags::Context_Team : CrewTalentsTags::Context_Alone);
	return Result;
}

float UCrewTalentsSubsystem::GetStatInTeam(FName MemberId, FGameplayTag Stat, const FGameplayTagContainer& Context, const TArray<FName>& Team) const
{
	const FGameplayTagContainer Where = WithTeam(Context, Team);
	float Result = GetStat(MemberId, Stat, Where);
	for (const FName& Other : Team)
	{
		if (Other == MemberId)
		{
			continue;
		}
		const int32 Level = GetLevel(Other);
		for (const FCrewTalent* Talent : GetTalents(Other))
		{
			if (!Talent->Applies(Where))
			{
				continue;
			}
			for (const FCrewStatEffect& Effect : Talent->Effects)
			{
				if (Effect.Stat == Stat && Effect.bOnTeammates)
				{
					Result *= FMath::Max(0.05f, 1.f + (Effect.Multiplier - 1.f) * GetStrength(*Talent, Level));
				}
			}
		}
	}
	return Result;
}

TArray<FCrewReason> UCrewTalentsSubsystem::GetTeamReasons(const TArray<FName>& Team, const FGameplayTagContainer& Context) const
{
	const UCrewTalentsSettings* Settings = GetDefault<UCrewTalentsSettings>();
	TArray<FCrewReason> Result;
	const FGameplayTagContainer Where = WithTeam(Context, Team);
	for (const FName& Member : Team)
	{
		const int32 Level = GetLevel(Member);
		for (const FCrewTalent* Talent : GetTalents(Member))
		{
			if (Talent->Applies(Where) && !FMath::IsNearlyZero(Talent->Chance01))
			{
				FCrewReason& Reason = Result.AddDefaulted_GetRef();
				Reason.Name = Talent->Name;
				Reason.Chance01 = Talent->Chance01 * GetStrength(*Talent, Level);
			}
		}
	}

	float Friends = 0.f;
	float Rivals = 0.f;
	for (int32 A = 0; A < Team.Num(); ++A)
	{
		for (int32 B = A + 1; B < Team.Num(); ++B)
		{
			const float Bond = GetBond(Team[A], Team[B]);
			if (FMath::Abs(Bond) >= Settings->BondFrom)
			{
				(Bond > 0.f ? Friends : Rivals) += Bond * Settings->BondChance01;
			}
		}
	}
	if (Friends > 0.f)
	{
		FCrewReason& Reason = Result.AddDefaulted_GetRef();
		Reason.Name = GameText::Get(TEXT("CrewTalents.Friends"), LOCTEXT("Friends", "Good friends"));
		Reason.Chance01 = Friends;
	}
	if (Rivals < 0.f)
	{
		FCrewReason& Reason = Result.AddDefaulted_GetRef();
		Reason.Name = GameText::Get(TEXT("CrewTalents.Rivals"), LOCTEXT("Rivals", "Bad blood"));
		Reason.Chance01 = Rivals;
	}
	return Result;
}

// ---- Experience ---------------------------------------------------------------------------------

int32 UCrewTalentsSubsystem::GetLevel(FName MemberId) const
{
	const UCrewTalentsSettings* Settings = GetDefault<UCrewTalentsSettings>();
	const FCrewMemberRecord* Record = FindRecord(MemberId);
	const int32 Gained = Record ? FMath::FloorToInt(Record->Experience / FMath::Max(0.1f, Settings->ExperiencePerLevel)) : 0;
	return FMath::Clamp(1 + Gained, 1, FMath::Max(1, Settings->MaxLevel));
}

void UCrewTalentsSubsystem::AddExperience(FName MemberId, float Amount)
{
	// Someone the book does not know has nothing to get better at.
	if (Amount <= 0.f || GetTalents(MemberId).IsEmpty())
	{
		return;
	}
	const int32 Before = GetLevel(MemberId);
	FindOrAddRecord(MemberId).Experience += Amount;
	const int32 After = GetLevel(MemberId);
	if (After > Before)
	{
		OnLevelUp.Broadcast(MemberId, After);
		Publish(CrewTalentsTags::Event_Crew_LevelUp, MemberId, static_cast<float>(After));
	}
}

// ---- Bonds --------------------------------------------------------------------------------------

float UCrewTalentsSubsystem::GetBond(FName MemberA, FName MemberB) const
{
	auto IsPair = [MemberA, MemberB](const FCrewBond& Bond) { return Bond.IsBetween(MemberA, MemberB); };
	const FCrewBond* Start = Book ? Book->Bonds.FindByPredicate(IsPair) : nullptr;
	const FCrewBond* Learnt = State.LearntBonds.FindByPredicate(IsPair);
	return FMath::Clamp((Start ? Start->Value : 0.f) + (Learnt ? Learnt->Value : 0.f), -1.f, 1.f);
}

void UCrewTalentsSubsystem::AddBond(FName MemberA, FName MemberB, float Delta)
{
	if (MemberA.IsNone() || MemberB.IsNone() || MemberA == MemberB)
	{
		return;
	}
	// What cannot be felt any more (already 1 or -1) is not stored either.
	const float Before = GetBond(MemberA, MemberB);
	const float Change = FMath::Clamp(Before + Delta, -1.f, 1.f) - Before;
	if (FMath::IsNearlyZero(Change))
	{
		return;
	}
	FCrewBond* Learnt = State.LearntBonds.FindByPredicate([MemberA, MemberB](const FCrewBond& Bond) { return Bond.IsBetween(MemberA, MemberB); });
	if (!Learnt)
	{
		Learnt = &State.LearntBonds.AddDefaulted_GetRef();
		Learnt->MemberA = MemberA;
		Learnt->MemberB = MemberB;
	}
	Learnt->Value += Change;
}

// ---- Injuries -----------------------------------------------------------------------------------

bool UCrewTalentsSubsystem::Injure(FName MemberId, int32 Seed)
{
	if (!Book || MemberId.IsNone())
	{
		return false;
	}
	FCrewMemberRecord& Record = FindOrAddRecord(MemberId);
	TArray<const FCrewTalent*> Possible;
	for (const FCrewTalent& Talent : Book->Talents)
	{
		if (Talent.Kind == ECrewTalentKind::Injury && !Record.Injuries.ContainsByPredicate([&Talent](const FCrewInjury& Injury) { return Injury.Talent == Talent.Id; }))
		{
			Possible.Add(&Talent);
		}
	}
	if (Possible.IsEmpty())
	{
		return false;
	}
	FRandomStream Random(Seed);
	const FCrewTalent& Picked = *Possible[Random.RandRange(0, Possible.Num() - 1)];
	FCrewInjury& Added = Record.Injuries.AddDefaulted_GetRef();
	Added.Talent = Picked.Id;
	Added.DaysLeft = Picked.Days;
	OnInjured.Broadcast(MemberId, Picked);
	Publish(CrewTalentsTags::Event_Crew_Hurt, MemberId, Picked.Days);
	return true;
}

void UCrewTalentsSubsystem::PassDays(float Days)
{
	if (Days <= 0.f)
	{
		return;
	}
	for (FCrewMemberRecord& Record : State.Members)
	{
		for (FCrewInjury& Injury : Record.Injuries)
		{
			Injury.DaysLeft -= Days;
		}
		Record.Injuries.RemoveAll([](const FCrewInjury& Injury) { return Injury.DaysLeft <= 0.f; });
	}
}

// ---- The one the player is ----------------------------------------------------------------------

void UCrewTalentsSubsystem::SetControlled(FName MemberId, AActor* Pawn)
{
	Controlled = MemberId;
	ControlledPawn = Pawn;
}

void UCrewTalentsSubsystem::SetSurroundings(const FGameplayTagContainer& Tags)
{
	Surroundings = Tags;
}

void UCrewTalentsSubsystem::SetCondition(float Fatigue01, float Stress01)
{
	ControlledFatigue01 = FMath::Clamp(Fatigue01, 0.f, 1.f);
	ControlledStress01 = FMath::Clamp(Stress01, 0.f, 1.f);
}

float UCrewTalentsSubsystem::GetPawnStat(const AActor* Actor, FGameplayTag Stat) const
{
	if (!Actor || Controlled.IsNone() || Actor != ControlledPawn.Get())
	{
		return 1.f;
	}
	float Result = GetStat(Controlled, Stat, Surroundings);
	if (Stat == CrewTalentsTags::Stat_WorkSpeed || Stat == CrewTalentsTags::Stat_Aim || Stat == CrewTalentsTags::Stat_ReloadSpeed)
	{
		const UCrewTalentsSettings* Settings = GetDefault<UCrewTalentsSettings>();
		Result *= (1.f - Settings->FatigueLoss01 * ControlledFatigue01) * (1.f - Settings->StressLoss01 * ControlledStress01);
	}
	return Result;
}

float UCrewTalentsSubsystem::PawnStat(const AActor* Actor, FGameplayTag Stat)
{
	const UCrewTalentsSubsystem* Talents = Get(Actor);
	return Talents ? Talents->GetPawnStat(Actor, Stat) : 1.f;
}

// ---- Save ---------------------------------------------------------------------------------------

FInstancedStruct UCrewTalentsSubsystem::CaptureState_Implementation() const
{
	return FInstancedStruct::Make(State);
}

void UCrewTalentsSubsystem::RestoreState_Implementation(const FInstancedStruct& InState)
{
	if (const FCrewTalentsSaveData* Data = InState.GetPtr<FCrewTalentsSaveData>())
	{
		State = *Data;
	}
}

void UCrewTalentsSubsystem::Publish(const FGameplayTag& Tag, FName MemberId, float Magnitude) const
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UGameplayEventBus* Bus = GameInstance ? UGameplayEventBus::Get(GameInstance->GetWorld()) : nullptr)
	{
		Bus->PublishEventWithDetails(Tag, nullptr, FGameplayTagContainer(), Magnitude, MemberId, nullptr);
	}
}

// ---- Console ------------------------------------------------------------------------------------

namespace CrewTalentsDebug
{
	static UCrewTalentsSubsystem* Find(UWorld* World)
	{
		UCrewTalentsSubsystem* Talents = UCrewTalentsSubsystem::Get(World);
		if (!Talents)
		{
			UE_LOG(LogCrewTalents, Warning, TEXT("Start the game first."));
		}
		return Talents;
	}

	static FAutoConsoleCommandWithWorldAndArgs ListCommand(TEXT("crew.talents"), TEXT("Level, talents and injuries of a member: crew.talents <member> (nothing = the one you are)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			if (const UCrewTalentsSubsystem* Talents = Find(World))
			{
				const FName Member = Args.Num() > 0 ? FName(*Args[0]) : Talents->GetControlled();
				UE_LOG(LogCrewTalents, Display, TEXT("%s, level %d, in %s"), *Member.ToString(), Talents->GetLevel(Member), *Talents->GetSurroundings().ToStringSimple());
				for (const FCrewTalent* Talent : Talents->GetTalents(Member))
				{
					UE_LOG(LogCrewTalents, Display, TEXT("  %s%s: %s"), *Talent->Name.ToString(), Talent->Applies(Talents->GetSurroundings()) ? TEXT(" (now)") : TEXT(""), *Talent->Description.ToString());
				}
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs ExperienceCommand(TEXT("crew.xp"), TEXT("Gives experience: crew.xp <member> <amount>."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			UCrewTalentsSubsystem* Talents = Args.Num() > 0 ? Find(World) : nullptr;
			if (Talents)
			{
				Talents->AddExperience(FName(*Args[0]), Args.Num() > 1 ? FCString::Atof(*Args[1]) : 1.f);
				UE_LOG(LogCrewTalents, Display, TEXT("%s is level %d."), *Args[0], Talents->GetLevel(FName(*Args[0])));
			}
		}));

	static FAutoConsoleCommandWithWorldAndArgs HurtCommand(TEXT("crew.hurt"), TEXT("Gives an injury: crew.hurt <member>."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			UCrewTalentsSubsystem* Talents = Args.Num() > 0 ? Find(World) : nullptr;
			if (Talents && !Talents->Injure(FName(*Args[0]), FMath::Rand()))
			{
				UE_LOG(LogCrewTalents, Display, TEXT("No injury left for %s."), *Args[0]);
			}
		}));
}

#undef LOCTEXT_NAMESPACE
