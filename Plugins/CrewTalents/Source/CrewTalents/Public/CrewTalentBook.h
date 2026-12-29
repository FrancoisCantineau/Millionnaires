#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CrewTalentBook.generated.h"

UENUM(BlueprintType)
enum class ECrewTalentKind : uint8
{
	/** What they do for a living. Gets better with experience. The first one names them. */
	Job,
	/** Something they are good at. Gets better with experience too. */
	Talent,
	/** Something that holds them back. Weighs less with experience. */
	Flaw,
	/** A flaw that only shows somewhere. Weighs less with experience. */
	Fear,
	/** Given by a bad day, gone after some rest. */
	Injury
};

/** One number changed by a talent. */
USTRUCT(BlueprintType)
struct CREWTALENTS_API FCrewStatEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent", meta = (Categories = "Crew.Stat"))
	FGameplayTag Stat;

	/** 1.25 = 25 % more. Several talents multiply together. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent", meta = (ClampMin = "0.05"))
	float Multiplier = 1.f;

	/** For the others of the team instead of the owner (a nurse makes them hurt less). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent")
	bool bOnTeammates = false;
};

/** A job, a talent, a flaw, a fear or an injury. */
USTRUCT(BlueprintType)
struct CREWTALENTS_API FCrewTalent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent")
	FName Id;

	/** Short, it goes on a line: "Claustrophobic". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent")
	FText Name;

	/** One sentence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent")
	ECrewTalentKind Kind = ECrewTalentKind::Talent;

	/** Only counts in a context with one of these tags (a trait of the place, a kind of job, alone...). Empty = always. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent")
	FGameplayTagContainer Context;

	/** Added to the chance of a team this member is in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float Chance01 = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent", meta = (TitleProperty = "Stat"))
	TArray<FCrewStatEffect> Effects;

	/** Injuries: days before it is gone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talent", meta = (ClampMin = "0.0"))
	float Days = 2.f;

	bool Applies(const FGameplayTagContainer& Where) const { return Context.IsEmpty() || Where.HasAny(Context); }
	bool IsWeakness() const { return Kind == ECrewTalentKind::Flaw || Kind == ECrewTalentKind::Fear || Kind == ECrewTalentKind::Injury; }
};

USTRUCT(BlueprintType)
struct CREWTALENTS_API FCrewMemberTalents
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Member")
	FName MemberId;

	/** Ids of the talents of the book. The job first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Member")
	TArray<FName> Talents;
};

/** What two members are to each other. The order of the two does not matter. */
USTRUCT(BlueprintType)
struct CREWTALENTS_API FCrewBond
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Bond")
	FName MemberA;

	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Bond")
	FName MemberB;

	/** -1 = cannot stand each other, 1 = would die for each other. */
	UPROPERTY(SaveGame, EditAnywhere, BlueprintReadWrite, Category = "Bond", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float Value = 0.f;

	bool IsBetween(FName A, FName B) const { return (MemberA == A && MemberB == B) || (MemberA == B && MemberB == A); }
};

/** Everything about the characters of a group, in one place: easy to read, to balance, to replace. */
UCLASS(BlueprintType)
class CREWTALENTS_API UCrewTalentBook : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book", meta = (TitleProperty = "Id"))
	TArray<FCrewTalent> Talents;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book", meta = (TitleProperty = "MemberId"))
	TArray<FCrewMemberTalents> Members;

	/** Bonds at the start of the game; the ones not listed start at 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Book")
	TArray<FCrewBond> Bonds;

	const FCrewTalent* FindTalent(FName Id) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
