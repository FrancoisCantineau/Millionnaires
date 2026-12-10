#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "CrewRescueTypes.generated.h"

class AActor;
class UItemDefinition;
class USoundBase;

/** A spoken line: voice + subtitle. */
USTRUCT(BlueprintType)
struct CREWRESCUE_API FCrewLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	TObjectPtr<USoundBase> Voice = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew", meta = (MultiLine = true))
	FText Subtitle;
};

/**
 * Something a crewmate needs before joining. Subclass in C++ or Blueprint for new demands
 * (a weapon, a quest step...).
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class CREWRESCUE_API UCrewRecruitRequirement : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Crew")
	bool IsMet(AActor* Crewmate, AActor* Recruiter) const;
	virtual bool IsMet_Implementation(AActor* Crewmate, AActor* Recruiter) const { return true; }

	/** Called once all requirements are met, when the crewmate joins (take the item...). */
	UFUNCTION(BlueprintNativeEvent, Category = "Crew")
	void Fulfil(AActor* Crewmate, AActor* Recruiter);
	virtual void Fulfil_Implementation(AActor* Crewmate, AActor* Recruiter) {}

	/** What the prompt says while unmet ("Il lui faut une trousse de soins"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FText UnmetText;

	/** Said by the crewmate when asked while unmet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FCrewLine UnmetLine;
};

/** The crewmate wants an item (a medkit for a wound, food, a weapon to feel safe). */
UCLASS(meta = (DisplayName = "Give an item"))
class CREWRESCUE_API UCrewRequirement_GiveItem : public UCrewRecruitRequirement
{
	GENERATED_BODY()

public:
	/** This exact item... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	TObjectPtr<UItemDefinition> Item = nullptr;

	/** ...or any item of this category (Item.Medical...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	FGameplayTag ItemCategory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	/** The item is handed over (taken from the recruiter). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	bool bConsume = true;

	virtual bool IsMet_Implementation(AActor* Crewmate, AActor* Recruiter) const override;
	virtual void Fulfil_Implementation(AActor* Crewmate, AActor* Recruiter) override;

private:
	UItemDefinition* FindMatchingItem(const AActor* Recruiter) const;
};

/** The crewmate only follows once its room (a lockable actor: door, hatch) is open. */
UCLASS(meta = (DisplayName = "Room unlocked"))
class CREWRESCUE_API UCrewRequirement_RoomUnlocked : public UCrewRecruitRequirement
{
	GENERATED_BODY()

public:
	/** Empty = the RoomDoor of the crewmate's component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crew")
	TSoftObjectPtr<AActor> Room;

	virtual bool IsMet_Implementation(AActor* Crewmate, AActor* Recruiter) const override;
};
