#pragma once

#include "CoreMinimal.h"
#include "Behaviors/CreatureBehaviors_Core.h"
#include "CreatureBehavior.h"
#include "CreatureBehaviors_Apex.generated.h"

class UApexCreatureSubsystem;
class UApexLureComponent;
class ULightComponent;

/** Shared rules of the light eater. */
namespace ApexLight
{
	/** Lux on Player, without the light of the creature itself nor the player's own lamp. */
	APEXCREATUREAIBRIDGE_API float MeasureOnPlayer(const APawn& Player, const AActor* Creature);

	/** No wall between the two. */
	APEXCREATUREAIBRIDGE_API bool HasClearLine(const AActor& From, const FVector& To, const AActor* IgnoredTarget);
}

/**
 * Walks to the most tempting light and drinks it. It perceives nothing else: no sight, no hearing.
 * Temptation = value / (1 + distance / DistanceScale):
 *  - an active Apex Lure: its Strength, within its Radius;
 *  - a player carrying a lit light: CarriedLightValue, in line of sight within SeeLightRange, or
 *    through walls within FeelLightRange;
 *  - a player standing in the light: LitPlayerValue, in line of sight;
 *  - a lit lamp: LampValue (none in a zone without current: emergency lights do not feed it).
 * A player who goes dark leaves a memory: it walks to the last lit place, gropes around, gives up.
 * It never runs. Drinking feeds the visit (UApexCreatureSubsystem::NotifyDrank).
 * Score: Score while something tempts it (0 = let it wander).
 */
UCLASS(meta = (DisplayName = "Seek Light"))
class APEXCREATUREAIBRIDGE_API UCreatureBehavior_SeekLight : public UCreatureBehavior
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light")
	float Score = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Temptation", meta = (ClampMin = "0.0"))
	float CarriedLightValue = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Temptation", meta = (ClampMin = "0.0"))
	float LitPlayerValue = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Temptation", meta = (ClampMin = "0.0"))
	float LampValue = 1.f;

	/** At this distance a light tempts half as much (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Temptation", meta = (ClampMin = "1.0"))
	float DistanceScale = 1500.f;

	/** Another light must tempt this many times more to change its mind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Temptation", meta = (ClampMin = "1.0"))
	float Stubbornness = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Senses", meta = (ClampMin = "0.0"))
	float SeeLightRange = 4000.f;

	/** A light carried this close is felt through walls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Senses", meta = (ClampMin = "0.0"))
	float FeelLightRange = 1200.f;

	/** Lamps further than this are ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Senses", meta = (ClampMin = "0.0"))
	float LampRange = 3000.f;

	/** Lux on the player from which the player counts as lit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Senses", meta = (ClampMin = "0.0"))
	float LitThreshold = 0.3f;

	/** Close enough to drink a lamp or a lure, measured on the floor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Drink", meta = (ClampMin = "50.0"))
	float DrinkRange = 250.f;

	/** Seconds to empty an ordinary lamp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Drink", meta = (ClampMin = "0.0"))
	float LampDrinkSeconds = 3.f;

	/** Share of its hunger an ordinary lamp satisfies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Drink", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LampSatiety = 0.12f;

	/** Charge taken from a lure each second (a full one lasts 1 / this). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Drink", meta = (ClampMin = "0.01"))
	float LureDrainPerSecond = 0.07f;

	/** Seconds before it goes back to a lamp it drank or could not reach. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Drink", meta = (ClampMin = "0.0"))
	float IgnoreSeconds = 60.f;

	/** Seconds spent groping around the last lit place of the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Memory", meta = (ClampMin = "0.0"))
	float GropeSeconds = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seek Light|Memory", meta = (ClampMin = "0.0"))
	float GropeRadius = 450.f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual void OnEnter_Implementation() override;
	virtual void OnExit_Implementation() override;
	virtual void OnThink_Implementation(const FCreatureKnowledge& Knowledge) override;
	virtual FString GetDebugState() const override;

private:
	enum class EGoal : uint8 { None, Player, Memory, Lure, Lamp };

	struct FGoal
	{
		EGoal Kind = EGoal::None;
		TWeakObjectPtr<UObject> Source;
		FVector Location = FVector::ZeroVector;
		float Temptation = 0.f;
	};

	void ChooseGoal(const FCreatureKnowledge& Knowledge);
	void Consider(FGoal& Best, EGoal Kind, UObject* Source, const FVector& Location, float Value) const;
	void SetGoal(const FGoal& NewGoal);
	bool IsSourceAlive(const FGoal& InGoal) const;
	bool IsIgnored(const UObject* Source) const;
	void Ignore(UObject* Source, float Seconds);
	void GoTo(const FVector& Location);
	void Drink(float DeltaTime);
	void Grope(float DeltaTime);
	void SetHunting(bool bNewHunting);

	FGoal Goal;
	TMap<TWeakObjectPtr<UObject>, float> IgnoredUntil;
	FVector MoveGoal = FVector::ZeroVector;
	bool bHasMoveGoal = false;
	bool bHunting = false;
	float NextChoiceTime = -1.f;
	float LastThinkTime = -1.f;
	float DrinkTime = 0.f;
	float PendingSatiety = 0.f;
	float GropeTime = 0.f;
	float GropeStepTime = 0.f;
	float StuckTime = 0.f;
};

/**
 * Catches a player who carries a light, stands in the light, or is close enough to be bumped into.
 * In the dark it can pass an arm's length away without knowing. Range, damage and timing: the
 * archetype's attack. The battery and the hunger it takes: Event.Apex.Touched.
 */
UCLASS(meta = (DisplayName = "Drain Touch"))
class APEXCREATUREAIBRIDGE_API UCreatureBehavior_DrainTouch : public UCreatureBehavior_Attack
{
	GENERATED_BODY()

public:
	/** Lux on the player from which the player counts as lit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0"))
	float LitThreshold = 0.3f;

	/** Within this distance it catches the player even in the dark (cm, between the two centres). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0"))
	float BumpRange = 110.f;

protected:
	virtual float EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge) override;
};
