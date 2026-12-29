#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CrewTalentBook.h"
#include "CrewTalentsSettings.h"
#include "CrewTalentsSubsystem.h"
#include "CrewTalentsTags.h"
#include "NativeGameplayTags.h"
#include "StructUtils/InstancedStruct.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameCheckTalents_Dark, "GameCheck.CrewTalents.Dark");

namespace CrewTalentsTests
{
	static const FName Mechanic(TEXT("GameCheckMechanic"));
	static const FName Friend(TEXT("GameCheckFriend"));

	/** A mechanic who works twice as fast, half as fast in the dark; one possible injury. */
	static UCrewTalentBook* MakeBook(FGameTestObjects& Objects)
	{
		UCrewTalentBook* Book = Objects.Make<UCrewTalentBook>();
		const auto AddTalent = [Book](FName Id, ECrewTalentKind Kind, float WorkSpeed) -> FCrewTalent&
		{
			FCrewTalent& Talent = Book->Talents.AddDefaulted_GetRef();
			Talent.Id = Id;
			Talent.Kind = Kind;
			FCrewStatEffect& Effect = Talent.Effects.AddDefaulted_GetRef();
			Effect.Stat = CrewTalentsTags::Stat_WorkSpeed;
			Effect.Multiplier = WorkSpeed;
			return Talent;
		};
		AddTalent(TEXT("Handy"), ECrewTalentKind::Talent, 2.f);
		AddTalent(TEXT("AfraidOfTheDark"), ECrewTalentKind::Fear, 0.5f).Context.AddTag(TAG_GameCheckTalents_Dark);
		AddTalent(TEXT("BrokenArm"), ECrewTalentKind::Injury, 0.5f).Days = 2.f;
		FCrewMemberTalents& Member = Book->Members.AddDefaulted_GetRef();
		Member.MemberId = Mechanic;
		Member.Talents = { FName(TEXT("Handy")), FName(TEXT("AfraidOfTheDark")) };
		return Book;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckCrewTalentsStats, "GameCheck.CrewTalents.Stats", GameTest::Flags)
bool FGameCheckCrewTalentsStats::RunTest(const FString& Parameters)
{
	using namespace CrewTalentsTests;
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UCrewTalentsSubsystem* Talents = Test.Begin(*this) ? Test.Game<UCrewTalentsSubsystem>() : nullptr;
	if (!Talents)
	{
		return false;
	}
	Talents->SetBook(MakeBook(Objects));
	const FGameplayTagContainer Lit;
	const FGameplayTagContainer Dark(TAG_GameCheckTalents_Dark);
	const auto Speed = [Talents](const FGameplayTagContainer& Where) { return Talents->GetStat(Mechanic, CrewTalentsTags::Stat_WorkSpeed, Where); };

	TestEqual(TEXT("Works twice as fast"), Speed(Lit), 2.f, 0.001f);
	TestEqual(TEXT("Not in the dark"), Speed(Dark), 1.f, 0.001f);
	TestEqual(TEXT("Nobody special"), Talents->GetStat(Friend, CrewTalentsTags::Stat_WorkSpeed, Lit), 1.f, 0.001f);

	TestTrue(TEXT("Hurt"), Talents->Injure(Mechanic, 1));
	TestEqual(TEXT("Slower with a broken arm"), Speed(Lit), 1.f, 0.001f);
	Talents->PassDays(3.f);
	TestEqual(TEXT("Healed after a few days"), Speed(Lit), 2.f, 0.001f);

	AActor* Body = Test.Spawn<AActor>();
	Talents->SetSurroundings(Lit);
	Talents->SetCondition(0.f, 0.f);
	Talents->SetControlled(Mechanic, Body);
	TestEqual(TEXT("The player gets the talents of the one they play"), Talents->GetPawnStat(Body, CrewTalentsTags::Stat_WorkSpeed), 2.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckCrewTalentsExperience, "GameCheck.CrewTalents.Experience", GameTest::Flags)
bool FGameCheckCrewTalentsExperience::RunTest(const FString& Parameters)
{
	using namespace CrewTalentsTests;
	FGameTestObjects Objects;
	FGameTestWorld Test;
	UCrewTalentsSubsystem* Talents = Test.Begin(*this) ? Test.Game<UCrewTalentsSubsystem>() : nullptr;
	if (!Talents)
	{
		return false;
	}
	Talents->SetBook(MakeBook(Objects));
	TestEqual(TEXT("Level one"), Talents->GetLevel(Mechanic), 1);
	Talents->AddExperience(Mechanic, GetDefault<UCrewTalentsSettings>()->ExperiencePerLevel * 1.01f);
	TestEqual(TEXT("Level two"), Talents->GetLevel(Mechanic), 2);
	TestTrue(TEXT("Better at it"), Talents->GetStat(Mechanic, CrewTalentsTags::Stat_WorkSpeed, FGameplayTagContainer()) > 2.f);

	Talents->AddBond(Mechanic, Friend, 0.4f);
	const FInstancedStruct Saved = ISaveable::Execute_CaptureState(Talents);
	Talents->AddBond(Friend, Mechanic, 10.f);
	TestEqual(TEXT("A bond goes both ways, one at most"), Talents->GetBond(Mechanic, Friend), 1.f, 0.001f);
	Talents->AddExperience(Mechanic, 100000.f);
	TestEqual(TEXT("There is a last level"), Talents->GetLevel(Mechanic), GetDefault<UCrewTalentsSettings>()->MaxLevel);

	ISaveable::Execute_RestoreState(Talents, Saved);
	TestEqual(TEXT("The save remembers the level"), Talents->GetLevel(Mechanic), 2);
	TestEqual(TEXT("And the bond"), Talents->GetBond(Friend, Mechanic), 0.4f, 0.001f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
